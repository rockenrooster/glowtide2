#include "gfx/sdf.h"

#include <cmath>
#include <cstring>

namespace g2 {

namespace {

inline float len3(V3 v) { return std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z); }
inline float smin(float a, float b, float k) {
    if (k <= 0) return a < b ? a : b;
    const float h = maxv(k - std::fabs(a - b), 0.0f) / k;
    return minv(a, b) - h * h * k * 0.25f;
}
inline float smax(float a, float b, float k) { return -smin(-a, -b, k); }

V3 toLocal(const SdfPrim& s, V3 p) {
    const V3 q = p - s.a;
    // transpose of the rotation
    return {s.m[0] * q.x + s.m[3] * q.y + s.m[6] * q.z, s.m[1] * q.x + s.m[4] * q.y + s.m[7] * q.z,
            s.m[2] * q.x + s.m[5] * q.y + s.m[8] * q.z};
}

float primDist(const SdfPrim& s, V3 p) {
    switch (s.type) {
        case kSdSphere: return len3(p - s.a) - s.r;
        case kSdEllipsoid: {
            const V3 q = toLocal(s, p);
            const V3 r = s.b;
            const float k0 = len3({q.x / r.x, q.y / r.y, q.z / r.z});
            const float k1 = len3({q.x / (r.x * r.x), q.y / (r.y * r.y), q.z / (r.z * r.z)});
            return k1 > 1e-6f ? k0 * (k0 - 1.0f) / k1 : -minv(r.x, minv(r.y, r.z));
        }
        case kSdCapsule: {  // a round cone from a (radius r) to b (radius r2)
            const float r1 = s.r, r2 = s.r2 < 0 ? s.r : s.r2;
            const V3 ba = s.b - s.a, pa = p - s.a;
            const float l2 = dot(ba, ba);
            if (l2 < 1e-8f) return len3(pa) - r1;
            // Inigo Quilez's round cone between two points (one square root).
            const float rr = r1 - r2, a2 = l2 - rr * rr, il2 = 1.0f / l2;
            const float y = dot(pa, ba), z = y - l2;
            const V3 xv = pa * l2 - ba * y;
            const float x2 = dot(xv, xv), y2 = y * y * l2, z2 = z * z * l2;
            const float k = (rr >= 0 ? 1.0f : -1.0f) * rr * rr * x2;
            if ((z >= 0 ? 1.0f : -1.0f) * a2 * z2 > k) return std::sqrt(x2 + z2) * il2 - r2;
            if ((y >= 0 ? 1.0f : -1.0f) * a2 * y2 < k) return std::sqrt(x2 + y2) * il2 - r1;
            return (std::sqrt(x2 * a2 * il2) + y * rr) * il2 - r1;
        }
        case kSdBox: {
            const V3 q = toLocal(s, p);
            const V3 d{std::fabs(q.x) - s.b.x + s.r, std::fabs(q.y) - s.b.y + s.r, std::fabs(q.z) - s.b.z + s.r};
            const V3 o{maxv(d.x, 0.0f), maxv(d.y, 0.0f), maxv(d.z, 0.0f)};
            return len3(o) + minv(maxv(d.x, maxv(d.y, d.z)), 0.0f) - s.r;
        }
        case kSdTorus: {
            const V3 q = toLocal(s, p);
            const float a = std::sqrt(q.x * q.x + q.z * q.z) - s.b.x;
            return std::sqrt(a * a + q.y * q.y) - s.b.y;
        }
        case kSdCylinder: {
            const V3 q = toLocal(s, p);
            const float dx = std::sqrt(q.x * q.x + q.z * q.z) - s.r + s.b.y;
            const float dy = std::fabs(q.y) - s.b.x + s.b.y;
            const float ox = maxv(dx, 0.0f), oy = maxv(dy, 0.0f);
            return minv(maxv(dx, dy), 0.0f) + std::sqrt(ox * ox + oy * oy) - s.b.y;
        }
    }
    return 1e9f;
}

// Value noise and its fractal sum (mountains' rock).
inline float hash3(int x, int y, int z, u32 seed) {
    u32 h = u32(x) * 374761393u + u32(y) * 668265263u + u32(z) * 2147483647u + seed * 144665u;
    h = (h ^ (h >> 13)) * 1274126177u;
    h ^= h >> 16;
    return float(h & 0xFFFFFF) / float(0xFFFFFF) * 2.0f - 1.0f;
}
float vnoise(V3 p, u32 seed) {
    const int x0 = int(std::floor(p.x)), y0 = int(std::floor(p.y)), z0 = int(std::floor(p.z));
    const float fx = p.x - float(x0), fy = p.y - float(y0), fz = p.z - float(z0);
    const float ux = fx * fx * (3 - 2 * fx), uy = fy * fy * (3 - 2 * fy), uz = fz * fz * (3 - 2 * fz);
    float v[8];
    for (int i = 0; i < 8; ++i) v[i] = hash3(x0 + (i & 1), y0 + ((i >> 1) & 1), z0 + ((i >> 2) & 1), seed);
    const float a = v[0] + (v[1] - v[0]) * ux, b = v[2] + (v[3] - v[2]) * ux;
    const float c = v[4] + (v[5] - v[4]) * ux, d = v[6] + (v[7] - v[6]) * ux;
    const float e = a + (b - a) * uy, f = c + (d - c) * uy;
    return e + (f - e) * uz;
}
float fbm(V3 p, u32 seed) {
    float s = 0, amp = 0.5f;
    for (int o = 0; o < 4; ++o) {
        s += amp * vnoise(p, seed + u32(o) * 101u);
        p = p * 2.03f;
        amp *= 0.5f;
    }
    return s;
}

void rotation(float yaw, float pitch, float roll, float* m) {
    const float cy = std::cos(yaw), sy = std::sin(yaw), cp = std::cos(pitch), sp = std::sin(pitch), cr = std::cos(roll), sr = std::sin(roll);
    // R = Ry(yaw) * Rx(pitch) * Rz(roll), column-major m[col*3 + row]
    const float Ry[9] = {cy, 0, -sy, 0, 1, 0, sy, 0, cy};
    const float Rx[9] = {1, 0, 0, 0, cp, sp, 0, -sp, cp};
    const float Rz[9] = {cr, sr, 0, -sr, cr, 0, 0, 0, 1};
    float t[9];
    for (int c = 0; c < 3; ++c)
        for (int r = 0; r < 3; ++r) {
            float s = 0;
            for (int k = 0; k < 3; ++k) s += Ry[k * 3 + r] * Rx[c * 3 + k];
            t[c * 3 + r] = s;
        }
    for (int c = 0; c < 3; ++c)
        for (int r = 0; r < 3; ++r) {
            float s = 0;
            for (int k = 0; k < 3; ++k) s += t[k * 3 + r] * Rz[c * 3 + k];
            m[c * 3 + r] = s;
        }
}

inline V3 rgbOf(u32 c) { return {float((c >> 16) & 255), float((c >> 8) & 255), float(c & 255)}; }

}  // namespace

