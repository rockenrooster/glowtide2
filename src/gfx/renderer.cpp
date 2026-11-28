#include "gfx/renderer.h"

#include <cstddef>
#include <cstring>
#include <vector>

#include "core/log.h"
#include "gfx/shader.h"

namespace g2 {

namespace {

constexpr int kLightW = 128, kLightH = 512;  // the flood's light on the lane (64x256 showed its texels near the camera)

GLuint makeBuffer(GLenum target, GLsizeiptr size, const void* data, GLenum usage) {
    GLuint b = 0;
    glGenBuffers(1, &b);
    glBindBuffer(target, b);
    glBufferData(target, size, data, usage);
    return b;
}

void attrib(GLuint loc, GLint n, GLenum type, GLboolean norm, GLsizei stride, size_t offset, GLuint divisor) {
    glEnableVertexAttribArray(loc);
    glVertexAttribPointer(loc, n, type, norm, stride, reinterpret_cast<void*>(offset));
    glVertexAttribDivisor(loc, divisor);
}

void stream(GLuint vbo, GLsizeiptr capacity, const void* data, GLsizeiptr size) {
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, capacity, nullptr, GL_STREAM_DRAW);
    if (size > 0) glBufferSubData(GL_ARRAY_BUFFER, 0, size, data);
}

// Four vec4 instance attributes starting at `loc`, stride `stride`, from `base` bytes.
void inst4(GLuint loc, int count, GLsizei stride, size_t base) {
    for (int i = 0; i < count; ++i) attrib(loc + GLuint(i), 4, GL_FLOAT, GL_FALSE, stride, base + size_t(i) * 16, 1);
}

}  // namespace

