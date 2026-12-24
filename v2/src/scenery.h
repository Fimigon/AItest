// Large pictures: the logo, the title view and the opening story, plus fish.
#pragma once
#include "props.h"
#include "screen.h"
#include "terrain.h"
#include "world.h"

inline void fishDraw(Canvas& c, const FishKind& f, bool known) {
    uint32_t col = known ? f.col : 0x33234d, bel = known ? f.belly : 0x33234d;
    if (f.shape == 4) {
        c.shape(svg("M -30 0 C -14 -8 -10 -24 2 -24 C 14 -20 26 -10 34 0 C 26 10 14 20 2 24 C -10 24 -14 8 -30 0 Z"), col, INK, 4);
        c.stroke(svg("M -28 0 L -42 4"), INK, 5);
        if (known) for (V p : {V{6, -12}, V{8, 11}, V{-6, 0}, V{-2, -13}, V{16, 0}}) star(c, p.x, p.y, 6, hex(bel));
    } else {
        float L = f.shape == 2 ? 36.f : f.shape == 3 ? 21.f : 26.f, H = f.shape == 2 ? 9.f : f.shape == 3 ? 20.f : f.shape == 1 ? 16.f : 12.f;
        c.shape(Path{{{-L + 6, 0}, {-L - 13, -13}, {-L - 7, 0}, {-L - 13, 13}}}, col, INK, 4);
        c.shape(Path{{{-8, -H + 2}, {2, -H - 9}, {12, -H + 3}}}, col, INK, 4);
        Path b = ell(0, 0, L, H);
        c.shape(b, col, INK, 4);
        c.clip(b);
        c.fill(ell(4, H * .8f, L, H * .75f), bel);
        if (known && f.shape == 1) { c.fill(ell(-9, -5, 7, 6), bel); c.fill(ell(6, -10, 6, 5), bel); }
        if (known && f.shape == 0) for (int i = 0; i < 3; i++) c.stroke(Path{{{-12.f + i * 9, -H}, {-15.f + i * 9, 1}}}, bel, 2.6f);
        c.unclip();
        if (f.shape == 3) for (int i = 0; i < 7; i++) { float a = -2.8f + i * .42f; c.stroke(Path{{{std::cos(a) * L, std::sin(a) * H}, {std::cos(a) * (L + 7), std::sin(a) * (H + 7)}}}, INK, 3); }
        if (f.shape == 2) c.stroke(svg("M 30 4 L 38 12 M 27 6 L 30 15"), INK, 2.5f);
    }
    if (known) { float x = f.shape == 2 ? 26.f : f.shape == 4 ? 20.f : 14.f; c.fill(ell(x, -3, 4, 4), 0xffffff); c.fill(ell(x + 1, -3, 2.6f, 3), INK); }
}

inline void logo(Canvas& c) {  // "Mochi", hand drawn letters; about 560 x 190
    Path letters[] = {svg("M 18 130 L 26 34 L 70 98 L 116 32 L 126 130"), ell(186, 96, 33, 33), svg("M 298 72 C 276 52 240 64 240 98 C 240 132 278 142 300 120"),
                      svg("M 338 18 L 338 130 M 338 96 C 344 58 398 56 398 96 L 398 130"), svg("M 446 72 L 446 130")};
    c.push(); c.move(40, 34);
    for (int pass = 0; pass < 4; pass++) for (auto& l : letters) {
        if (pass == 0) { c.push(); c.move(0, 9); c.stroke(l, 0x120c1f, 46); c.pop(); c.stroke(l, 0x120c1f, 46); }
        if (pass == 1) { c.stroke(l, 0xfff0dc, 36); }
        if (pass == 2) { c.stroke(l, 0xcf4b72, 25); }
        if (pass == 3) { c.push(); c.move(-1, -3); c.stroke(l, 0xef7a92, 18); c.move(-3, -3); c.stroke(l, 0xffaeb5, 6); c.pop(); }
    }
    // cat ears on the M, a moon in the o, a bell over the i
    for (int s = 0; s < 2; s++) { float x = s ? 118.f : 24.f; c.shape(Path{{{x - 19, 20}, {x + (s ? 9.f : -9.f), -20}, {x + 19, 14}}}, 0xef7a92, 0x120c1f, 7); c.fill(Path{{{x - 8, 13}, {x + (s ? 6.f : -6.f), -6}, {x + 9, 10}}}, 0xffdcd6); }
    c.fill(ell(186, 96, 21, 21), 0xffd766); c.fill(ell(195, 90, 17, 17), 0xeda83f); c.fill(ell(180, 100, 12, 13), 0xfff3b0);
    c.push(); c.move(446, 0); c.scale(.62f, .62f); moonBell(c, true); c.pop();
    c.pop();
}

