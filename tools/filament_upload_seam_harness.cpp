/* filament_upload_seam_harness — mirror cycle 439
 * (Android PR58 e66ea600: FilamentTextureUploads
 * sole PixelBufferDescriptor seam + ToneMapper
 * glow grading). Pure plans + static guard audit
 * computed FOR REAL by the stub; no Qt/Filament/
 * Vulkan/GPU verb (D-C439-3). CONTRACT CHECK ONLY
 * (see docs/C439-FILAMENT-UPLOAD-SEAM-PARAMETERS.md).
 * Replays FilamentDeprecationGuardTest vectors in
 * Kotlin and C++ dialects plus mutated sources. */
#include <cstdio>
#include <cstring>
#include <string>
#include "linkpoint_base.h"
static int failures = 0, checks = 0;
static void ck(const char* n, long long got, long long want) {
    checks++; const int ok = got == want;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", n);
    if (!ok) { std::printf("      got %lld want %lld\n", got, want); failures++; }
}
static void cks(const char* n, const char* got, const char* want) {
    checks++; const int ok = got && std::strcmp(got, want) == 0;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", n);
    if (!ok) { std::printf("      got [%s] want [%s]\n", got ? got : "(null)", want); failures++; }
}
static LpFilamentUploadPlan plan(int kind, int level, int x, int y,
    int z, int w, int h, int d, int fmt, int type, long long buf) {
    LpFilamentUploadPlan p{};
    ck("plan rc", lp_filament_upload_plan(kind, level, x, y, z,
        w, h, d, fmt, type, buf, &p), LP_OK);
    return p;
}
static LpFilamentGuardAudit audit(const std::string& s, int seam,
    int dialect) {
    LpFilamentGuardAudit a{};
    ck("audit rc", lp_filament_guard_audit(s.c_str(), seam,
        dialect, &a), LP_OK);
    return a;
}
static std::string read_file(const char* path) {
    std::FILE* f = std::fopen(path, "rb");
    if (!f) return std::string();
    std::string s; char buf[4096]; size_t n;
    while ((n = std::fread(buf, 1, sizeof buf, f)) > 0)
        s.append(buf, n);
    std::fclose(f); return s;
}
int main() {
    /* --- upload plans: three overloads --- */
    {
        auto p = plan(0, 0, 9, 9, 9, 9, 9, 9, 2, 0, -1);
        ck("full kind", p.kind, 0); ck("full level", p.level, 0);
        ck("full x forced 0", p.x_offset, 0);
        ck("full y forced 0", p.y_offset, 0);
        ck("full z forced 0", p.z_offset, 0);
        ck("full width texture -1", p.width, -1);
        ck("full height texture -1", p.height, -1);
        ck("full depth 1", p.depth, 1);
        ck("full RGBA/UBYTE bpp 4", p.bytes_per_pixel, 4);
        ck("full byte size unknown", (long long)p.byte_size, -1);
        ck("full buffer unknown", p.buffer_sufficient, -1);
        ck("full descriptor once", p.descriptor_constructions, 1);
        ck("full via seam", p.via_seam, 1);
    }
    {
        /* GpuTextures media dirty rect */
        auto p = plan(1, 0, 3, 5, 7, 16, 8, 9, 2, 0, 512);
        ck("subrect x", p.x_offset, 3); ck("subrect y", p.y_offset, 5);
        ck("subrect z forced 0", p.z_offset, 0);
        ck("subrect w", p.width, 16); ck("subrect h", p.height, 8);
        ck("subrect depth forced 1", p.depth, 1);
        ck("subrect bytes 16*8*4", (long long)p.byte_size, 512);
        ck("subrect buffer exact ok", p.buffer_sufficient, 1);
        auto q = plan(1, 0, 3, 5, 0, 16, 8, 1, 2, 0, 511);
        ck("subrect buffer short", q.buffer_sufficient, 0);
        auto r = plan(1, 2, 0, 0, 0, 1, 1, 1, 0, 0, 1);
        ck("subrect R/UBYTE bpp 1", r.bytes_per_pixel, 1);
        ck("subrect R bytes 1", (long long)r.byte_size, 1);
        ck("subrect level kept", r.level, 2);
    }
    {
        /* Materials white cubemap face + Reflections */
        for (int face = 0; face < 6; face++) {
            auto p = plan(2, 0, 0, 0, face, 1, 1, 1, 2, 0, 4);
            ck("cube face z", p.z_offset, face);
            ck("cube face bytes 4", (long long)p.byte_size, 4);
            ck("cube face buffer ok", p.buffer_sufficient, 1);
        }
        auto p = plan(2, 3, 0, 0, 4, 32, 32, 1, 1, 1, 4096);
        ck("refl RGB/10F bpp 4", p.bytes_per_pixel, 4);
        ck("refl bytes 32*32*4", (long long)p.byte_size, 4096);
        ck("refl level", p.level, 3); ck("refl face", p.z_offset, 4);
        auto q = plan(2, 0, 0, 0, 0, 4, 4, 3, 2, 0, -1);
        ck("slice depth bytes", (long long)q.byte_size, 192);
    }
    {
        /* unknown format/type pairs: -1, never guessed */
        const int pairs[][2] = {{0,1},{1,0},{2,1}};
        for (auto& pr : pairs) {
            auto p = plan(1, 0, 0, 0, 0, 8, 8, 1, pr[0], pr[1], 9999);
            ck("unknown pair bpp -1", p.bytes_per_pixel, -1);
            ck("unknown pair bytes -1", (long long)p.byte_size, -1);
            ck("unknown pair buffer -1", p.buffer_sufficient, -1);
        }
        /* overflow: byte size -1, plan still valid */
        auto p = plan(2, 0, 0, 0, 0, 2000000000, 2000000000, 2,
            2, 0, -1);
        ck("overflow bytes -1", (long long)p.byte_size, -1);
    }
    {
        LpFilamentUploadPlan p{};
        ck("bad kind", lp_filament_upload_plan(3,0,0,0,0,1,1,1,2,0,-1,&p), LP_INVALID_ARGUMENT);
        ck("neg kind", lp_filament_upload_plan(-1,0,0,0,0,1,1,1,2,0,-1,&p), LP_INVALID_ARGUMENT);
        ck("neg level", lp_filament_upload_plan(0,-1,0,0,0,1,1,1,2,0,-1,&p), LP_INVALID_ARGUMENT);
        ck("bad format", lp_filament_upload_plan(0,0,0,0,0,1,1,1,3,0,-1,&p), LP_INVALID_ARGUMENT);
        ck("bad type", lp_filament_upload_plan(0,0,0,0,0,1,1,1,2,2,-1,&p), LP_INVALID_ARGUMENT);
        ck("subrect neg x", lp_filament_upload_plan(1,0,-1,0,0,1,1,1,2,0,-1,&p), LP_INVALID_ARGUMENT);
        ck("subrect zero w", lp_filament_upload_plan(1,0,0,0,0,0,1,1,2,0,-1,&p), LP_INVALID_ARGUMENT);
        ck("subrect zero h", lp_filament_upload_plan(1,0,0,0,0,1,0,1,2,0,-1,&p), LP_INVALID_ARGUMENT);
        ck("slice neg z", lp_filament_upload_plan(2,0,0,0,-1,1,1,1,2,0,-1,&p), LP_INVALID_ARGUMENT);
        ck("slice zero depth", lp_filament_upload_plan(2,0,0,0,0,1,1,0,2,0,-1,&p), LP_INVALID_ARGUMENT);
        ck("null out", lp_filament_upload_plan(0,0,0,0,0,1,1,1,2,0,-1,nullptr), LP_INVALID_ARGUMENT);
    }
    /* --- seven call sites --- */
    {
        const char* names[7] = {"GpuTextures.mediaDirtyRect",
            "GpuTextures.placeholder", "GpuTextures.decoded",
            "Materials.white", "Materials.whiteCubemap",
            "ReflectionsManager.cubemap", "Terrain.composition"};
        const int kind[7] = {1,0,0,0,2,2,0};
        const int fmt[7]  = {2,2,2,2,2,1,0};
        const int type[7] = {0,0,0,0,0,1,0};
        for (int i = 0; i < 7; i++) {
            LpFilamentUploadCallSite s{}; const char* name = nullptr;
            ck("callsite rc", lp_filament_upload_callsite(i, &s, &name), LP_OK);
            cks("callsite name", name, names[i]);
            ck("callsite kind", s.kind, kind[i]);
            ck("callsite format", s.format, fmt[i]);
            ck("callsite type", s.type, type[i]);
            ck("callsite depth 1", s.depth, 1);
        }
        LpFilamentUploadCallSite s{}; const char* name = nullptr;
        lp_filament_upload_callsite(2, &s, &name);
        ck("decoded mipmaps after", s.generate_mipmaps_after, 1);
        lp_filament_upload_callsite(3, &s, &name);
        ck("white 1x1 w", s.width, 1); ck("white 1x1 h", s.height, 1);
        ck("white level 0", s.level, 0); ck("white faces 1", s.face_count, 1);
        lp_filament_upload_callsite(4, &s, &name);
        ck("white cube faces 6", s.face_count, 6);
        ck("white cube 1x1", s.width, 1);
        lp_filament_upload_callsite(5, &s, &name);
        ck("refl level loop", s.level_loop, 1);
        ck("refl level -1", s.level, -1);
        ck("refl faces 6", s.face_count, 6);
        ck("refl size variable", s.width, -1);
        lp_filament_upload_callsite(6, &s, &name);
        ck("terrain R format", s.format, LP_FUP_FORMAT_R);
        ck("callsite oob", lp_filament_upload_callsite(7, &s, &name), LP_INVALID_ARGUMENT);
        ck("callsite neg", lp_filament_upload_callsite(-1, &s, &name), LP_INVALID_ARGUMENT);
    }
    /* --- glow grading: curve mapping + order --- */
    {
        const int mapper[4] = {0,1,2,0}; /* NEUTRAL->Linear */
        for (int curve = 0; curve < 4; curve++) {
            for (int old = 0; old < 2; old++) {
                LpFilamentGlowGradingPlan g{};
                ck("grading rc", lp_filament_glow_grading_plan(
                    1, curve, 0.5, 1.1, 0.9, 6500.0, old, &g), LP_OK);
                ck("grading build", g.build_grading, 1);
                ck("grading mapper", g.mapper, mapper[curve]);
                ck("grading view new", g.view_set, 1);
                ck("grading destroy old", g.destroy_old, old);
                ck("grading post on", g.post_processing_enabled, 1);
                ck("grading tint 0", g.tint == 0.0, 1);
                ck("grading exposure kept", g.exposure_ev == 0.5, 1);
                ck("grading temp kept", g.temperature == 6500.0, 1);
                ck("step build first", g.steps[0], 1);
                ck("step view second", g.steps[1], 2);
                ck("step applied third", g.steps[2], 4);
                if (old) {
                    ck("step destroy after view", g.steps[3], 6);
                    ck("step post last", g.steps[4], 7);
                    ck("step padding", g.steps[5], -1);
                } else {
                    ck("step post after applied", g.steps[3], 7);
                    ck("step padding no-old", g.steps[4], -1);
                }
            }
        }
        for (int old = 0; old < 2; old++) {
            LpFilamentGlowGradingPlan g{};
            /* curve unread when no post: even invalid passes */
            ck("no-post rc", lp_filament_glow_grading_plan(
                0, 99, 0, 1, 1, 0, old, &g), LP_OK);
            ck("no-post no build", g.build_grading, 0);
            ck("no-post mapper -1", g.mapper, -1);
            ck("no-post view null", g.view_set, 0);
            ck("no-post post unchanged", g.post_processing_enabled, -1);
            ck("no-post step clear first", g.steps[0], 3);
            ck("no-post step applied null", g.steps[1], 5);
            ck("no-post destroy step", g.steps[2], old ? 6 : -1);
        }
        LpFilamentGlowGradingPlan g{};
        ck("bad curve post", lp_filament_glow_grading_plan(1,4,0,1,1,0,0,&g), LP_INVALID_ARGUMENT);
        ck("neg curve post", lp_filament_glow_grading_plan(1,-1,0,1,1,0,0,&g), LP_INVALID_ARGUMENT);
        ck("grading null out", lp_filament_glow_grading_plan(1,0,0,1,1,0,0,nullptr), LP_INVALID_ARGUMENT);
    }
    /* --- destroy order --- */
    {
        LpFilamentGradingDestroyPlan d{};
        ck("destroy rc", lp_filament_grading_destroy_plan(1, &d), LP_OK);
        ck("destroy count", d.step_count, 4);
        ck("destroy clear first", d.steps[0], 1);
        ck("destroy grading second", d.steps[1], 2);
        ck("destroy applied null third", d.steps[2], 3);
        ck("destroy view last", d.steps[3], 4);
        ck("destroy no-applied rc", lp_filament_grading_destroy_plan(0, &d), LP_OK);
        ck("destroy no-applied count", d.step_count, 3);
        ck("destroy no-applied clear", d.steps[0], 1);
        ck("destroy no-applied view last", d.steps[2], 4);
        ck("destroy null out", lp_filament_grading_destroy_plan(1, nullptr), LP_INVALID_ARGUMENT);
    }
    /* --- static guard: Kotlin dialect (Android test) --- */
    {
        const std::string seam =
            "@Suppress(\"DEPRECATION\")\n"
            "private fun pixelBufferDescriptor(b: Buffer) =\n"
            "    Texture.PixelBufferDescriptor(b, f, t)\n"
            "fun a() { setImage(e, 0, pixelBufferDescriptor(b)) }\n"
            "fun b() { setImage(e, 0, 0, 0, w, h, pixelBufferDescriptor(b)) }\n"
            "fun c() { setImage(e, 0, 0, 0, 0, w, h, d, pixelBufferDescriptor(b)) }\n";
        auto a = audit(seam, 1, 0);
        ck("kt seam descriptor refs", a.descriptor_refs, 1);
        ck("kt seam suppress 1", a.suppress_deprecation, 1);
        ck("kt seam setImage 3", a.set_image_calls, 3);
        ck("kt seam isolated flag", (a.flags & LP_FUP_GUARD_DESCRIPTOR_ISOLATED) != 0, 1);
        ck("kt seam suppress flag", (a.flags & LP_FUP_GUARD_SUPPRESS_OK) != 0, 1);
        /* indented suppress still line-anchored */
        auto ind = audit("  @Suppress(\"DEPRECATION\")\nTexture.PixelBufferDescriptor", 1, 0);
        ck("kt indented suppress", ind.suppress_deprecation, 1);
        /* inline (non-anchored) suppress does not count */
        auto inl = audit("x @Suppress(\"DEPRECATION\")\nTexture.PixelBufferDescriptor", 1, 0);
        ck("kt inline suppress 0", inl.suppress_deprecation, 0);
        ck("kt inline suppress flag off", (inl.flags & LP_FUP_GUARD_SUPPRESS_OK) != 0, 0);
        /* second suppress breaks exactly-one */
        auto two = audit(seam + "@Suppress(\"DEPRECATION\")\n", 1, 0);
        ck("kt two suppress", two.suppress_deprecation, 2);
        ck("kt two suppress flag off", (two.flags & LP_FUP_GUARD_SUPPRESS_OK) != 0, 0);
        /* non-seam file referencing descriptor: violation */
        auto bad = audit("tex.setImage(e, 0, Texture.PixelBufferDescriptor(b, f, t))", 0, 0);
        ck("kt non-seam descriptor 1", bad.descriptor_refs, 1);
        ck("kt non-seam isolated off", (bad.flags & LP_FUP_GUARD_DESCRIPTOR_ISOLATED) != 0, 0);
        auto good = audit("tex.uploadImage(e, 0, b, f, t)", 0, 0);
        ck("kt non-seam uploadImage 1", good.upload_image_calls, 1);
        ck("kt non-seam isolated on", (good.flags & LP_FUP_GUARD_DESCRIPTOR_ISOLATED) != 0, 1);
    }
    /* --- static guard: WorldRenderer form --- */
    {
        const std::string renderer =
            "val tm = when (c) { LINEAR -> ToneMapper.Linear() "
            "ACES -> ToneMapper.ACES() FILMIC -> ToneMapper.Filmic() "
            "NEUTRAL -> ToneMapper.Linear() }\n"
            "val g = ColorGrading.Builder().toneMapper(tm)"
            ".exposure(e).contrast(c).saturation(s)"
            ".whiteBalance(t, 0f).build(engine)\n"
            "view.colorGrading = g\n"
            "fun destroy() {\n"
            "  view.colorGrading = null\n"
            "  appliedColorGrading?.let { engine.destroyColorGrading(it) }\n"
            "  engine.destroyView(view)\n}\n";
        auto a = audit(renderer, 0, 0);
        ck("renderer linear refs 2", a.linear_mapper_refs, 2);
        ck("renderer aces refs 1", a.aces_mapper_refs, 1);
        ck("renderer filmic refs 1", a.filmic_mapper_refs, 1);
        ck("renderer linear flag", (a.flags & LP_FUP_GUARD_LINEAR_MAPPER) != 0, 1);
        ck("renderer builder flag", (a.flags & LP_FUP_GUARD_TONEMAPPER_BUILDER) != 0, 1);
        ck("renderer no setToneMapping flag", (a.flags & LP_FUP_GUARD_NO_SET_TONE_MAPPING) != 0, 1);
        ck("renderer no toneMapping flag", (a.flags & LP_FUP_GUARD_NO_TONE_MAPPING) != 0, 1);
        ck("renderer destroy order flag", (a.flags & LP_FUP_GUARD_DESTROY_ORDER) != 0, 1);
        ck("renderer clear before destroy", a.clear_grading_pos < a.destroy_grading_pos, 1);
        ck("renderer destroy before view", a.destroy_grading_pos < a.destroy_view_pos, 1);
        /* deprecated forms break the guard */
        auto dep = audit(renderer + "view.setToneMapping(x)\n"
            "b.toneMapping(ColorGrading.ToneMapping.LINEAR)\n", 0, 0);
        ck("deprecated setToneMapping flag off", (dep.flags & LP_FUP_GUARD_NO_SET_TONE_MAPPING) != 0, 0);
        ck("deprecated toneMapping flag off", (dep.flags & LP_FUP_GUARD_NO_TONE_MAPPING) != 0, 0);
        /* destroy before clear breaks order */
        auto wrong = audit(
            "engine.destroyColorGrading(g)\n"
            "view.colorGrading = null\n"
            "engine.destroyView(view)\n", 0, 0);
        ck("wrong order flag off", (wrong.flags & LP_FUP_GUARD_DESTROY_ORDER) != 0, 0);
        /* missing destroyView breaks order */
        auto miss = audit(
            "view.colorGrading = null\n"
            "engine.destroyColorGrading(g)\n", 0, 0);
        ck("missing destroyView pos -1", miss.destroy_view_pos, -1);
        ck("missing destroyView flag off", (miss.flags & LP_FUP_GUARD_DESTROY_ORDER) != 0, 0);
    }
    /* --- static guard: C++ Linux dialect --- */
    {
        const std::string seam =
            "void upload_image(Texture& t, Engine& e, int level,\n"
            "    void* data, size_t size, Format f, Type ty) {\n"
            "  t.setImage(e, level,\n"
            "      Texture::PixelBufferDescriptor(data, size, f, ty));\n"
            "}\n";
        auto a = audit(seam, 1, 1);
        ck("cpp seam descriptor 1", a.descriptor_refs, 1);
        ck("cpp seam suppress 0", a.suppress_deprecation, 0);
        ck("cpp seam suppress flag on", (a.flags & LP_FUP_GUARD_SUPPRESS_OK) != 0, 1);
        ck("cpp seam isolated on", (a.flags & LP_FUP_GUARD_DESCRIPTOR_ISOLATED) != 0, 1);
        auto bad = audit("tex->setImage(e, 0, Texture::PixelBufferDescriptor(d, s, f, t));", 0, 1);
        ck("cpp non-seam descriptor flag off", (bad.flags & LP_FUP_GUARD_DESCRIPTOR_ISOLATED) != 0, 0);
        ck("cpp non-seam setImage flag off", (bad.flags & LP_FUP_GUARD_SETIMAGE_ISOLATED) != 0, 0);
        const std::string renderer =
            "LinearToneMapper linear; ACESToneMapper aces;\n"
            "FilmicToneMapper filmic;\n"
            "auto* g = ColorGrading::Builder().toneMapper(&linear)"
            ".exposure(e).build(engine);\n"
            "view->setColorGrading(g);\n"
            "view->setColorGrading(nullptr);\n"
            "engine.destroy(appliedColorGrading);\n"
            "engine.destroy(view);\n";
        auto r = audit(renderer, 0, 1);
        ck("cpp renderer linear 1", r.linear_mapper_refs, 1);
        ck("cpp renderer aces 1", r.aces_mapper_refs, 1);
        ck("cpp renderer filmic 1", r.filmic_mapper_refs, 1);
        ck("cpp renderer builder flag", (r.flags & LP_FUP_GUARD_TONEMAPPER_BUILDER) != 0, 1);
        ck("cpp renderer destroy order", (r.flags & LP_FUP_GUARD_DESTROY_ORDER) != 0, 1);
        ck("cpp renderer all guard flags", r.flags, LP_FUP_GUARD_ALL);
        LpFilamentGuardAudit ga{};
        ck("audit null source", lp_filament_guard_audit(nullptr, 0, 0, &ga), LP_INVALID_ARGUMENT);
        ck("audit bad dialect", lp_filament_guard_audit("", 0, 2, &ga), LP_INVALID_ARGUMENT);
        ck("audit null out", lp_filament_guard_audit("", 0, 0, nullptr), LP_INVALID_ARGUMENT);
        auto empty = audit("", 0, 1);
        ck("empty descriptor 0", empty.descriptor_refs, 0);
        ck("empty clear pos -1", empty.clear_grading_pos, -1);
    }
    /* --- actual Linux src/ scan: no renderer surface yet,
     * so no descriptor/setImage/toneMapping anywhere --- */
    {
        const char* files[] = {"src/LoginDialog.cpp",
            "src/SessionController.cpp", "src/main.cpp",
            "include/linkpoint_linux/LoginDialog.h",
            "include/linkpoint_linux/SessionController.h",
            "include/linkpoint_linux/Strings.h"};
        for (const char* f : files) {
            std::string s = read_file(f);
            if (s.empty()) s = read_file((std::string("../") + f).c_str());
            ck("src file found", !s.empty(), 1);
            auto a = audit(s, 0, 1);
            ck("src no descriptor", a.descriptor_refs, 0);
            ck("src no setImage", a.set_image_calls, 0);
            ck("src isolated flag", (a.flags & LP_FUP_GUARD_DESCRIPTOR_ISOLATED) != 0, 1);
            ck("src setImage flag", (a.flags & LP_FUP_GUARD_SETIMAGE_ISOLATED) != 0, 1);
            ck("src no toneMapping flag", (a.flags & LP_FUP_GUARD_NO_TONE_MAPPING) != 0, 1);
        }
    }
    /* --- constants + strings --- */
    {
        const long long want[10] = {3,7,6,1,4,0,1,81,0,1};
        for (int i = 0; i < 10; i++) {
            int64_t v = -1;
            ck("constant rc", lp_filament_upload_constant(i, &v), LP_OK);
            ck("constant value", (long long)v, want[i]);
        }
        int64_t v;
        ck("constant oob", lp_filament_upload_constant(10, &v), LP_INVALID_ARGUMENT);
        const char* s = nullptr;
        ck("string rc", lp_filament_upload_string(0, &s), LP_OK);
        cks("string seam kt", s, "FilamentTextureUploads.kt");
        lp_filament_upload_string(1, &s);
        cks("string seam cpp", s, "FilamentTextureUploads.cpp");
        lp_filament_upload_string(7, &s);
        cks("string linear cpp", s, "LinearToneMapper");
        lp_filament_upload_string(16, &s);
        cks("string filament version", s, "1.81.0");
        lp_filament_upload_string(19, &s);
        cks("string packed type", s, "UINT_10F_11F_11F_REV");
        ck("string oob", lp_filament_upload_string(20, &s), LP_INVALID_ARGUMENT);
    }
    std::printf("%s: %d checks, %d failures\n",
        failures ? "FAIL" : "PASS", checks, failures);
    return failures ? 1 : 0;
}