bool Renderer::init(int w, int h, int tier) {
    tier_ = tier;
    static const char* const flood[] = {"uFloodMap"};
    static const char* const atlas[] = {"uAtlas"};
    pSky_ = buildProgram("sky.vert", "sky.frag");
    pLane_ = buildProgram("lane.vert", "lane.frag", flood, 1);
    pMesh_ = buildProgram("mesh.vert", "mesh.frag", flood, 1);
    pCreature_ = buildProgram("creature.vert", "mesh.frag", flood, 1);
    pMountain_ = buildProgram("mountain.vert", "mesh.frag", flood, 1);
    pShot_ = buildProgram("shot.vert", "shot.frag");
    pLight_ = buildProgram("light.vert", "light.frag");
    pFx_ = buildProgram("fx.vert", "fx.frag");
    pDecal_ = buildProgram("decal.vert", "decal.frag");
    pRibbon_ = buildProgram("ribbon.vert", "ribbon.frag");
    pGlass_ = buildProgram("glass.vert", "glass.frag");
    pText_ = buildProgram("text.vert", "text.frag", atlas, 1);
    for (GLuint p : {pSky_, pLane_, pMesh_, pCreature_, pMountain_, pShot_, pLight_, pFx_, pDecal_, pRibbon_, pGlass_, pText_})
        if (!p) return false;
    uSkySun_ = glGetUniformLocation(pSky_, "uSun");
    uShotPass_ = glGetUniformLocation(pShot_, "uPass");
    uCrPivot_ = glGetUniformLocation(pCreature_, "uPivot");
    uCrAnim_ = glGetUniformLocation(pCreature_, "uAnim");
    uMoOff_ = glGetUniformLocation(pMountain_, "uChunkOff");
    uMoAxis_ = glGetUniformLocation(pMountain_, "uChunkAxis");
    uMoC_ = glGetUniformLocation(pMountain_, "uChunkC");
    uTextSpread_ = glGetUniformLocation(pText_, "uSpread");
    uTextOpacity_ = glGetUniformLocation(pText_, "uOpacity");

    ubo_ = makeBuffer(GL_UNIFORM_BUFFER, sizeof(FrameUniforms), nullptr, GL_DYNAMIC_DRAW);
    glGenVertexArrays(1, &vaoEmpty_);
    glGenVertexArrays(1, &vaoMesh_);
    vboInst_ = makeBuffer(GL_ARRAY_BUFFER, sizeof(MeshInst) * kMaxInst, nullptr, GL_STREAM_DRAW);

    glGenVertexArrays(1, &vaoShot_);
    glBindVertexArray(vaoShot_);
    vboShot_ = makeBuffer(GL_ARRAY_BUFFER, sizeof(ShotInst) * kMaxShots, nullptr, GL_STREAM_DRAW);
    inst4(0, 3, sizeof(ShotInst), 0);
    glGenVertexArrays(1, &vaoLight_);
    glBindVertexArray(vaoLight_);
    glBindBuffer(GL_ARRAY_BUFFER, vboShot_);
    inst4(0, 2, sizeof(ShotInst), 0);

    glGenVertexArrays(1, &vaoFx_);
    glBindVertexArray(vaoFx_);
    vboFx_ = makeBuffer(GL_ARRAY_BUFFER, sizeof(FxInst) * kMaxFx, nullptr, GL_DYNAMIC_DRAW);
    inst4(0, 4, sizeof(FxInst), 0);

    glGenVertexArrays(1, &vaoDecal_);
    glBindVertexArray(vaoDecal_);
    vboDecal_ = makeBuffer(GL_ARRAY_BUFFER, sizeof(DecalInst) * kMaxDecals, nullptr, GL_STREAM_DRAW);
    inst4(0, 3, sizeof(DecalInst), 0);

    glGenVertexArrays(1, &vaoRibbon_);
    glBindVertexArray(vaoRibbon_);
    vboRibbon_ = makeBuffer(GL_ARRAY_BUFFER, sizeof(RibbonInst) * kMaxRibbons, nullptr, GL_STREAM_DRAW);
    inst4(0, 4, sizeof(RibbonInst), 0);

    glGenVertexArrays(1, &vaoGlass_);
    glBindVertexArray(vaoGlass_);
    vboGlass_ = makeBuffer(GL_ARRAY_BUFFER, sizeof(GlassInst) * kMaxGlass, nullptr, GL_STREAM_DRAW);
    inst4(0, 3, sizeof(GlassInst), 0);

    // Text and UI: per-vertex attributes, a shared quad index buffer.
    std::vector<u16> quadIdx(size_t(UiBatch::kMaxQuads) * 6);
    for (int q = 0; q < UiBatch::kMaxQuads; ++q) {
        const u16 b = u16(q * 4);
        const u16 idx[6] = {b, u16(b + 1), u16(b + 2), u16(b + 2), u16(b + 1), u16(b + 3)};
        std::memcpy(quadIdx.data() + q * 6, idx, sizeof idx);
    }
    glGenVertexArrays(1, &vaoText_);
    glBindVertexArray(vaoText_);
    iboQuads_ = makeBuffer(GL_ELEMENT_ARRAY_BUFFER, GLsizeiptr(sizeof(u16) * quadIdx.size()), quadIdx.data(), GL_STATIC_DRAW);
    vboText_ = makeBuffer(GL_ARRAY_BUFFER, sizeof(UiVertex) * UiBatch::kMaxQuads * 4, nullptr, GL_STREAM_DRAW);
    attrib(0, 2, GL_FLOAT, GL_FALSE, sizeof(UiVertex), offsetof(UiVertex, x), 0);
    attrib(1, 2, GL_FLOAT, GL_FALSE, sizeof(UiVertex), offsetof(UiVertex, u), 0);
    attrib(2, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(UiVertex), offsetof(UiVertex, fill), 0);
    attrib(3, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(UiVertex), offsetof(UiVertex, stroke), 0);
    attrib(4, 4, GL_FLOAT, GL_FALSE, sizeof(UiVertex), offsetof(UiVertex, p0), 0);
    attrib(5, 4, GL_FLOAT, GL_FALSE, sizeof(UiVertex), offsetof(UiVertex, p1), 0);
    glGenVertexArrays(1, &vaoLane_);
    glBindVertexArray(0);

    int aw = 0, ah = 0;
    const unsigned char* pixels = fontAtlas(aw, ah);
    glGenTextures(1, &atlas_);
    glBindTexture(GL_TEXTURE_2D, atlas_);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, aw, ah, 0, GL_RED, GL_UNSIGNED_BYTE, pixels);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    const HdrFormat f = detectHdrFormat();
    G2_LOG("renderer: HDR %s, tier %d", f.name, tier_);
    if (!post_.init(w, h, f)) return false;
    if (!light_.createHdr(kLightW, kLightH, false, f)) return false;
    w_ = w;
    h_ = h;
    checkGl("Renderer::init");
    return true;
}

