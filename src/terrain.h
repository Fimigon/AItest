// Turns a tile map into one big painted background. Each terrain kind is a
// smooth field over the tile grid; thresholds of that field give rounded
// shorelines, paths and pits instead of square tiles.
#pragma once
#include "props.h"
#include "screen.h"
#include <thread>

const int T = 64;

struct Theme {
    uint32_t grassA, grassB, wall, pathA, pathB, pathEdge, waterA, waterB, rim, foam, pit, pitRim;
    Col light;
};
const Theme THEMES[6] = {
    {0x8fd08a, 0x6fbb7c, 0x4f9a6a, 0xecd2a0, 0xdcbb88, 0xb98f62, 0x8fe3e6, 0x3f9fce, 0xf2dfb4, 0xffffff, 0x3a2a50, 0x6a9a5c, {.80f, .78f, 1.02f, 1}},
    {0x9ad58c, 0x74bd7c, 0x4c9464, 0xecd2a0, 0xdab884, 0xb58c60, 0x8fe3e6, 0x3f9fce, 0xe6d6a8, 0xffffff, 0x33244c, 0x5f8f56, {.92f, .86f, 1.02f, 1}},
    {0xf6e4bc, 0xe8cf9e, 0xd9bd8c, 0xfff2d4, 0xeed9ae, 0xcfae7c, 0x7ee0e6, 0x2f86c4, 0xfff6e0, 0xffffff, 0x7a5a50, 0xc9a474, {.90f, .92f, 1.04f, 1}},
    {0x8078ac, 0x675f96, 0x453d6e, 0xa59cd0, 0x8f86be, 0x584f88, 0x62d8f0, 0x2458a8, 0x9a90c8, 0xc8fbff, 0x120c26, 0x4c447c, {.52f, .50f, .76f, 1}},
    {0xf2f7ff, 0xd8e6fb, 0xb8cdee, 0xdcd2dc, 0xc6bccc, 0xa39ab8, 0x9fe4fa, 0x4a8fd0, 0xffffff, 0xffffff, 0x2c3a70, 0xa9c0e8, {.88f, .90f, 1.04f, 1}},
    {0x5e58a0, 0x4b468a, 0x322c62, 0x9088cc, 0x7c74ba, 0x453c80, 0x7a6cf0, 0x2a2070, 0x8f84d8, 0xe0d4ff, 0x0c0820, 0x3a3270, {.60f, .57f, .84f, 1}},
};

inline float hash2(int x, int y) {
    uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u;
    h = (h ^ h >> 13) * 1274126177u;
    return ((h ^ h >> 16) & 0xffff) / 65535.f;
}
inline float noise(float x, float y) {
    int i = (int)std::floor(x), j = (int)std::floor(y);
    float u = x - i, v = y - j;
    u = u * u * (3 - 2 * u); v = v * v * (3 - 2 * v);
    return (hash2(i, j) * (1 - u) + hash2(i + 1, j) * u) * (1 - v) + (hash2(i, j + 1) * (1 - u) + hash2(i + 1, j + 1) * u) * v;
}
inline float smooth(float a, float b, float x) { x = std::clamp((x - a) / (b - a), 0.f, 1.f); return x * x * (3 - 2 * x); }

struct Backdrop {
    int w = 0, h = 0;
    std::vector<uint32_t> px;
    void stamp(const Spr& s, float X, float Y) {
        int x0 = (int)(X - s.ox), y0 = (int)(Y - s.oy);
        for (int y = std::max(0, -y0); y < s.h && y + y0 < h; y++)
            for (int x = std::max(0, -x0); x < s.w && x + x0 < w; x++) {
                uint32_t c = s.p[(size_t)y * s.w + x];
                if (c >> 24) { uint32_t& o = px[(size_t)(y + y0) * w + x + x0]; o = Screen::over(o, c); }
            }
    }
};

