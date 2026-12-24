// The pixel screen. The game thinks in 1280x720 units; one real pixel is two
// units wide. Vector shapes are baked into small sprites that only use the
// colours of one master palette, so everything on screen belongs together.
#pragma once
#include "font.h"
#include "gfx.h"
#include <map>

const int SW = 1280, SH = 720;     // units used by the game
const int PW = SW / 2, PH = SH / 2;  // real pixels

// Every ramp shifts hue on the way: shadows lean to blue and violet, lights to yellow.
const uint32_t PALETTE[] = {
    0x120c1f, 0x1f1633, 0x33234d, 0x4d3566, 0x6e4f85,                      // ink and plum
    0x1b2347, 0x2a3a6e, 0x3e5a99, 0x5f85c4, 0x8fb4e3, 0xc3dcf5, 0xf2f8ff,  // night to snow
    0x5c1f4a, 0x962f5e, 0xcf4b72, 0xef7a92, 0xffaeb5, 0xffdcd6,            // pink
    0x7a1f35, 0xb8323f, 0xe5574a, 0xf98a5e,                                // red
    0x8f4a2b, 0xc9772f, 0xeda83f, 0xffd766, 0xfff3b0,                      // gold
    0x3f2434, 0x613a3f, 0x8a5a4a, 0xb88462, 0xdcb285, 0xf4d9b0, 0xfff0dc,  // earth and skin
    0x17323f, 0x1f4d47, 0x2f6e4c, 0x4c9150, 0x7fb552, 0xb9d567,            // leaf
    0x1d4f73, 0x277a96, 0x44aeb0, 0x86dcc0,                                // sea
    0x3a2474, 0x5d3ca3, 0x8a62cf, 0xb994ec, 0xe2c8fb,                      // violet
    0x3d3f57, 0x62657d, 0x8f90a3, 0xbdbcc6,                                // stone
};
const int PAL_N = sizeof PALETTE / sizeof *PALETTE;

struct Lab { float l, a, b; };
inline Lab lab(uint32_t c) {
    auto f = [](uint32_t v) { float x = (v & 255) / 255.f; return x < .04045f ? x / 12.92f : std::pow((x + .055f) / 1.055f, 2.4f); };
    float r = f(c >> 16), g = f(c >> 8), b = f(c);
    float l = std::cbrt(.4122f * r + .5363f * g + .0515f * b), m = std::cbrt(.2119f * r + .6807f * g + .1074f * b), s = std::cbrt(.0883f * r + .2817f * g + .63f * b);
    return {.2105f * l + .7936f * m - .0041f * s, 1.978f * l - 2.4286f * m + .4506f * s, .0259f * l + .7828f * m - .8087f * s};
}
// Nearest palette entry for every 15-bit colour.
inline const std::vector<uint8_t>& palIndex() {
    static const std::vector<uint8_t> t = [] {
        std::vector<Lab> p;
        for (uint32_t c : PALETTE) p.push_back(lab(c));
        std::vector<uint8_t> o(32768);
        for (int i = 0; i < 32768; i++) {
            auto up = [](int v) { return (uint32_t)(v << 3 | v >> 2); };
            Lab q = lab(up(i >> 10) << 16 | up(i >> 5 & 31) << 8 | up(i & 31));
            float best = 9;
            for (int k = 0; k < PAL_N; k++) {
                float a = (q.l - p[k].l) * 1.15f, b = q.a - p[k].a, c = q.b - p[k].b, d = a * a + (b * b + c * c) * 1.6f;
                if (d < best) { best = d; o[i] = (uint8_t)k; }
            }
        }
        return o;
    }();
    return t;
}
inline int palOf(uint32_t c) { return palIndex()[(c >> 19 & 31) << 10 | (c >> 11 & 31) << 5 | (c >> 3 & 31)]; }
inline uint32_t pal(uint32_t c) { return PALETTE[palOf(c)]; }
const int BAYER[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};