void Renderer::destroy() {
    post_.destroy();
    light_.destroy();
    for (GLuint* p : {&pSky_, &pLane_, &pMesh_, &pCreature_, &pMountain_, &pShot_, &pLight_, &pFx_, &pDecal_, &pRibbon_, &pGlass_, &pText_})
        if (*p) glDeleteProgram(*p), *p = 0;
    for (GLuint* b : {&ubo_, &vboInst_, &vboShot_, &vboFx_, &vboDecal_, &vboRibbon_, &vboGlass_, &vboText_, &iboQuads_, &vboLane_, &iboLane_})
        if (*b) glDeleteBuffers(1, b), *b = 0;
    for (GLuint* v : {&vaoEmpty_, &vaoMesh_, &vaoShot_, &vaoLight_, &vaoFx_, &vaoDecal_, &vaoRibbon_, &vaoGlass_, &vaoText_, &vaoLane_})
        if (*v) glDeleteVertexArrays(1, v), *v = 0;
    if (atlas_) glDeleteTextures(1, &atlas_), atlas_ = 0;
    truncateMeshes(0);
}

void Renderer::resize(int w, int h) {
    if (w == w_ && h == h_) return;
    w_ = w;
    h_ = h;
    post_.resize(w, h);
}

int Renderer::addMesh(const MeshCpu& m) {
    if (meshCount_ >= kMaxMeshes || m.v.empty()) return -1;
    GpuMesh& g = meshes_[meshCount_];
    g.vbo = makeBuffer(GL_ARRAY_BUFFER, GLsizeiptr(sizeof(MeshVertex) * m.v.size()), m.v.data(), GL_STATIC_DRAW);
    g.ibo = makeBuffer(GL_ELEMENT_ARRAY_BUFFER, GLsizeiptr(sizeof(u32) * m.idx.size()), m.idx.data(), GL_STATIC_DRAW);
    g.indices = int(m.idx.size());
    return meshCount_++;
}

void Renderer::truncateMeshes(int count) {
    for (int i = count; i < meshCount_; ++i) {
        if (meshes_[i].vbo) glDeleteBuffers(1, &meshes_[i].vbo);
        if (meshes_[i].ibo) glDeleteBuffers(1, &meshes_[i].ibo);
        meshes_[i] = GpuMesh{};
    }
    meshCount_ = minv(meshCount_, count);
}