SdfPrim& SdfModel::sphere(V3 c, float r, u32 color, float blend, u8 part) {
    SdfPrim p;
    p.type = kSdSphere;
    p.a = c;
    p.r = r;
    p.color = color;
    p.blend = blend;
    p.part = part;
    return add(p);
}
SdfPrim& SdfModel::ellipsoid(V3 c, V3 radii, u32 color, float blend, u8 part) {
    SdfPrim p;
    p.type = kSdEllipsoid;
    p.a = c;
    p.b = radii;
    p.color = color;
    p.blend = blend;
    p.part = part;
    return add(p);
}
SdfPrim& SdfModel::capsule(V3 a, V3 b, float ra, float rb, u32 color, float blend, u8 part) {
    SdfPrim p;
    p.type = kSdCapsule;
    p.a = a;
    p.b = b;
    p.r = ra;
    p.r2 = rb;
    p.color = color;
    p.blend = blend;
    p.part = part;
    return add(p);
}
SdfPrim& SdfModel::box(V3 c, V3 half, float round, u32 color, float blend, u8 part) {
    SdfPrim p;
    p.type = kSdBox;
    p.a = c;
    p.b = half;
    p.r = minv(round, minv(half.x, minv(half.y, half.z)) * 0.99f);
    p.color = color;
    p.blend = blend;
    p.part = part;
    return add(p);
}
SdfPrim& SdfModel::torus(V3 c, float R, float r, u32 color, float blend, u8 part) {
    SdfPrim p;
    p.type = kSdTorus;
    p.a = c;
    p.b = {R, r, 0};
    p.color = color;
    p.blend = blend;
    p.part = part;
    return add(p);
}
SdfPrim& SdfModel::cylinder(V3 c, float halfH, float r, u32 color, float blend, u8 part) {
    SdfPrim p;
    p.type = kSdCylinder;
    p.a = c;
    p.b = {halfH, minv(0.05f, r * 0.3f), 0};
    p.r = r;
    p.color = color;
    p.blend = blend;
    p.part = part;
    return add(p);
}