inline void paintGround(Backdrop& b, const std::vector<std::string>& g, int area) {
    const Theme& t = THEMES[area];
    int gw = (int)g[0].size(), gh = (int)g.size();
    b.w = gw * T; b.h = gh * T;
    b.px.assign((size_t)b.w * b.h, 0);
    // kinds: 0 scenery 1 path 2 ice 3 water 4 pit
    std::vector<float> f[5];
    bool any[5] = {};
    for (int k = 0; k < 5; k++) f[k].assign((size_t)gw * gh, 0);
    for (int y = 0; y < gh; y++) for (int x = 0; x < gw; x++) {
        char c = g[y][x];
        int k = c == '#' ? 0 : c == ',' || (c >= '1' && c <= '6') || c == 'G' || c == 'L' || c == 'Q' || c == 'D' ? 1 : c == 'i' ? 2 : c == '~' || c == '=' ? 3 : c == 'o' ? 4 : -1;
        if (c == 'P' && x && g[y][x - 1] == 'i') k = 2;
        if (c == 'S' && x && g[y][x - 1] == '~') k = 3;
        if (k >= 0) { f[k][(size_t)y * gw + x] = 1; any[k] = true; }
    }
    Col gA = hex(t.grassA), gB = hex(t.grassB), wl = hex(t.wall), pA = hex(t.pathA), pB = hex(t.pathB), pE = hex(t.pathEdge),
        wA = hex(t.waterA), wB = hex(t.waterB), rm = hex(t.rim), fo = hex(t.foam), pt = hex(t.pit), pr = hex(t.pitRim), ice1 = hex(0xe6f8ff), ice2 = hex(0xa4d8f4);
    auto weights = [](float u, float* w) {
        float v = 1 - u;
        w[0] = v * v * v / 6; w[1] = (3 * u * u * u - 6 * u * u + 4) / 6; w[2] = (3 * v * v * v - 6 * v * v + 4) / 6; w[3] = u * u * u / 6;
    };
    auto rows = [&](int y0, int y1) {
        std::vector<float> col[5];
        for (int y = y0; y < y1; y++) {
            float gy = (y + .5f) / T - .5f, wy[4], wx[4];
            int iy = (int)std::floor(gy);
            weights(gy - iy, wy);
            for (int k = 0; k < 5; k++) if (any[k]) {
                col[k].assign(gw + 4, 0);
                for (int x = 0; x < gw + 4; x++) for (int j = 0; j < 4; j++)
                    col[k][x] += wy[j] * f[k][(size_t)std::clamp(iy - 1 + j, 0, gh - 1) * gw + std::clamp(x - 2, 0, gw - 1)];
            }
            for (int x = 0; x < b.w; x++) {
                float gx = (x + .5f) / T - .5f;
                int ix = (int)std::floor(gx);
                weights(gx - ix, wx);
                float v[5] = {};
                float wob = (noise(x * .035f, y * .035f) - .5f) * .16f + (noise(x * .11f, y * .11f) - .5f) * .05f;
                for (int k = 0; k < 5; k++) if (any[k]) for (int j = 0; j < 4; j++) v[k] += wx[j] * col[k][ix + 1 + j];
                float n = noise(x * .008f, y * .011f), n2 = noise(x * .05f + 9, y * .07f);
                Col c = mix(gA, gB, smooth(.25f, .75f, n * .8f + n2 * .2f));
                // soft mowed patches
                c = mix(c, gA, .35f * smooth(.55f, .6f, noise(x * .02f + 40, y * .03f)));
                if (area == 5) {  // shrine floor tiles
                    int tx = x % T, ty = y % T;
                    bool e = tx < 2 || ty < 2;
                    c = mix(c, wl, e ? .55f : ((x / T + y / T) & 1) * .18f);
                    if (tx == 2 || ty == 2) c = mix(c, hex(0xffffff), .12f);
                }
                if (v[0] > .12f) c = mix(c, wl, .85f * smooth(.2f, .62f, v[0] + wob));
                float p = v[1] + wob * .8f;
                if (p > .25f) {
                    c = mix(c, pE, .75f * smooth(.36f, .40f, p));
                    Col s = mix(pA, pB, .7f * smooth(.1f, .9f, noise(x * .021f + 5, y * .03f)));
                    // cobbles: nearest jittered cell centre
                    float cx = x / 26.f, cy = y / 19.f, best = 9; int bi = 0;
                    for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) {
                        int qx = (int)cx + i, qy = (int)cy + j;
                        float dx = qx + .2f + .6f * hash2(qx, qy) - cx, dy = qy + .2f + .6f * hash2(qy + 77, qx) - cy, d = dx * dx + dy * dy;
                        if (d < best) { best = d; bi = qx * 31 + qy; }
                    }
                    float has = hash2(bi, 5);
                    if (has > (area == 3 || area == 5 ? .2f : .62f)) {
                        s = mix(s, pE, .5f * smooth(.13f, .10f, best) * smooth(.06f, .10f, best) + .0f);
                        s = mix(s, mix(pA, hex(0xffffff), .3f), .55f * smooth(.10f, .06f, best));
                    }
                    c = mix(c, s, smooth(.42f, .45f, p));
                    c = mix(c, pE, .35f * smooth(.52f, .44f, p) * smooth(.42f, .45f, p));
                }
                float q = v[2] + wob * .5f;
                if (q > .3f) {
                    c = mix(c, hex(0x7fb4e0), smooth(.38f, .41f, q));
                    float str = noise((x + y) * .03f, (x - y) * .004f);
                    Col s = mix(ice2, ice1, smooth(.3f, .8f, str));
                    if (std::fmod((x + y * .6f) + noise(x * .01f, y * .01f) * 90, 150.f) < 9) s = mix(s, hex(0xffffff), .7f);
                    c = mix(c, s, smooth(.43f, .46f, q));
                }
                float w = v[3] + wob;
                if (w > .15f) {
                    c = mix(c, rm, smooth(.24f, .28f, w));
                    c = mix(c, mix(rm, wB, .35f), smooth(.345f, .36f, w));
                    Col d = mix(wA, wB, smooth(.4f, 1.f, w));
                    if (area == 5) { float st = hash2(x / 3, y / 3); if (st > .994f) d = mix(d, hex(0xffffff), .8f); }
                    d = mix(d, wA, .35f * smooth(.6f, .7f, noise(x * .025f, y * .06f)));
                    d = mix(d, fo, .85f * smooth(.415f, .40f, w));
                    c = mix(c, d, smooth(.37f, .385f, w));
                }
                float o = v[4] + wob * .6f;
                if (o > .2f) {
                    c = mix(c, pr, smooth(.27f, .31f, o));
                    c = mix(c, mix(mix(pr, pt, .55f), pt, smooth(.38f, .62f, o)), smooth(.35f, .37f, o));
                }
                b.px[(size_t)y * b.w + x] = pack(alpha(c, 1));
            }
        }
    };
    std::vector<std::thread> th;
    int n = std::clamp((int)std::thread::hardware_concurrency() - 1, 1, 8);
    for (int i = 0; i < n; i++) th.emplace_back(rows, b.h * i / n, b.h * (i + 1) / n);
    for (auto& x : th) x.join();
}