void Renderer::setLane(float len) {
    // The causeway: the top (kind 0), its two sides down into the void (1), rails of light along its edges (2).
    struct LV {
        float x, y, z;
        float kind, across, p0, p1;
    };
    std::vector<LV> v;
    std::vector<u16> idx;
    const float hw = 5.0f, z0 = -6.0f, z1 = len + 4.0f;
    const int segs = 24;
    auto quad = [&](LV a, LV b, LV c, LV d) {
        const u16 base = u16(v.size());
        v.push_back(a), v.push_back(b), v.push_back(c), v.push_back(d);
        idx.insert(idx.end(), {base, u16(base + 1), u16(base + 2), base, u16(base + 2), u16(base + 3)});
    };
    for (int s = 0; s < segs; ++s) {
        const float za = z0 + (z1 - z0) * float(s) / float(segs), zb = z0 + (z1 - z0) * float(s + 1) / float(segs);
        quad({-hw, 0, za, 0, 0, 0, 0}, {hw, 0, za, 0, 1, 0, 0}, {hw, 0, zb, 0, 1, 0, 0}, {-hw, 0, zb, 0, 0, 0, 0});
        for (int side = -1; side <= 1; side += 2) {
            const float x = float(side) * hw;
            quad({x, 0, za, 1, 0, 0, 0}, {x, -1.6f, za, 1, 0, 0, 0}, {x, -1.6f, zb, 1, 0, 0, 0}, {x, 0, zb, 1, 0, 0, 0});
            const float xi = x - float(side) * 0.06f;
            quad({xi, 0.08f, za, 2, 0, 0, 0}, {x, 0.08f, za, 2, 0, 0, 0}, {x, 0.08f, zb, 2, 0, 0, 0}, {xi, 0.08f, zb, 2, 0, 0, 0});
        }
    }
    if (vboLane_) glDeleteBuffers(1, &vboLane_);
    if (iboLane_) glDeleteBuffers(1, &iboLane_);
    glBindVertexArray(vaoLane_);
    vboLane_ = makeBuffer(GL_ARRAY_BUFFER, GLsizeiptr(sizeof(LV) * v.size()), v.data(), GL_STATIC_DRAW);
    iboLane_ = makeBuffer(GL_ELEMENT_ARRAY_BUFFER, GLsizeiptr(sizeof(u16) * idx.size()), idx.data(), GL_STATIC_DRAW);
    attrib(0, 3, GL_FLOAT, GL_FALSE, sizeof(LV), 0, 0);
    attrib(1, 4, GL_FLOAT, GL_FALSE, sizeof(LV), offsetof(LV, kind), 0);
    glBindVertexArray(0);
    laneIndices_ = int(idx.size());
}

void Renderer::bindMeshVao(const GpuMesh& m) {
    glBindVertexArray(vaoMesh_);
    glBindBuffer(GL_ARRAY_BUFFER, m.vbo);
    attrib(0, 3, GL_FLOAT, GL_FALSE, sizeof(MeshVertex), offsetof(MeshVertex, px), 0);
    attrib(1, 4, GL_BYTE, GL_TRUE, sizeof(MeshVertex), offsetof(MeshVertex, nx), 0);
    attrib(2, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(MeshVertex), offsetof(MeshVertex, r), 0);
    attrib(3, 4, GL_UNSIGNED_BYTE, GL_FALSE, sizeof(MeshVertex), offsetof(MeshVertex, part), 0);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m.ibo);
}

void Renderer::drawUi(const UiBatch& b, float opacity) {
    if (b.quads() == 0) return;
    stream(vboText_, GLsizeiptr(sizeof(UiVertex) * UiBatch::kMaxQuads * 4), b.vertices(), GLsizeiptr(sizeof(UiVertex) * size_t(b.quads()) * 4));
    glUseProgram(pText_);
    glUniform1f(uTextSpread_, fontSpread());
    glUniform1f(uTextOpacity_, opacity);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, atlas_);
    glBindVertexArray(vaoText_);
    glDrawElements(GL_TRIANGLES, b.quads() * 6, GL_UNSIGNED_SHORT, nullptr);
    glBindVertexArray(0);
    ++drawCalls_;
}