void SdfModel::finalize() {
    V3 lo2{1e9f, 1e9f, 1e9f}, hi2{-1e9f, -1e9f, -1e9f};
    for (SdfPrim& s : prims) {
        rotation(s.yaw, s.pitch, s.roll, s.m);
        switch (s.type) {
            case kSdSphere: s.bc = s.a, s.br = s.r; break;
            case kSdEllipsoid: s.bc = s.a, s.br = maxv(s.b.x, maxv(s.b.y, s.b.z)); break;
            case kSdCapsule: s.bc = (s.a + s.b) * 0.5f, s.br = len3(s.b - s.a) * 0.5f + maxv(s.r, s.r2); break;
            case kSdBox: s.bc = s.a, s.br = len3(s.b); break;
            case kSdTorus: s.bc = s.a, s.br = s.b.x + s.b.y; break;
            case kSdCylinder: s.bc = s.a, s.br = std::sqrt(s.b.x * s.b.x + s.r * s.r); break;
        }
        if (s.op == kOpUnion) {
            lo2 = {minv(lo2.x, s.bc.x - s.br), minv(lo2.y, s.bc.y - s.br), minv(lo2.z, s.bc.z - s.br)};
            hi2 = {maxv(hi2.x, s.bc.x + s.br), maxv(hi2.y, s.bc.y + s.br), maxv(hi2.z, s.bc.z + s.br)};
        }
    }
    const float pad = 0.08f + noiseAmp * 1.2f;
    lo = {lo2.x - pad, lo2.y - pad, lo2.z - pad};
    hi = {hi2.x + pad, hi2.y + pad, hi2.z + pad};
}

float sdfEval(const SdfModel& m, V3 p, int* nearest) {
    float d = 1e9f;
    float best = 1e9f;
    int bi = 0;
    for (int i = 0; i < int(m.prims.size()); ++i) {
        const SdfPrim& s = m.prims[i];
        const float bound = len3(p - s.bc) - s.br;
        if (s.op == kOpUnion) {
            if (bound > d + s.blend * 0.25f + 0.001f && !nearest) continue;
            const float di = primDist(s, p);
            if (nearest && di < best) best = di, bi = i;
            d = smin(d, di, s.blend);
        } else if (s.op == kOpSubtract) {
            if (bound > s.blend) continue;
            d = smax(d, -primDist(s, p), s.blend);
        } else {
            d = smax(d, primDist(s, p), s.blend);
        }
    }
    if (m.noiseAmp > 0) d += m.noiseAmp * fbm(p * m.noiseFreq, m.noiseSeed);
    if (nearest) *nearest = bi;
    return d;
}