struct Spr {
    int w = 0, h = 0;      // in pixels
    float ox = 0, oy = 0;  // origin, in pixels
    std::vector<uint32_t> p;
};
inline uint32_t pack(const Col& c) {
    auto q = [](float f) { return (uint32_t)(std::clamp(f, 0.f, 1.f) * 255 + .5f); };
    return q(c.a) << 24 | q(c.r) << 16 | q(c.g) << 8 | q(c.b);
}
const int SUB = 4;  // samples per pixel side while baking
// Bakes a sprite of w*h units whose origin sits at ox,oy. s scales the drawing.
// Each pixel takes the palette colour that covers most of it, which keeps
// edges and thin lines crisp instead of blending them to mud.
template <class F> Spr bake(float w, float h, float ox, float oy, float s, F draw) {
    Spr r;
    r.w = (int)std::ceil(w * s / 2); r.h = (int)std::ceil(h * s / 2);
    r.ox = std::floor(ox * s / 2); r.oy = std::floor(oy * s / 2);
    Canvas c(r.w * SUB, r.h * SUB);
    c.move(r.ox * SUB, r.oy * SUB); c.scale(s * SUB / 2, s * SUB / 2);
    draw(c);
    r.p.assign((size_t)r.w * r.h, 0);
    for (int y = 0; y < r.h; y++) for (int x = 0; x < r.w; x++) {
        float vote[PAL_N] = {}, a = 0, dark = 0;
        for (int j = 0; j < SUB; j++) for (int i = 0; i < SUB; i++) {
            const Col& q = c.px[(size_t)(y * SUB + j) * c.w + x * SUB + i];
            if (q.a < .02f) continue;
            a += q.a;
            uint32_t rgb = pack({q.r / q.a, q.g / q.a, q.b / q.a, 1});
            vote[palOf(rgb)] += q.a;
            if (q.a < .6f && q.r + q.g + q.b < q.a) dark += q.a;
        }
        a /= SUB * SUB;
        if (a < .16f) continue;
        if (a < .5f) { if (dark > a * SUB * SUB * .5f) r.p[(size_t)y * r.w + x] = 0x5a000000u | 0x060410; continue; }  // drop shadow
        int b = 0;
        for (int k = 1; k < PAL_N; k++) if (vote[k] > vote[b]) b = k;
        r.p[(size_t)y * r.w + x] = 0xff000000 | PALETTE[b];
    }
    return r;
}

struct Screen {
    std::vector<uint32_t> px;
    static const int LW = PW / 8 + 1, LH = PH / 8 + 1;
    std::vector<float> lr, lg, lb;
    Screen() : px(PW * PH), lr(LW * LH), lg(LW * LH), lb(LW * LH) {}

    static uint32_t mul(uint32_t c, uint32_t a) {  // a 0..256
        return ((c & 0xff00ff) * a >> 8 & 0xff00ff) | ((c >> 8 & 0xff00ff) * a & 0xff00ff00);
    }
    static uint32_t over(uint32_t d, uint32_t s) { return s + mul(d, 256 - (s >> 24) - (s >> 31)); }
    static int snap(float v) { return (int)std::floor(v / 2); }