// Flat bands of the palette with dithered seams, dark at the top.
inline Spr sky(const std::vector<uint32_t>& ramp, float bend = 1) {
    Spr s; s.w = PW; s.h = PH; s.p.resize((size_t)PW * PH);
    for (int y = 0; y < PH; y++) for (int x = 0; x < PW; x++) {
        float v = std::pow(y / (float)PH, bend) * (ramp.size() - 1) + (BAYER[y & 3][x & 3] - 7.5f) / 16 * .55f;
        s.p[(size_t)y * PW + x] = 0xff000000 | ramp[(size_t)std::clamp((int)std::lround(v), 0, (int)ramp.size() - 1)];
    }
    return s;
}
inline void paste(Spr& d, const Spr& s, int X, int Y) {
    for (int y = 0; y < s.h; y++) for (int x = 0; x < s.w; x++) {
        int u = x + X - (int)s.ox, v = y + Y - (int)s.oy;
        uint32_t c = s.p[(size_t)y * s.w + x];
        if (c >> 24 && u >= 0 && v >= 0 && u < d.w && v < d.h) d.p[(size_t)v * d.w + u] = Screen::over(d.p[(size_t)v * d.w + u], c);
    }
}
// A hill: solid colour, a lit rim and scattered darker clumps.
inline void hill(Spr& d, float base, float amp, float freq, float seed, uint32_t col, uint32_t rim, uint32_t deep) {
    for (int x = 0; x < d.w; x++) {
        int top = (int)(base + amp * (std::sin(x * freq + seed) + .5f * std::sin(x * freq * 2.3f + seed * 2)) + 5 * noise(x * .09f + seed, 1));
        for (int y = std::max(0, top); y < d.h; y++) {
            int k = y - top;
            float n = noise(x * .06f + seed * 7, y * .12f);
            d.p[(size_t)y * d.w + x] = 0xff000000 | (k < 2 ? rim : k < 9 && n > .55f ? rim : n < .36f + k * .0016f ? deep : col);
        }
    }
}
inline void vistaMoon(Spr& d, int X, int Y, int r, bool sun) {
    for (int y = -r - 26; y <= r + 26; y++) for (int x = -r - 26; x <= r + 26; x++) {
        int u = X + x, v = Y + y;
        if (u < 0 || v < 0 || u >= d.w || v >= d.h) continue;
        float q = std::sqrt((float)x * x + y * y);
        uint32_t& o = d.p[(size_t)v * d.w + u];
        if (q > r) { int b = BAYER[v & 3][u & 3]; if (q < r + 10 ? b < 5 : q < r + 24 && b < 2) o = 0xff000000 | (sun ? 0xfff3b0 : 0x8a62cf); continue; }
        float cr = std::min({std::hypot(x + r * .35f, y + r * .2f) / (r * .26f), std::hypot(x - r * .4f, y - r * .35f) / (r * .2f), std::hypot(x - r * .1f, y + r * .55f) / (r * .13f), std::hypot(x + r * .3f, y - r * .5f) / (r * .15f)});
        bool shade = std::hypot(x + r * .22f, y + r * .22f) > r * .98f;
        o = 0xff000000 | (sun ? (shade ? 0xeda83f : 0xffd766) : cr < 1 ? 0xf4d9b0 : shade ? 0xf4d9b0 : 0xfff3b0);
    }
}
enum { VS_NIGHT, VS_DAWN, VS_DUSK };
inline Spr vista(int kind) {
    static const std::vector<uint32_t> R[3] = {{0x120c1f, 0x1f1633, 0x1b2347, 0x2a3a6e, 0x3a2474, 0x5d3ca3, 0x8a62cf, 0xcf4b72, 0xef7a92},
                                               {0x5f85c4, 0x8fb4e3, 0xc3dcf5, 0xfff0dc, 0xffdcd6, 0xffaeb5},
                                               {0x3a2474, 0x5d3ca3, 0x962f5e, 0xcf4b72, 0xef7a92, 0xf98a5e, 0xffd766, 0xfff3b0}};
    Spr d = sky(R[kind], kind == VS_NIGHT ? 1.3f : 1.1f);
    bool night = kind == VS_NIGHT;
    if (night) for (int i = 0; i < 150; i++) {
        int x = (int)rnd(0, PW), y = (int)(rnd(0, 1) * rnd(0, 1) * 230); uint32_t c = i % 5 ? 0xffc3dcf5 : 0xfffff3b0;
        d.p[(size_t)y * PW + x] = c;
        if (i % 9 == 0 && x > 1 && x < PW - 2 && y > 1) for (int k : {-1, 1, -PW, PW}) d.p[(size_t)y * PW + x + k] = 0xff8a62cf;
    }
    vistaMoon(d, kind == VS_NIGHT ? 186 : 320, kind == VS_NIGHT ? 84 : kind == VS_DAWN ? 196 : 210, night ? 46 : 52, !night);
    static const uint32_t CL[3][5] = {{0x1b2347, 0x2a3a6e, 0x3a2474, 0x5d3ca3, 0x8a62cf}, {0xffaeb5, 0xffdcd6, 0xfff0dc, 0xf2f8ff, 0xf2f8ff}, {0x962f5e, 0xcf4b72, 0xef7a92, 0xffaeb5, 0xffdcd6}};
    for (int i = 0; i < 6; i++) {
        float k = rnd(.7f, 1.3f);
        Spr c = bake(330, 130, 165, 90, k, [&](Canvas& q) {
            std::vector<Puff> b;
            for (int j = 0; j < 6; j++) b.push_back({-90.f + j * 36 + rnd(-8, 8), -rnd(4, 14) - 20 * std::sin(j * .62f), rnd(16, 28)});
            foliage(q, b, CL[kind], 40);
        });
        for (auto& p : c.p) if ((p & 0xffffff) == INK) p = 0xff000000 | CL[kind][0];
        paste(d, c, 40 + i * 118 + (int)rnd(-20, 20), 70 + (int)rnd(0, 70));
    }
    static const uint32_t H[3][3][3] = {{{0x3a2474, 0x5d3ca3, 0x2a3a6e}, {0x1b2347, 0x2a3a6e, 0x1f1633}, {0x17323f, 0x1f4d47, 0x120c1f}}, {{0x86dcc0, 0xb9d567, 0x44aeb0}, {0x7fb552, 0xb9d567, 0x4c9150}, {0x4c9150, 0x7fb552, 0x2f6e4c}}, {{0x962f5e, 0xcf4b72, 0x5c1f4a}, {0x33234d, 0x4d3566, 0x1f1633}, {0x1f4d47, 0x2f6e4c, 0x17323f}}};
    hill(d, 232, 13, .012f, 1, H[kind][0][0], H[kind][0][1], H[kind][0][2]);
    hill(d, 266, 11, .017f, 4, H[kind][1][0], H[kind][1][1], H[kind][1][2]);
    auto put = [&](float s, int x, int y, auto fn) { paste(d, bake(300, 330, 150, 300, s, fn), x, y); };
    put(.62f, 250, 282, [&](Canvas& c) { bellTower(c); c.move(0, -170); moonBell(c, kind != VS_NIGHT); });
    static const uint32_t RF[4][2] = {{0xef7a92, 0xcf4b72}, {0x5f85c4, 0x3e5a99}, {0x7fb552, 0x4c9150}, {0xeda83f, 0xc9772f}};
    int hx[] = {58, 156, 352, 520}, hy[] = {300, 293, 296, 306};
    for (int i = 0; i < 4; i++) put(.62f, hx[i], hy[i], [&](Canvas& c) { cottage(c, 0, 0, 1, RF[i][0], RF[i][1]); });
    hill(d, 306, 8, .02f, 9, H[kind][2][0], H[kind][2][1], H[kind][2][2]);
    for (int i = 0; i < 9; i++) { int x = i * 82 - 6 + (int)rnd(-14, 14), k = i % 3; put(rnd(.5f, .8f), x, 326 + (int)rnd(0, 16), [&](Canvas& c) { tree(c, 0, 0, 1, k == 1); }); }
    return d;
}
