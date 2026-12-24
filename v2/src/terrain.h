// Turns a tile map into one big painted background. Each terrain kind is a
// smooth field over the tile grid; thresholds of that field give rounded
// shorelines, paths and pits instead of square tiles.
#pragma once
#include "props.h"
#include "screen.h"
#include <thread>

const int T = 64;

struct Theme {
    uint32_t g0, g1, g2, p0, p1, p2, edge, w0, w1, w2, bank, pit, pit2, i1, i2;
    Col light;
};
const Theme THEMES[6] = {
    {0x2f6e4c, 0x4c9150, 0x7fb552, 0xb88462, 0xdcb285, 0xf4d9b0, 0x8a5a4a, 0x1d4f73, 0x277a96, 0x44aeb0, 0x613a3f, 0x120c1f, 0x3f2434, 0x8fb4e3, 0xc3dcf5, {.76f, .72f, 1.0f, 1}},
    {0x1f4d47, 0x2f6e4c, 0x4c9150, 0x8a5a4a, 0xb88462, 0xdcb285, 0x613a3f, 0x1d4f73, 0x277a96, 0x44aeb0, 0x3f2434, 0x120c1f, 0x3f2434, 0x8fb4e3, 0xc3dcf5, {.95f, .90f, .98f, 1}},
    {0xb88462, 0xf4d9b0, 0xfff0dc, 0xb88462, 0xdcb285, 0xf4d9b0, 0xb88462, 0x1d4f73, 0x277a96, 0x44aeb0, 0x8a5a4a, 0x3f2434, 0x8a5a4a, 0x8fb4e3, 0xc3dcf5, {.98f, .95f, .98f, 1}},
    {0x33234d, 0x4d3566, 0x6e4f85, 0x4d3566, 0x62657d, 0x8f90a3, 0x33234d, 0x1b2347, 0x1d4f73, 0x277a96, 0x1f1633, 0x120c1f, 0x1f1633, 0x3e5a99, 0x5f85c4, {.62f, .60f, .86f, 1}},
    {0x8fb4e3, 0xc3dcf5, 0xf2f8ff, 0x62657d, 0x8f90a3, 0xbdbcc6, 0x5f85c4, 0x2a3a6e, 0x3e5a99, 0x5f85c4, 0x5f85c4, 0x1b2347, 0x3e5a99, 0x5f85c4, 0x8fb4e3, {.90f, .92f, 1.04f, 1}},
    {0x1b2347, 0x2a3a6e, 0x3e5a99, 0x3a2474, 0x5d3ca3, 0x8a62cf, 0x1f1633, 0x3a2474, 0x5d3ca3, 0x8a62cf, 0x1f1633, 0x120c1f, 0x1b2347, 0x3e5a99, 0x5f85c4, {.80f, .76f, 1.0f, 1}},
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
inline uint32_t mixTo(uint32_t a, uint32_t b) { return pal(pack(mix(hex(a), hex(b), .5f)) & 0xffffff); }
inline float smooth(float a, float b, float x) { x = std::clamp((x - a) / (b - a), 0.f, 1.f); return x * x * (3 - 2 * x); }

// Patchy noise without the square look of a plain grid.
inline float cloudy(float x, float y) {
    float u = x + 1.1f * noise(y * 1.7f, x * 1.3f + 40), v = y + 1.1f * noise(x * 1.7f + 80, y * 1.3f);
    return .68f * noise(u * .8f + v * .6f, v * .8f - u * .6f + 200) + .32f * noise(u * 2.1f - v * .9f + 90, v * 2.1f + u * .9f);
}
enum { TK_GRASS, TK_PATH, TK_ICE, TK_WATER, TK_PIT, TK_WALL };
struct Backdrop {
    int w = 0, h = 0;  // pixels
    std::vector<uint32_t> px;
    std::vector<uint8_t> kind;
    int at(int x, int y) const { return kind[(size_t)std::clamp(y, 0, h - 1) * w + std::clamp(x, 0, w - 1)]; }
    void stamp(const Spr& s, float X, float Y) {
        int x0 = (int)(X / 2 - s.ox), y0 = (int)(Y / 2 - s.oy);
        for (int y = std::max(0, -y0); y < s.h && y + y0 < h; y++)
            for (int x = std::max(0, -x0); x < s.w && x + x0 < w; x++) {
                uint32_t c = s.p[(size_t)y * s.w + x];
                if (c >> 24) { uint32_t& o = px[(size_t)(y + y0) * w + x + x0]; o = Screen::over(o, c); }
            }
    }
};

inline void paintGround(Backdrop& b, const std::vector<std::string>& g, int area) {
    const Theme& t = THEMES[area];
    const int TP = T / 2;
    int gw = (int)g[0].size(), gh = (int)g.size();
    b.w = gw * TP; b.h = gh * TP;
    b.px.assign((size_t)b.w * b.h, 0); b.kind.assign((size_t)b.w * b.h, 0);
    std::vector<float> f[5];  // 0 scenery 1 path 2 ice 3 water 4 pit
    bool any[5] = {};
    for (int k = 0; k < 5; k++) f[k].assign((size_t)gw * gh, 0);
    for (int y = 0; y < gh; y++) for (int x = 0; x < gw; x++) {
        char c = g[y][x];
        int k = c == '#' ? 0 : c == ',' || (c >= '1' && c <= '6') || c == 'G' || c == 'L' || c == 'Q' || c == 'D' ? 1 : c == 'i' ? 2 : c == '~' || c == '=' ? 3 : c == 'o' ? 4 : -1;
        if (c == 'P' && x && g[y][x - 1] == 'i') k = 2;
        if (c == 'S' && x && g[y][x - 1] == '~') k = 3;
        if (k >= 0) { f[k][(size_t)y * gw + x] = 1; any[k] = true; }
    }
    auto weights = [](float u, float* w) {
        float v = 1 - u;
        w[0] = v * v * v / 6; w[1] = (3 * u * u * u - 6 * u * u + 4) / 6; w[2] = (3 * v * v * v - 6 * v * v + 4) / 6; w[3] = u * u * u / 6;
    };
    auto split = [&](auto fn) {
        std::vector<std::thread> th;
        int n = std::clamp((int)std::thread::hardware_concurrency() - 1, 1, 6);
        for (int i = 0; i < n; i++) th.emplace_back(fn, b.h * i / n, b.h * (i + 1) / n);
        for (auto& x : th) x.join();
    };
    // Which material each pixel is made of. Soft fields over the tiles give rounded shapes.
    split([&](int y0, int y1) {
        for (int y = y0; y < y1; y++) for (int x = 0; x < b.w; x++) {
            float gx = (x + .5f) / TP - .5f, gy = (y + .5f) / TP - .5f, wx[4], wy[4], v[5] = {};
            int ix = (int)std::floor(gx), iy = (int)std::floor(gy);
            weights(gx - ix, wx); weights(gy - iy, wy);
            for (int k = 0; k < 5; k++) if (any[k]) for (int j = 0; j < 4; j++) for (int i = 0; i < 4; i++)
                v[k] += wx[i] * wy[j] * f[k][(size_t)std::clamp(iy - 1 + j, 0, gh - 1) * gw + std::clamp(ix - 1 + i, 0, gw - 1)];
            float wob = (noise(x * .07f, y * .07f) - .5f) * .16f + (noise(x * .22f, y * .22f) - .5f) * .06f;
            float blade = (hash2(x / 2, 3) - .5f) * .07f;  // ragged grass fringe
            uint8_t k = TK_GRASS;
            if (v[0] + wob > .5f) k = TK_WALL;
            if (v[1] + wob * .8f + blade > .44f) k = TK_PATH;
            if (v[2] + wob * .5f > .44f) k = TK_ICE;
            if (v[3] + wob > .39f) k = TK_WATER;
            if (v[4] + wob * .6f > .37f) k = TK_PIT;
            b.kind[(size_t)y * b.w + x] = k;
        }
    });
    split([&](int y0, int y1) {
        for (int y = y0; y < y1; y++) for (int x = 0; x < b.w; x++) {
            int k = b.at(x, y);
            uint32_t c = t.g1;
            float dz = (BAYER[y & 3][x & 3] - 7.5f) / 16;
            // how many rows above until the material changes (up to 12)
            auto above = [&](int kind) { int n = 0; while (n < 12 && b.at(x, y - 1 - n) == kind) n++; return n; };
            if (k == TK_GRASS || k == TK_WALL) {
                float n = cloudy(x * .016f, y * .024f);
                if (n > .60f) c = t.g2; else if (n > .565f && dz > 0) c = t.g2;
                if (n < .36f) c = area == 2 || area == 4 ? mixTo(t.g0, t.g1) : t.g0; else if (n < .395f && dz > 0) c = area == 2 || area == 4 ? mixTo(t.g0, t.g1) : t.g0;
                if (k == TK_WALL && area != 2 && area != 4) c = t.g0;
                // short blades, three pixels each, in staggered cells
                if (area < 2) {
                    int cy = y / 5, cx = (x + cy * 5) / 9, u = (x + cy * 5) % 9, w = y % 5;
                    float h = hash2(cx * 3 + 1, cy * 7 + 2);
                    int ou = 1 + (int)(h * 60) % 5;
                    if (h < .42f) { bool on = (u == ou && w > 0 && w < 4) || (u == ou + 2 && w > 1 && w < 4) || (u == ou + 1 && w == 3); if (on) c = c == t.g2 ? t.g1 : h < .2f ? t.g0 : c == t.g0 ? t.g1 : t.g2; }
                } else if (area == 2 || area == 4) {  // wind ripples
                    float q = std::sin(y * .55f + std::sin(x * .06f) * 2.2f + noise(x * .03f, y * .05f) * 9);
                    if (q > .93f && noise(x * .05f + 3, y * .09f) > .52f) c = area == 2 ? 0xdcb285 : t.g0;
                } else {
                    float h = hash2(x / 3 + y / 2 * 71, y / 2);
                    if (h > .985f) c = t.g2; else if (h < .02f) c = t.g0;
                }
                if (area == 5 && k == TK_GRASS) {  // flagstones
                    int row = y / 16, sx = x + (row & 1) * 16, tx = sx % 32, ty = y % 16;
                    float h = hash2(sx / 32, row);
                    c = h > .7f ? mixTo(t.g1, t.g2) : h < .2f ? t.g0 : t.g1;
                    if (tx == 0 || ty == 0) c = 0x120c1f; else if (ty == 1 || tx == 1) c = t.g2;
                    if (h > .5f && noise(x * .3f, y * .3f) > .74f) c = t.g0;
                }
                int down = b.at(x, y + 1);
                if (down == TK_PATH || down == TK_ICE) c = area == 2 || area == 4 ? t.g0 : t.g0;
                if (down == TK_WATER || down == TK_PIT) c = t.g2;
            } else if (k == TK_PATH) {
                c = t.p1;
                float n = cloudy(x * .028f + 5, y * .044f);
                if (n > .62f + dz * .08f) c = t.p2; else if (n < .34f + dz * .08f) c = t.p0;
                float cx = x / 11.f, cy = y / 8.f, best = 9; int bi = 0;
                for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) {
                    int qx = (int)cx + i, qy = (int)cy + j;
                    float dx = qx + .25f + .5f * hash2(qx, qy) - cx, dy = qy + .25f + .5f * hash2(qy + 77, qx) - cy, d = dx * dx + dy * dy;
                    if (d < best) { best = d; bi = qx * 31 + qy; }
                }
                float has = hash2(bi, 5), r = .06f + .09f * hash2(bi, 9);
                if (has > (area == 3 || area == 5 ? .25f : .66f)) { if (best < r) c = has > .8f ? t.p2 : t.p1; else if (best < r + .06f) c = t.p0; }
                int a = above(TK_PATH);
                if (a < 2) c = t.edge; else if (a == 2 && ((x + y) & 1)) c = t.p0;
                if (b.at(x - 1, y) != TK_PATH || b.at(x + 1, y) != TK_PATH) c = t.p0;
            } else if (k == TK_ICE) {
                c = t.i2;
                int q = (x + y + (int)(noise(x * .02f, y * .02f) * 50)) % 74;
                if (q < 7 || q == 10) c = 0xf2f8ff; else if (q > 48 && q < 53) c = t.i1;
                if (noise(x * .04f + 20, y * .05f) < .34f) c = c == t.i2 ? t.i1 : c;
                int a = above(TK_ICE);
                if (a < 2) c = t.g0; else if (a == 2) c = 0xf2f8ff;
                if (b.at(x, y + 1) != TK_ICE || b.at(x - 1, y) != TK_ICE || b.at(x + 1, y) != TK_ICE) c = 0xf2f8ff;
            } else if (k == TK_WATER) {
                int a = above(TK_WATER);
                float n = cloudy(x * .02f, y * .04f);
                c = n > .54f + dz * .1f ? t.w1 : t.w0;
                if (a < 6) c = a == 0 ? t.edge : ((x * 7 + y * 3) % 11 < 2 && a < 5) ? t.edge : t.bank;
                else if (a < 8) c = area == 5 ? 0xb994ec : 0xc3dcf5;
                else if (a < 11 && dz > -.1f) c = t.w2;
                if (a >= 6 && (b.at(x - 1, y) != TK_WATER || b.at(x + 1, y) != TK_WATER || b.at(x, y + 1) != TK_WATER)) c = area == 5 ? 0xb994ec : 0xc3dcf5;
                else if (a >= 6 && (b.at(x - 3, y) != TK_WATER || b.at(x + 3, y) != TK_WATER || b.at(x, y + 3) != TK_WATER)) c = t.w2;
            } else {
                int a = above(TK_PIT);
                c = a == 0 ? t.edge : a < 7 ? ((x / 5 + (a > 3) * 3) % 4 == 0 || a == 4 ? t.pit : t.pit2) : a < 10 && dz > 0 ? t.pit2 : t.pit;
            }
            b.px[(size_t)y * b.w + x] = c;
        }
    });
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