    void clear(uint32_t c) { std::fill(px.begin(), px.end(), c); }
    // See-through things are drawn as a dither pattern, never as a blend.
    static bool keep(int x, int y, float alpha) { return alpha >= .97f || BAYER[y & 3][x & 3] < alpha * 16; }
    void put(int x, int y, uint32_t c) { if (x >= 0 && y >= 0 && x < PW && y < PH) px[(size_t)y * PW + x] = c; }
    static uint32_t tinted(uint32_t c, uint32_t tint) {
        uint32_t t = tint >> 24;
        return t ? (c & 0xff000000) | ((mul(c, 256 - t) + mul(tint, t)) & 0xffffff) : c;
    }
    void sprPx(int x, int y, uint32_t c, uint32_t tint) {
        uint32_t& o = px[(size_t)y * PW + x];
        o = c >> 24 == 255 ? tinted(c, tint) : over(o, c);
    }
    // tint: colour mixed in by its alpha, used for hit flashes.
    void blit(const Spr& s, float X, float Y, float alpha = 1, bool flip = false, uint32_t tint = 0) {
        int x0 = snap(X) - (int)(flip ? s.w - 1 - s.ox : s.ox), y0 = snap(Y) - (int)s.oy;
        for (int y = std::max(0, y0); y < std::min(PH, y0 + s.h); y++) for (int x = std::max(0, x0); x < std::min(PW, x0 + s.w); x++) {
            uint32_t c = s.p[(size_t)(y - y0) * s.w + (flip ? s.w - 1 - (x - x0) : x - x0)];
            if (c >> 24 && keep(x, y, alpha)) sprPx(x, y, c, tint);
        }
    }
    // Leans in the wind: the higher a row, the further it shifts.
    void sway(const Spr& s, float X, float Y, float lean, float alpha = 1, bool flip = false) {
        int x0 = snap(X) - (int)(flip ? s.w - 1 - s.ox : s.ox), y0 = snap(Y) - (int)s.oy;
        for (int y = std::max(0, y0); y < std::min(PH, y0 + s.h); y++) {
            float up = std::max(0.f, (s.oy - (y - y0)) / std::max(1.f, s.oy));
            int d = (int)std::lround(lean * up * up);
            for (int x = std::max(0, x0 + d); x < std::min(PW, x0 + s.w + d); x++) {
                int u = x - d - x0;
                uint32_t c = s.p[(size_t)(y - y0) * s.w + (flip ? s.w - 1 - u : u)];
                if (c >> 24 && keep(x, y, alpha)) sprPx(x, y, c, 0);
            }
        }
    }
    void line(float X0, float Y0, float X1, float Y1, uint32_t rgb, float alpha = 1) {
        int a = snap(X0), b = snap(Y0), c = snap(X1), d = snap(Y1), n = std::max({1, std::abs(c - a), std::abs(d - b)});
        rgb = pal(rgb);
        for (int i = 0; i <= n; i++) { int x = a + (c - a) * i / n, y = b + (d - b) * i / n; if (keep(x, y, alpha)) put(x, y, rgb); }
    }
    // Rotated and scaled, still one colour per pixel.
    void spin(const Spr& s, float X, float Y, float ang, float sx, float sy, float alpha = 1, uint32_t tint = 0) {
        if (std::fabs(sx) < .01f || std::fabs(sy) < .01f || alpha <= 0) return;
        if (ang == 0 && sx == 1 && sy == 1) { blit(s, X, Y, alpha, false, tint); return; }
        int cx = snap(X), cy = snap(Y);
        float c = std::cos(ang), n = std::sin(ang), lx = 1e9, ly = 1e9, hx = -1e9, hy = -1e9;
        for (int i = 0; i < 4; i++) {
            float u = ((i & 1 ? s.w : 0) - s.ox) * sx, v = ((i & 2 ? s.h : 0) - s.oy) * sy, x = cx + u * c - v * n, y = cy + u * n + v * c;
            lx = std::min(lx, x); hx = std::max(hx, x); ly = std::min(ly, y); hy = std::max(hy, y);
        }
        for (int y = std::max(0, (int)ly - 1); y < std::min(PH, (int)hy + 2); y++) for (int x = std::max(0, (int)lx - 1); x < std::min(PW, (int)hx + 2); x++) {
            float dx = x + .5f - cx, dy = y + .5f - cy;
            int u = (int)std::floor((dx * c + dy * n) / sx + s.ox), v = (int)std::floor((-dx * n + dy * c) / sy + s.oy);
            if (u < 0 || v < 0 || u >= s.w || v >= s.h) continue;
            uint32_t q = s.p[(size_t)v * s.w + u];
            if (q >> 24 && keep(x, y, alpha)) sprPx(x, y, q, tint);
        }
    }
    static void mixPx(uint32_t& o, uint32_t rgb, float a, bool add = false) {
        uint32_t A = (uint32_t)(std::clamp(a, 0.f, 1.f) * 256);
        if (!A) return;
        if (!add) { o = mul(o, 256 - A) + mul(rgb, A); return; }
        uint32_t s = mul(rgb, A), r = 0;
        for (int i = 0; i < 24; i += 8) r |= std::min(255u, (o >> i & 255) + (s >> i & 255)) << i;
        o = r;
    }
    void dot(float X, float Y, float r, uint32_t rgb, float alpha) {
        int cx = snap(X), cy = snap(Y);
        rgb = pal(rgb); r /= 2;
        if (r < 1) { if (cx >= 0 && cy >= 0 && cx < PW && cy < PH && keep(cx, cy, alpha)) px[(size_t)cy * PW + cx] = rgb; return; }
        int k = (int)r + 1;
        for (int y = -k; y <= k; y++) for (int x = -k; x <= k; x++) if (x * x + y * y <= r * r + .3f && keep(cx + x, cy + y, alpha)) put(cx + x, cy + y, rgb);
    }
    void ring(float X, float Y, float r, float wid, uint32_t rgb, float alpha, float squash = 1) {
        X /= 2; Y /= 2; r /= 2; wid = std::max(.5f, wid / 2); rgb = pal(rgb);
        int a = std::max(0, (int)(X - r - wid)), b = std::min(PW - 1, (int)(X + r + wid));
        int t = std::max(0, (int)(Y - (r + wid) * squash)), u = std::min(PH - 1, (int)(Y + (r + wid) * squash));
        for (int y = t; y <= u; y++) for (int x = a; x <= b; x++) {
            float dy = (y - Y) / squash;
            if (std::fabs(std::sqrt((x - X) * (x - X) + dy * dy) - r) < wid && keep(x, y, alpha)) px[(size_t)y * PW + x] = rgb;
        }
    }
    void disc(float X, float Y, float r, uint32_t rgb, float alpha, float squash = 1, bool blend = false) {
        X /= 2; Y /= 2; r /= 2;
        for (int y = std::max(0, (int)(Y - r * squash)); y <= std::min(PH - 1, (int)(Y + r * squash)); y++) {
            float dy = (y - Y) / squash, k = r * r - dy * dy;
            if (k <= 0) continue;
            k = std::sqrt(k);
            for (int x = std::max(0, (int)(X - k)); x <= std::min(PW - 1, (int)(X + k)); x++) {
                if (blend) mixPx(px[(size_t)y * PW + x], rgb, alpha); else if (keep(x, y, alpha)) px[(size_t)y * PW + x] = rgb;
            }
        }
    }
    void rect(int x, int y, int w, int h, uint32_t rgb, float alpha) {
        x >>= 1; y >>= 1; w >>= 1; h >>= 1;
        for (int j = std::max(0, y); j < std::min(PH, y + h); j++) for (int i = std::max(0, x); i < std::min(PW, x + w); i++) mixPx(px[(size_t)j * PW + i], rgb, alpha);
    }