namespace {

// Surface nets on the field max(A, B): A the model's own distance, B a chunk's cut (a large negative number when there
// is none). A vertex in every grid cell the surface crosses, at the mean of its edge crossings (each where the first of
// A and B reaches zero), and a quad across every grid edge whose ends differ in sign. A(i, j, k) and B(i, j, k) are
// read at the grid point lo + (i, j, k) * cell, for i in 0..nx, j in 0..ny, k in 0..nz. A cell crossed both through
// A and through B holds the crease between the model's surface and the cut: its vertex is put at the cell's centre and
// flagged in `crease` (the caller moves it onto the crease line).
template <class FA, class FB>
void surfaceNets(int nx, int ny, int nz, V3 lo, float cell, const FA& A, const FB& B, std::vector<V3>& pos, std::vector<u8>& crease,
                 std::vector<u32>& idx) {
    std::vector<int> cellVert(size_t(nx) * size_t(ny) * size_t(nz), -1);
    auto cv = [&](int i, int j, int k) -> int& { return cellVert[(size_t(k) * ny + j) * nx + i]; };
    auto at = [&](int i, int j, int k) { return maxv(A(i, j, k), B(i, j, k)); };
    static const int kEdges[12][2] = {{0, 1}, {2, 3}, {4, 5}, {6, 7}, {0, 2}, {1, 3}, {4, 6}, {5, 7}, {0, 4}, {1, 5}, {2, 6}, {3, 7}};
    for (int k = 0; k < nz; ++k)
        for (int j = 0; j < ny; ++j)
            for (int i = 0; i < nx; ++i) {
                float fa[8], fb[8];
                int mask = 0;
                for (int q = 0; q < 8; ++q) {
                    const int qi = i + (q & 1), qj = j + ((q >> 1) & 1), qk = k + ((q >> 2) & 1);
                    fa[q] = A(qi, qj, qk);
                    fb[q] = B(qi, qj, qk);
                    if (maxv(fa[q], fb[q]) < 0) mask |= 1 << q;
                }
                if (mask == 0 || mask == 255) continue;
                V3 sum{0, 0, 0};
                int n = 0, kinds = 0;
                for (const auto& e : kEdges) {
                    const bool in0 = (mask >> e[0]) & 1, in1 = (mask >> e[1]) & 1;
                    if (in0 == in1) continue;
                    const int qi = in0 ? e[0] : e[1], qo = in0 ? e[1] : e[0];  // the inside end, the outside end
                    const float ta = fa[qo] >= 0 ? fa[qi] / (fa[qi] - fa[qo]) : 2.0f;
                    const float tb = fb[qo] >= 0 ? fb[qi] / (fb[qi] - fb[qo]) : 2.0f;
                    const float t = minv(1.0f, minv(ta, tb));
                    kinds |= ta <= tb ? 1 : 2;
                    const V3 pi{float(qi & 1), float((qi >> 1) & 1), float((qi >> 2) & 1)};
                    const V3 po{float(qo & 1), float((qo >> 1) & 1), float((qo >> 2) & 1)};
                    sum = sum + pi + (po - pi) * t;
                    ++n;
                }
                const V3 local = kinds == 3 ? V3{0.5f, 0.5f, 0.5f} : sum * (1.0f / float(n));
                cv(i, j, k) = int(pos.size());
                pos.push_back({lo.x + (float(i) + local.x) * cell, lo.y + (float(j) + local.y) * cell, lo.z + (float(k) + local.z) * cell});
                crease.push_back(kinds == 3 ? 1 : 0);
            }
    auto quad = [&](int a, int b, int c, int d, bool flip) {
        if (a < 0 || b < 0 || c < 0 || d < 0) return;
        if (flip) {
            idx.insert(idx.end(), {u32(a), u32(c), u32(b), u32(a), u32(d), u32(c)});
        } else {
            idx.insert(idx.end(), {u32(a), u32(b), u32(c), u32(a), u32(c), u32(d)});
        }
    };
    for (int k = 0; k < nz; ++k)
        for (int j = 0; j < ny; ++j)
            for (int i = 0; i < nx; ++i) {
                const bool in0 = at(i, j, k) < 0;
                if (j > 0 && k > 0 && (in0 != (at(i + 1, j, k) < 0)))
                    quad(cv(i, j - 1, k - 1), cv(i, j, k - 1), cv(i, j, k), cv(i, j - 1, k), in0);
                if (i > 0 && k > 0 && (in0 != (at(i, j + 1, k) < 0)))
                    quad(cv(i - 1, j, k - 1), cv(i - 1, j, k), cv(i, j, k), cv(i, j, k - 1), in0);
                if (i > 0 && j > 0 && (in0 != (at(i, j, k + 1) < 0)))
                    quad(cv(i - 1, j - 1, k), cv(i, j - 1, k), cv(i, j, k), cv(i - 1, j, k), in0);
            }
}

}  // namespace