// Small things growing on the floor of each area.
inline std::vector<Spr> floorBits(int area) {
    std::vector<Spr> r;
    auto add = [&](float w, float h, auto fn) { r.push_back(bake(w, h, w / 2, h - 4, 1, fn)); };
    auto tuft = [&](uint32_t col) { add(30, 20, [&](Canvas& c) { for (int k = -1; k <= 1; k++) c.stroke(Path{{{k * 3.f, 0}, {k * 7.f, -11.f + std::abs(k) * 2}}}, hex(col, .85f), 3.2f, 2); }); };
    auto pebble = [&](uint32_t a, uint32_t b) { add(30, 20, [&](Canvas& c) { c.fill(ell(0, -2, 9, 5), hex(b)); c.fill(ell(-1, -4, 8, 4.4f), hex(a)); }); };
    if (area < 2) {
        tuft(0x3f9660); tuft(0x4aa468); tuft(0x3f9660);
        for (uint32_t k : {0xffffffu, 0xff9dbdu, 0xffd76au, 0xc3a4ffu}) add(20, 22, [&](Canvas& c) { flower(c, 0, 0, k); });
    } else if (area == 2) {
        pebble(0xffffff, 0xcfae8c); tuft(0x9fae68); pebble(0xe8c8b0, 0xb89478);
        add(30, 26, [](Canvas& c) { Path s = svg("M 0 0 C -14 -4 -14 -16 0 -18 C 14 -16 14 -4 0 0 Z"); c.shape(s, 0xffb9c4, 0xc9788c, 2.5f); for (int i = -1; i <= 1; i++) c.stroke(Path{{{0, -1}, {i * 6.f, -14}}}, 0xc9788c, 1.8f); });
        add(34, 34, [](Canvas& c) { c.move(0, -13); Path p(1); for (int i = 0; i < 10; i++) { float q = i & 1 ? 5.5f : 13, a = i * .628f; p[0].push_back({q * std::sin(a), -q * std::cos(a)}); } c.outline(p, 0xc9603c, 5); c.fill(p, 0xffa668); });
    } else if (area == 3) {
        pebble(0x9a90c8, 0x4c447c); pebble(0x8078b0, 0x453d6e);
        add(30, 40, [](Canvas& c) { crystal(c, 0, 0, .4f, .15f, 0xc8fbff, 0x6fdcf5, 0x3a97d0); });
        add(34, 30, [](Canvas& c) { for (int i = -1; i <= 1; i += 2) { c.stroke(Path{{{i * 5.f, 0}, {i * 6.f, -8.f - i * 3}}}, 0xe0f4ff, 3); c.fill(ell(i * 6.f, -9.f - i * 3, 7, 4.5f), 0x66f0d0); c.fill(ell(i * 6.f, -10.f - i * 3, 4, 2), 0xd8fff4); } });
    } else if (area == 4) {
        pebble(0xffffff, 0xb0c4e8); pebble(0xc8d6f0, 0x8fa4cc); tuft(0x8fb4c8);
        add(40, 20, [](Canvas& c) { c.fill(ell(0, -4, 15, 5), hex(0xffffff)); c.fill(ell(3, -7, 9, 4), hex(0xffffff)); c.stroke(svg("M -14 -1 Q 0 3 14 -1"), hex(0xa9c0e8), 2.5f, 1); });
    } else {
        add(20, 20, [](Canvas& c) { star(c, 0, -8, 7, hex(0xd8c8ff, .8f)); });
        add(30, 24, [](Canvas& c) { for (int k = -1; k <= 1; k++) c.stroke(Path{{{k * 3.f, 0}, {k * 6.f, -13.f + std::abs(k) * 3}}}, 0x8f7cf0, 2.8f, 2); c.fill(ell(0, -14, 3, 3), 0xffe9a0); });
    }
    return r;
}