    // ---- lighting: a coarse grid of light, applied in steps
    void ambient(Col c) { std::fill(lr.begin(), lr.end(), c.r); std::fill(lg.begin(), lg.end(), c.g); std::fill(lb.begin(), lb.end(), c.b); }
    void lamp(float X, float Y, float r, Col c) {
        X /= 16; Y /= 16; r /= 16;
        int a = std::max(0, (int)(X - r)), b = std::min(LW - 1, (int)(X + r) + 1), t = std::max(0, (int)(Y - r)), u = std::min(LH - 1, (int)(Y + r) + 1);
        for (int y = t; y <= u; y++) for (int x = a; x <= b; x++) {
            float d = ((x - X) * (x - X) + (y - Y) * (y - Y)) / (r * r);
            if (d >= 1) continue;
            float k = (1 - d) * (1 - d) * c.a;
            int i = y * LW + x;
            lr[i] += c.r * k; lg[i] += c.g * k; lb[i] += c.b * k;
        }
    }
    void applyLight(float cap) {
        const float N = 9;  // brightness steps
        for (int y = 0; y < PH; y++) {
            int j = y >> 3;
            float v = (y & 7) / 8.f;
            uint32_t* o = &px[(size_t)y * PW];
            for (int x = 0; x < PW; x++) {
                int k = j * LW + (x >> 3);
                float u = (x & 7) / 8.f, dz = (BAYER[y & 3][x & 3] + .5f) / 16 * .3f + .35f;
                auto g = [&](const std::vector<float>& f) {
                    float q = std::min(cap, (f[k] * (1 - u) + f[k + 1] * u) * (1 - v) + (f[k + LW] * (1 - u) + f[k + LW + 1] * u) * v);
                    return (int)(std::floor(q * N + dz) / N * 256);
                };
                uint32_t c = o[x];
                int R = std::min(255, (int)(c >> 16 & 255) * g(lr) >> 8), G = std::min(255, (int)(c >> 8 & 255) * g(lg) >> 8), B = std::min(255, (int)(c & 255) * g(lb) >> 8);
                o[x] = (uint32_t)(R << 16 | G << 8 | B);
            }
        }
    }