MeshCpu sdfMesh(const SdfModel& model, int res) {
    MeshCpu out;
    const V3 ext = model.hi - model.lo;
    const float longest = maxv(ext.x, maxv(ext.y, ext.z));
    const float cell = longest / float(maxv(4, res));
    const int nx = maxv(2, int(std::ceil(ext.x / cell))), ny = maxv(2, int(std::ceil(ext.y / cell))), nz = maxv(2, int(std::ceil(ext.z / cell)));
    const int sx = nx + 1, sy = ny + 1;
    std::vector<float> f(size_t(sx) * size_t(sy) * size_t(nz + 1));
    auto fAt = [&](int i, int j, int k) -> float { return f[(size_t(k) * sy + j) * sx + i]; };
    auto gridP = [&](int i, int j, int k) -> V3 { return {model.lo.x + float(i) * cell, model.lo.y + float(j) * cell, model.lo.z + float(k) * cell}; };
    for (int k = 0; k <= nz; ++k)
        for (int j = 0; j <= ny; ++j)
            for (int i = 0; i <= nx; ++i) f[(size_t(k) * sy + j) * sx + i] = sdfEval(model, gridP(i, j, k));

    // The chunks a mountain breaks into: Voronoi cells around random seeds. Each chunk is meshed on its own as the model
    // cut by its cell (the larger of the two distances), so every chunk is a closed solid: the faces it shares with its
    // neighbours are hidden inside the whole and show (as the broken rock within) once a neighbour has fallen away.
    const int C = clampv(model.chunks, 0, 48);  // the mountain shader holds 48
    std::vector<V3> seeds;
    std::vector<float> invGap;  // 1 / (2 |seed j - seed c|)
    if (C > 0) {
        u32 h = model.chunkSeed * 2654435761u + 1u;
        auto rnd = [&]() {
            h ^= h << 13;
            h ^= h >> 17;
            h ^= h << 5;
            return float(h & 0xFFFFFF) / float(0xFFFFFF);
        };
        for (int c = 0; c < C; ++c)
            seeds.push_back({model.lo.x + ext.x * rnd(), model.lo.y + ext.y * (0.15f + 0.85f * rnd()), model.lo.z + ext.z * rnd()});
        invGap.assign(size_t(C) * size_t(C), 0.0f);
        for (int c = 0; c < C; ++c)
            for (int j = 0; j < C; ++j)
                if (j != c) invGap[size_t(c) * C + j] = 1.0f / maxv(1e-4f, 2.0f * len3(seeds[j] - seeds[c]));
        out.chunkCentre.assign(size_t(C), V3{0, 0, 0});
    }
    // Chunk c's cut at p: the farthest of its cell's bisecting planes (negative inside the cell), less `grow`: every
    // chunk reaches a cell past its own cell into its neighbours, so neighbours overlap along their seams (inside the
    // rock, unseen) and the whole shows no gap where three chunks meet. `nb` gets the neighbour across that plane.
    const float grow = cell;
    auto cut = [&](int c, V3 p, int* nb) -> float {
        const V3 dc = p - seeds[c];
        const float dc2 = dot(dc, dc);
        float best = -1e30f;
        int bj = c;
        for (int j = 0; j < C; ++j) {
            if (j == c) continue;
            const V3 dj = p - seeds[j];
            const float v = (dc2 - dot(dj, dj)) * invGap[size_t(c) * C + j];
            if (v > best) best = v, bj = j;
        }
        if (nb) *nb = bj;
        return best - grow;
    };

    std::vector<V3> pos;
    std::vector<u8> crease, chunkOf;
    if (C <= 1) {
        surfaceNets(nx, ny, nz, model.lo, cell, fAt, [](int, int, int) { return -1e30f; }, pos, crease, out.idx);
        chunkOf.assign(pos.size(), 0);
    } else {
        // Each chunk's box: the grid points of its cell inside the model or near its surface, and one more around.
        std::vector<int> box(size_t(C) * 6);
        for (int c = 0; c < C; ++c) box[size_t(c) * 6 + 0] = box[size_t(c) * 6 + 1] = box[size_t(c) * 6 + 2] = 1 << 30, box[size_t(c) * 6 + 3] = box[size_t(c) * 6 + 4] = box[size_t(c) * 6 + 5] = -1;
        for (int k = 0; k <= nz; ++k)
            for (int j = 0; j <= ny; ++j)
                for (int i = 0; i <= nx; ++i) {
                    if (fAt(i, j, k) > cell * 2.0f) continue;
                    const V3 p = gridP(i, j, k);
                    int bc = 0;
                    float bd = 1e30f;
                    for (int c = 0; c < C; ++c) {
                        const V3 d = p - seeds[c];
                        const float dd = dot(d, d);
                        if (dd < bd) bd = dd, bc = c;
                    }
                    int* b = &box[size_t(bc) * 6];
                    b[0] = minv(b[0], i), b[1] = minv(b[1], j), b[2] = minv(b[2], k);
                    b[3] = maxv(b[3], i), b[4] = maxv(b[4], j), b[5] = maxv(b[5], k);
                }
        std::vector<float> lcut;
        for (int c = 0; c < C; ++c) {
            const int* b = &box[size_t(c) * 6];
            if (b[3] < 0) continue;  // the cell misses the model
            const int i0 = maxv(0, b[0] - 3), j0 = maxv(0, b[1] - 3), k0 = maxv(0, b[2] - 3);
            const int lx = minv(nx, b[3] + 3) - i0, ly = minv(ny, b[4] + 3) - j0, lz = minv(nz, b[5] + 3) - k0;
            if (lx < 1 || ly < 1 || lz < 1) continue;
            const size_t lsx = size_t(lx) + 1, lsy = size_t(ly) + 1;
            lcut.resize(lsx * lsy * (size_t(lz) + 1));
            for (int k = 0; k <= lz; ++k)
                for (int j = 0; j <= ly; ++j)
                    for (int i = 0; i <= lx; ++i) {
                        float& v = lcut[(size_t(k) * lsy + j) * lsx + i];
                        if (i == 0 || j == 0 || k == 0 || i == lx || j == ly || k == lz) v = 1e30f;  // the box closes the chunk
                        else v = fAt(i0 + i, j0 + j, k0 + k) > cell * 2.0f ? -1e30f : cut(c, gridP(i0 + i, j0 + j, k0 + k), nullptr);  // far out in the air the cut cannot matter
                    }
            surfaceNets(lx, ly, lz, gridP(i0, j0, k0), cell, [&](int i, int j, int k) { return fAt(i0 + i, j0 + j, k0 + k); },
                        [&](int i, int j, int k) { return lcut[(size_t(k) * lsy + j) * lsx + i]; }, pos, crease, out.idx);
            chunkOf.resize(pos.size(), u8(c));
        }
    }

    // Vertices: normal, colour by the nearest primitives, occlusion along the normal, part and chunk. A chunk's broken
    // faces take the model's inner colour and glow.
    const float eps = cell * 0.5f;
    auto gradient = [&](V3 p) -> V3 {
        const V3 g{sdfEval(model, p + V3{eps, 0, 0}) - sdfEval(model, p - V3{eps, 0, 0}),
                   sdfEval(model, p + V3{0, eps, 0}) - sdfEval(model, p - V3{0, eps, 0}),
                   sdfEval(model, p + V3{0, 0, eps}) - sdfEval(model, p - V3{0, 0, eps})};
        return g * (0.5f / eps);
    };
    std::vector<int> chunkN(size_t(C), 0);
    out.v.resize(pos.size());
    out.lo = {1e9f, 1e9f, 1e9f};
    out.hi = {-1e9f, -1e9f, -1e9f};
    const V3 innerCol = rgbOf(model.innerColor), veinCol = rgbOf(model.innerVein);
    // the union primitives near p, weighted by how near: colour, glow, gloss and the nearest one's part
    auto paint = [&](V3 p, V3& col, float& glow, float& gloss, int& part) {
        col = {0, 0, 0};
        glow = gloss = 0;
        part = 0;
        float wsum = 0, dmin = 1e9f;
        for (const SdfPrim& s : model.prims) {
            if (s.op != kOpUnion) continue;
            const float di = primDist(s, p);
            if (di < dmin) dmin = di, part = s.part;
        }
        for (const SdfPrim& s : model.prims) {
            if (s.op != kOpUnion) continue;
            const float di = primDist(s, p);
            const float w = std::exp(-(di - dmin) / maxv(0.015f, s.blend * 0.35f + 0.01f));
            if (w < 0.01f) continue;
            col = col + rgbOf(s.color) * w;
            glow += float(s.emissive) * w;
            gloss += float(s.gloss) * w;
            wsum += w;
        }
        if (wsum > 0) col = col * (1.0f / wsum), glow /= wsum, gloss /= wsum;
    };
    for (size_t q = 0; q < pos.size(); ++q) {
        V3 p = pos[q];
        const int ch = chunkOf[q];
        MeshVertex& v = out.v[q];
        bool inner = false;
        float depth = 0;
        V3 pn{0, 1, 0};
        if (C > 1) {
            int nb = ch;
            if (crease[q]) {
                // On the crease: from the cell's centre onto the cut, then along the cut onto the model's surface,
                // twice. The neighbour across the cut does the same sums from the same centre, so the two chunks'
                // edges meet on one line and the whole mountain shows no seam.
                const V3 c0 = p;
                for (int it = 0; it < 2; ++it) {
                    const float cv = cut(ch, p, &nb);
                    pn = normalize(seeds[nb] - seeds[ch]);
                    p = p - pn * cv;
                    const V3 g = gradient(p);
                    const V3 gt = g - pn * dot(g, pn);
                    const float gg = dot(gt, gt);
                    if (gg > 1e-6f) p = p - gt * (sdfEval(model, p) / gg);
                }
                const V3 d = p - c0;
                const float dl = len3(d);
                if (dl > cell) p = c0 + d * (cell / dl);
            } else {
                const float cv = cut(ch, p, &nb);
                pn = normalize(seeds[nb] - seeds[ch]);
                const float fv = sdfEval(model, p);
                inner = fv < cv;
                depth = -fv;
            }
        }
        V3 col{0, 0, 0};
        float glow = 0, gloss = 0;
        int part = 0;
        if (inner) {
            // A broken face: flat on its cut, the dark rock within run through with glowing veins, shading into the
            // surface's own colour at its rim.
            const float t = clampv((depth - cell * 0.3f) / (cell * 1.2f), 0.0f, 1.0f);
            if (t < 1.0f) paint(p, col, glow, gloss, part);
            const float vn = clampv((fbm(p * 0.75f, model.noiseSeed + 77u) - 0.02f) * 3.5f, 0.0f, 1.0f);
            const float vein = vn * vn * (3.0f - 2.0f * vn);
            const V3 in = innerCol * (1.0f - vein) + veinCol * vein;
            col = col * (1.0f - t) + in * t;
            glow = glow * (1.0f - t) + float(model.innerGlow) * (0.12f + 0.88f * vein) * t;
            gloss = gloss * (1.0f - t) + (40.0f + 160.0f * vein) * t;
            v.nx = i8(clampv(int(pn.x * 127.0f), -127, 127));
            v.ny = i8(clampv(int(pn.y * 127.0f), -127, 127));
            v.nz = i8(clampv(int(pn.z * 127.0f), -127, 127));
            v.ao = i8(clampv(int((1.0f - 0.25f * t) * 127.0f), 0, 127));
        } else {
            const V3 n = normalize(gradient(p));
            paint(p, col, glow, gloss, part);
            // occlusion
            float occ = 0, sc = 1;
            for (int k = 1; k <= 5; ++k) {
                const float h = cell * 0.9f * float(k);
                occ += (h - sdfEval(model, p + n * h)) * sc;
                sc *= 0.55f;
            }
            const float ao = clampv(1.0f - occ / (cell * 2.2f), 0.15f, 1.0f);
            v.nx = i8(clampv(int(n.x * 127.0f), -127, 127));
            v.ny = i8(clampv(int(n.y * 127.0f), -127, 127));
            v.nz = i8(clampv(int(n.z * 127.0f), -127, 127));
            v.ao = i8(clampv(int(ao * 127.0f), 0, 127));
        }
        v.px = p.x, v.py = p.y, v.pz = p.z;
        v.r = u8(clampv(int(col.x), 0, 255));
        v.g = u8(clampv(int(col.y), 0, 255));
        v.b = u8(clampv(int(col.z), 0, 255));
        v.glow = u8(clampv(int(glow), 0, 255));
        v.part = u8(part);
        v.chunk = u8(ch);
        v.gloss = u8(clampv(int(gloss), 0, 255));
        v.pad = 0;
        if (C > 0) {
            out.chunkCentre[size_t(ch)] = out.chunkCentre[size_t(ch)] + p;
            ++chunkN[size_t(ch)];
        }
        out.lo = {minv(out.lo.x, p.x), minv(out.lo.y, p.y), minv(out.lo.z, p.z)};
        out.hi = {maxv(out.hi.x, p.x), maxv(out.hi.y, p.y), maxv(out.hi.z, p.z)};
    }
    for (size_t c = 0; c < chunkN.size(); ++c)
        if (chunkN[c]) out.chunkCentre[c] = out.chunkCentre[c] * (1.0f / float(chunkN[c]));
    return out;
}

void MeshCpu::append(const MeshCpu& o, V3 offset, float scale, float yaw) {
    const u32 base = u32(v.size());
    const float c = std::cos(yaw), s = std::sin(yaw);
    for (MeshVertex q : o.v) {
        const float x = q.px * c + q.pz * s, z = -q.px * s + q.pz * c;
        q.px = x * scale + offset.x;
        q.py = q.py * scale + offset.y;
        q.pz = z * scale + offset.z;
        const float nx = float(q.nx) * c + float(q.nz) * s, nz = -float(q.nx) * s + float(q.nz) * c;
        q.nx = i8(clampv(int(nx), -127, 127));
        q.nz = i8(clampv(int(nz), -127, 127));
        v.push_back(q);
        lo = {minv(lo.x, q.px), minv(lo.y, q.py), minv(lo.z, q.pz)};
        hi = {maxv(hi.x, q.px), maxv(hi.y, q.py), maxv(hi.z, q.pz)};
    }
    for (u32 i : o.idx) idx.push_back(base + i);
}

}  // namespace g2