void Renderer::draw(const FrameDraw& d, GLuint fbo, int w, int h) {
    drawCalls_ = 0;
    resize(w, h);
    FrameUniforms fu = d.fu;
    fu.time.z = post_.format().outScale;
    fu.time.w = float(tier_);
    fu.screen = V4(float(w), float(h), 1.0f / float(w), 1.0f / float(h));
    glBindBuffer(GL_UNIFORM_BUFFER, ubo_);
    glBufferData(GL_UNIFORM_BUFFER, sizeof(FrameUniforms), &fu, GL_DYNAMIC_DRAW);
    glBindBufferBase(GL_UNIFORM_BUFFER, kFrameBinding, ubo_);

    if (d.scene) {
        // 1. The flood's light map.
        const int shots = minv(d.shotCount, kMaxShots);
        stream(vboShot_, sizeof(ShotInst) * kMaxShots, d.shots, GLsizeiptr(sizeof(ShotInst) * size_t(shots)));
        light_.bind();
        glClearColor(0, 0, 0, 0);
        glClear(GL_COLOR_BUFFER_BIT);
        glDisable(GL_DEPTH_TEST);
        glEnable(GL_BLEND);
        glBlendFunc(GL_ONE, GL_ONE);
        if (shots) {
            glUseProgram(pLight_);
            glBindVertexArray(vaoLight_);
            glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, shots);
            ++drawCalls_;
        }

        // 2. The scene in HDR.
        post_.scene.bind();
        glClearColor(0, 0, 0, 1);
        glClearDepthf(1.0f);
        glDepthMask(GL_TRUE);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, light_.color);
        // the sky
        glDisable(GL_BLEND);
        glDisable(GL_DEPTH_TEST);
        glDepthMask(GL_FALSE);
        glUseProgram(pSky_);
        glUniform4f(uSkySun_, d.sun.x, d.sun.y, d.sun.z, d.sun.w);
        glBindVertexArray(vaoEmpty_);
        glDrawArrays(GL_TRIANGLES, 0, 3);
        ++drawCalls_;
        // the lane
        glEnable(GL_DEPTH_TEST);
        glDepthFunc(GL_LEQUAL);
        glDepthMask(GL_TRUE);
        glEnable(GL_CULL_FACE);
        glCullFace(GL_BACK);
        glFrontFace(GL_CCW);
        if (laneIndices_) {
            glDisable(GL_CULL_FACE);
            glUseProgram(pLane_);
            glBindVertexArray(vaoLane_);
            glDrawElements(GL_TRIANGLES, laneIndices_, GL_UNSIGNED_SHORT, nullptr);
            ++drawCalls_;
        }
        // lit meshes by instance
        glDisable(GL_CULL_FACE);  // the mesher's winding is not trusted to face out everywhere; depth does the work
        const int inst = minv(d.instCount, kMaxInst);
        stream(vboInst_, sizeof(MeshInst) * kMaxInst, d.inst, GLsizeiptr(sizeof(MeshInst) * size_t(inst)));
        for (int k = 0; k < d.drawCount; ++k) {
            const MeshDraw& md = d.draws[k];
            if (md.mesh < 0 || md.mesh >= meshCount_ || md.count <= 0 || md.first + md.count > inst) continue;
            const GpuMesh& g = meshes_[md.mesh];
            GLuint prog = pMesh_;
            if (md.prog == kProgCreature) prog = pCreature_;
            else if (md.prog == kProgMountain) prog = pMountain_;
            glUseProgram(prog);
            if (md.prog == kProgCreature && md.rig) {
                glUniform4fv(uCrPivot_, 8, &md.rig->pivot[0].x);
                glUniform4fv(uCrAnim_, 8, &md.rig->anim[0].x);
            }
            if (md.prog == kProgMountain && d.chunkOff) {
                glUniform4fv(uMoOff_, 48, &d.chunkOff[0].x);
                glUniform4fv(uMoAxis_, 48, &d.chunkAxis[0].x);
                glUniform4fv(uMoC_, 48, &d.chunkC[0].x);
            }
            bindMeshVao(g);
            glBindBuffer(GL_ARRAY_BUFFER, vboInst_);
            inst4(4, 3, sizeof(MeshInst), sizeof(MeshInst) * size_t(md.first));
            glDrawElementsInstanced(GL_TRIANGLES, g.indices, GL_UNSIGNED_INT, nullptr, md.count);
            ++drawCalls_;
        }
        // the shots' solid bodies (GLOWTIDE's wisps), written to depth so a flood of them sorts itself
        if (shots) {
            glUseProgram(pShot_);
            glUniform1i(uShotPass_, 0);
            glBindVertexArray(vaoShot_);
            glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, shots);
            ++drawCalls_;
        }
        glBindVertexArray(0);
        // decals: shadows darken (alpha), the rest add light
        const int decals = minv(d.decalCount, kMaxDecals);
        glDepthMask(GL_FALSE);
        if (decals) {
            stream(vboDecal_, sizeof(DecalInst) * kMaxDecals, d.decals, GLsizeiptr(sizeof(DecalInst) * size_t(decals)));
            glUseProgram(pDecal_);
            glBindVertexArray(vaoDecal_);
            glEnable(GL_BLEND);
            const int shadows = minv(d.shadowDecals, decals);
            if (shadows) {
                glBlendFunc(GL_ZERO, GL_ONE_MINUS_SRC_ALPHA);
                glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, shadows);
                ++drawCalls_;
            }
            if (decals > shadows) {
                glBlendFunc(GL_ONE, GL_ONE);
                glBindBuffer(GL_ARRAY_BUFFER, vboDecal_);
                inst4(0, 3, sizeof(DecalInst), sizeof(DecalInst) * size_t(shadows));
                glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, decals - shadows);
                inst4(0, 3, sizeof(DecalInst), 0);
                ++drawCalls_;
            }
        }
        // additive light: glass, shots, ribbons, particles
        glEnable(GL_BLEND);
        glBlendFunc(GL_ONE, GL_ONE);
        const int glass = minv(d.glassCount, kMaxGlass);
        if (glass) {
            stream(vboGlass_, sizeof(GlassInst) * kMaxGlass, d.glass, GLsizeiptr(sizeof(GlassInst) * size_t(glass)));
            glUseProgram(pGlass_);
            glBindVertexArray(vaoGlass_);
            glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, glass);
            ++drawCalls_;
        }
        if (shots) {  // and their light: halos and streaks
            glUseProgram(pShot_);
            glUniform1i(uShotPass_, 1);
            glBindVertexArray(vaoShot_);
            glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, shots);
            ++drawCalls_;
        }
        const int ribbons = minv(d.ribbonCount, kMaxRibbons);
        if (ribbons) {
            stream(vboRibbon_, sizeof(RibbonInst) * kMaxRibbons, d.ribbons, GLsizeiptr(sizeof(RibbonInst) * size_t(ribbons)));
            glUseProgram(pRibbon_);
            glBindVertexArray(vaoRibbon_);
            glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 18, ribbons);
            ++drawCalls_;
        }
        if (d.fx && d.fxCapacity > 0) {
            const int n = minv(d.fxCapacity, kMaxFx);
            if (d.fxDirty) {
                glBindBuffer(GL_ARRAY_BUFFER, vboFx_);
                glBufferSubData(GL_ARRAY_BUFFER, 0, GLsizeiptr(sizeof(FxInst) * size_t(n)), d.fx);
            }
            glUseProgram(pFx_);
            glBindVertexArray(vaoFx_);
            glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, n);
            ++drawCalls_;
        }
        glBindVertexArray(0);
        glDepthMask(GL_TRUE);
        glDisable(GL_DEPTH_TEST);
        glDisable(GL_BLEND);

        // 3. The lens: bloom, tone map, the world's grade, FXAA into the output.
        CompositeParams comp = d.comp;
        if (tier_ == 0) comp.fxaa = false, comp.bloomLevels = minv(comp.bloomLevels, 4), comp.grain = 0;
        post_.finish(fbo, w, h, comp, d.frameIndex);
    } else {
        glBindFramebuffer(GL_FRAMEBUFFER, fbo);
        glViewport(0, 0, w, h);
        glClearColor(0.03f, 0.02f, 0.06f, 1);
        glClear(GL_COLOR_BUFFER_BIT);
    }

    // 4. The HUD and screens, never bloomed.
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glViewport(0, 0, w, h);
    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    if (d.labels) drawUi(*d.labels, 1.0f);
    if (d.ui) drawUi(*d.ui, d.uiOpacity);
    glDisable(GL_BLEND);
}

}  // namespace g2