    // A crescent that trails behind a swinging edge. head: angle now, len: how far the trail reaches back.
    void smear(float X, float Y, float r, float head, float len, float way, const uint32_t (&c)[3]) {
        float cx = X / 2, cy = Y / 2; r /= 2;
        for (int y = std::max(0, (int)(cy - r)); y <= std::min(PH - 1, (int)(cy + r)); y++) for (int x = std::max(0, (int)(cx - r)); x <= std::min(PW - 1, (int)(cx + r)); x++) {
            float dx = x + .5f - cx, dy = (y + .5f - cy) / .84f, d = std::sqrt(dx * dx + dy * dy);
            if (d > r || d < r * .4f) continue;
            float a = std::fmod((head - std::atan2(dy, dx)) * way + 25.13274f, 6.2831853f);
            if (a > len) continue;
            float u = 1 - a / len, in = r * (1 - .52f * std::pow(u, .8f));
            if (d < in || !keep(x, y, u * 3.2f)) continue;
            float k = (d - in) / (r - in + .01f);
            px[(size_t)y * PW + x] = k > .66f ? c[0] : k > .33f ? c[1] : c[2];
        }
    }
    void spikes(float X, float Y, float r, float ang, uint32_t rgb, float k) {
        float cx = X / 2, cy = Y / 2; r /= 2;
        for (int y = std::max(0, (int)(cy - r)); y <= std::min(PH - 1, (int)(cy + r)); y++) for (int x = std::max(0, (int)(cx - r)); x <= std::min(PW - 1, (int)(cx + r)); x++) {
            float dx = x + .5f - cx, dy = y + .5f - cy, d = std::sqrt(dx * dx + dy * dy) / r, a = std::atan2(dy, dx) + ang;
            float e = .22f + .78f * std::pow(std::fabs(std::cos(a * 2)), 5.f) * (.75f + .25f * std::cos(a * 4 + ang));
            if (d < e && d > (k - .45f) * 1.3f * e) px[(size_t)y * PW + x] = d < e * .62f ? 0xffffff : rgb;
        }
    }
    void twinkle(float X, float Y, int n, uint32_t rgb) {  // a plus-shaped spark
        int x = snap(X), y = snap(Y);
        rgb = pal(rgb);
        for (int i = 1; i <= n; i++) { put(x + i, y, rgb); put(x - i, y, rgb); put(x, y + i, rgb); put(x, y - i, rgb); }
        put(x, y, n > 0 ? 0xffffff : rgb);
    }

    // ---- lettering
    static const char* rows(char ch) {
        static const std::vector<const char*> t = [] { std::vector<const char*> v(128, nullptr); for (auto& g : FONT) v[(size_t)g.c] = g.rows; return v; }();
        return ch > 0 ? t[(size_t)ch] : nullptr;
    }
    static int glyphW(char ch) { const char* r = rows(ch); if (!r) return 3; int w = 0, n = 0; for (; ; r++) { if (*r == '/' || !*r) { w = std::max(w, n); n = 0; if (!*r) break; } else n++; } return w; }
    static int big(int size) { return size < 30 ? 1 : size < 60 ? 2 : size < 85 ? 3 : 4; }
    float width(const std::string& s, int size, bool = false) { int w = 0; for (char c : s) w += glyphW(c) + 1; return (float)(w - 1) * big(size) * 2; }
    float text(const std::string& s, float X, float Y, int size, uint32_t rgb, float alpha = 1, bool = false) {
        int k = big(size), x = snap(X), y0 = snap(Y);
        for (char ch : s) {
            const char* r = rows(ch);
            int i = 0, j = 0;
            if (r) for (; *r; r++) {
                if (*r == '/') { i = 0; j++; continue; }
                if (*r == '#') for (int b = 0; b < k; b++) for (int a = 0; a < k; a++) { int u = x + i * k + a, v = y0 + j * k + b; if (keep(u, v, alpha)) put(u, v, rgb); }
                i++;
            }
            x += (glyphW(ch) + 1) * k;
        }
        return x * 2.f;
    }
    void center(const std::string& s, float x, float y, int size, uint32_t rgb, float alpha = 1, bool = false) { text(s, x - width(s, size) / 2, y, size, rgb, alpha); }
    // Lettering with a dark rim, readable on any background.
    void label(const std::string& s, float x, float y, int size, uint32_t rgb, float alpha = 1, uint32_t rim = 0x1f1633) {
        x = std::floor((x - width(s, size) / 2) / 2) * 2;
        int k = big(size) > 2 ? 2 : 1;
        for (int j = -k; j <= k + (big(size) > 1); j++) for (int i = -k; i <= k; i++) if (i || j) text(s, x + i * 2, y + j * 2, size, rim, alpha);
        text(s, x, y, size, rgb, alpha);
    }
};
