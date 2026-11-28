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

MeshCpu sdfMesh(const SdfModel& model, int res) {
    MeshCpu out;
    const V3 ext = model.hi - model.lo;
    const float longest = maxv(ext.x, maxv(ext.y, ext.z));
    const float cell = longest / float(maxv(4, res));
    const int nx = maxv(2, int(std::ceil(ext.x / cell))), ny = maxv(2, int(std::ceil(ext.y / cell))), nz = maxv(2, int(std::ceil(ext.z / cell)));
    const int sx = nx + 1, sy = ny + 1;
    std::vector<float> f(size_t(sx) * size_t(sy) * size_t(nz + 1));
    auto at = [&](int i, int j, int k) -> float& { return f[(size_t(k) * sy + j) * sx + i]; };
    for (int k = 0; k <= nz; ++k)
        for (int j = 0; j <= ny; ++j)
            for (int i = 0; i <= nx; ++i) at(i, j, k) = sdfEval(model, {model.lo.x + i * cell, model.lo.y + j * cell, model.lo.z + k * cell});
    std::vector<int> cellVert(size_t(nx) * size_t(ny) * size_t(nz), -1);
    auto cv = [&](int i, int j, int k) -> int& { return cellVert[(size_t(k) * ny + j) * nx + i]; };
    static const int kEdges[12][2] = {{0, 1}, {2, 3}, {4, 5}, {6, 7}, {0, 2}, {1, 3}, {4, 6}, {5, 7}, {0, 4}, {1, 5}, {2, 6}, {3, 7}};
    std::vector<V3> pos;
    for (int k = 0; k < nz; ++k)
        for (int j = 0; j < ny; ++j)
            for (int i = 0; i < nx; ++i) {
                float c[8];
                int mask = 0;
                for (int q = 0; q < 8; ++q) {
                    c[q] = at(i + (q & 1), j + ((q >> 1) & 1), k + ((q >> 2) & 1));
                    if (c[q] < 0) mask |= 1 << q;
                }
                if (mask == 0 || mask == 255) continue;
                V3 sum{0, 0, 0};
                int n = 0;
                for (const auto& e : kEdges) {
                    const float a = c[e[0]], b = c[e[1]];
                    if ((a < 0) == (b < 0)) continue;
                    const float t = a / (a - b);
                    const V3 pa{float(e[0] & 1), float((e[0] >> 1) & 1), float((e[0] >> 2) & 1)};
                    const V3 pb{float(e[1] & 1), float((e[1] >> 1) & 1), float((e[1] >> 2) & 1)};
                    sum = sum + pa + (pb - pa) * t;
                    ++n;
                }
                const V3 local = sum * (1.0f / float(n));
                cv(i, j, k) = int(pos.size());
                pos.push_back({model.lo.x + (float(i) + local.x) * cell, model.lo.y + (float(j) + local.y) * cell, model.lo.z + (float(k) + local.z) * cell});
            }
    // Quads across every edge where the sign changes.
    auto quad = [&](int a, int b, int c, int d, bool flip) {
        if (a < 0 || b < 0 || c < 0 || d < 0) return;
        if (flip) {
            out.idx.insert(out.idx.end(), {u32(a), u32(c), u32(b), u32(a), u32(d), u32(c)});
        } else {
            out.idx.insert(out.idx.end(), {u32(a), u32(b), u32(c), u32(a), u32(c), u32(d)});
        }
    };
    for (int k = 0; k < nz; ++k)
        for (int j = 0; j < ny; ++j)
            for (int i = 0; i < nx; ++i) {
                const bool in0 = at(i, j, k) < 0;
                if (j > 0 && k > 0 && i + 1 <= nx && (in0 != (at(i + 1, j, k) < 0)))
                    quad(cv(i, j - 1, k - 1), cv(i, j, k - 1), cv(i, j, k), cv(i, j - 1, k), in0);
                if (i > 0 && k > 0 && (in0 != (at(i, j + 1, k) < 0)))
                    quad(cv(i - 1, j, k - 1), cv(i - 1, j, k), cv(i, j, k), cv(i, j, k - 1), in0);
                if (i > 0 && j > 0 && (in0 != (at(i, j, k + 1) < 0)))
                    quad(cv(i - 1, j - 1, k), cv(i, j - 1, k), cv(i, j, k), cv(i - 1, j, k), in0);
            }
    // Vertices: normal, colour by the nearest primitives, occlusion along the normal, part and chunk.
    std::vector<V3> seeds;
    if (model.chunks > 0) {
        u32 h = model.chunkSeed * 2654435761u + 1u;
        auto rnd = [&]() {
            h ^= h << 13;
            h ^= h >> 17;
            h ^= h << 5;
            return float(h & 0xFFFFFF) / float(0xFFFFFF);
        };
        for (int c = 0; c < model.chunks; ++c)
            seeds.push_back({model.lo.x + ext.x * rnd(), model.lo.y + ext.y * (0.15f + 0.85f * rnd()), model.lo.z + ext.z * rnd()});
        out.chunkCentre.assign(size_t(model.chunks), V3{0, 0, 0});
    }
    std::vector<int> chunkN(size_t(maxv(0, model.chunks)), 0);
    out.v.resize(pos.size());
    out.lo = {1e9f, 1e9f, 1e9f};
    out.hi = {-1e9f, -1e9f, -1e9f};
    const float eps = cell * 0.5f;
    for (size_t q = 0; q < pos.size(); ++q) {
        const V3 p = pos[q];
        V3 n{sdfEval(model, p + V3{eps, 0, 0}) - sdfEval(model, p - V3{eps, 0, 0}),
             sdfEval(model, p + V3{0, eps, 0}) - sdfEval(model, p - V3{0, eps, 0}),
             sdfEval(model, p + V3{0, 0, eps}) - sdfEval(model, p - V3{0, 0, eps})};
        n = normalize(n);
        // colour: the union primitives near the surface, weighted by how near
        V3 col{0, 0, 0};
        float wsum = 0, glow = 0, gloss = 0;
        float dmin = 1e9f;
        int part = 0;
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
        // occlusion
        float occ = 0, sc = 1;
        for (int k = 1; k <= 5; ++k) {
            const float h = cell * 0.9f * float(k);
            occ += (h - sdfEval(model, p + n * h)) * sc;
            sc *= 0.55f;
        }
        const float ao = clampv(1.0f - occ / (cell * 2.2f), 0.15f, 1.0f);
        MeshVertex& v = out.v[q];
        v.px = p.x;
        v.py = p.y;
        v.pz = p.z;
        v.nx = i8(clampv(int(n.x * 127.0f), -127, 127));
        v.ny = i8(clampv(int(n.y * 127.0f), -127, 127));
        v.nz = i8(clampv(int(n.z * 127.0f), -127, 127));
        v.ao = i8(clampv(int(ao * 127.0f), 0, 127));
        v.r = u8(clampv(int(col.x), 0, 255));
        v.g = u8(clampv(int(col.y), 0, 255));
        v.b = u8(clampv(int(col.z), 0, 255));
        v.glow = u8(clampv(int(glow), 0, 255));
        v.part = u8(part);
        v.gloss = u8(clampv(int(gloss), 0, 255));
        v.chunk = 0;
        v.pad = 0;
        if (!seeds.empty()) {
            int bc = 0;
            float bd = 1e9f;
            for (int c = 0; c < int(seeds.size()); ++c) {
                const V3 d = p - seeds[c];
                const float dd = dot(d, d);
                if (dd < bd) bd = dd, bc = c;
            }
            v.chunk = u8(bc);
            out.chunkCentre[bc] = out.chunkCentre[bc] + p;
            ++chunkN[bc];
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
