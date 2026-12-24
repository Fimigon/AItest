// Real-time side of the renderer. Vector art is baked once into premultiplied
// 32-bit sprites, then blitted, tinted and lit here every frame.
#pragma once
#include "gfx.h"
#include <map>

const int SW = 1280, SH = 720;

struct Spr {
    int w = 0, h = 0;
    float ox = 0, oy = 0;  // origin inside the image
    std::vector<uint32_t> p;
};
inline uint32_t pack(const Col& c) {
    auto q = [](float f) { return (uint32_t)(std::clamp(f, 0.f, 1.f) * 255 + .5f); };
    return q(c.a) << 24 | q(c.r) << 16 | q(c.g) << 8 | q(c.b);
}
// Bakes a w*h sprite whose origin sits at ox,oy. s scales the drawing.
template <class F> Spr bake(float w, float h, float ox, float oy, float s, F draw) {
    Canvas c((int)std::ceil(w * s), (int)std::ceil(h * s));
    c.move(ox * s, oy * s); c.scale(s, s);
    draw(c);
    Spr r;
    r.w = c.w; r.h = c.h; r.ox = ox * s; r.oy = oy * s;
    r.p.reserve(c.px.size());
    for (auto& q : c.px) r.p.push_back(pack(q));
    return r;
}

struct Screen {
    std::vector<uint32_t> px;
    static const int LW = SW / 8 + 1, LH = SH / 8 + 1;
    std::vector<float> lr, lg, lb;
    Screen() : px(SW * SH), lr(LW * LH), lg(LW * LH), lb(LW * LH) {}

    static uint32_t mul(uint32_t c, uint32_t a) {  // a 0..256
        return ((c & 0xff00ff) * a >> 8 & 0xff00ff) | ((c >> 8 & 0xff00ff) * a & 0xff00ff00);
    }
    static uint32_t over(uint32_t d, uint32_t s) { return s + mul(d, 256 - (s >> 24) - (s >> 31)); }

    void clear(uint32_t c) { std::fill(px.begin(), px.end(), c); }

    // tint: colour mixed in by its alpha, used for hit flashes.
    void blit(const Spr& s, float X, float Y, float alpha = 1, bool flip = false, uint32_t tint = 0) {
        int x0 = (int)std::floor(X - (flip ? s.w - s.ox : s.ox) + .5f), y0 = (int)std::floor(Y - s.oy + .5f);
        int a = std::max(0, x0), b = std::min(SW, x0 + s.w), t = std::max(0, y0), u = std::min(SH, y0 + s.h);
        uint32_t al = (uint32_t)(std::clamp(alpha, 0.f, 1.f) * 256), ta = tint >> 24;
        for (int y = t; y < u; y++) {
            const uint32_t* q = &s.p[(size_t)(y - y0) * s.w];
            uint32_t* o = &px[(size_t)y * SW];
            for (int x = a; x < b; x++) {
                uint32_t c = q[flip ? s.w - 1 - (x - x0) : x - x0];
                if (!(c >> 24)) continue;
                if (ta) c = (c & 0xff000000) | ((mul(c, 256 - ta) + mul(mul(tint | 0xff000000, (c >> 24) + (c >> 31)), ta)) & 0xffffff);
                if (al < 256) c = mul(c, al);
                o[x] = over(o[x], c);
            }
        }
    }
    // Rotated and scaled, bilinear.
    void spin(const Spr& s, float X, float Y, float ang, float sx, float sy, float alpha = 1, uint32_t tint = 0) {
        if (std::fabs(sx) < .01f || std::fabs(sy) < .01f || alpha <= 0) return;
        float c = std::cos(ang), n = std::sin(ang), lx = 1e9, ly = 1e9, hx = -1e9, hy = -1e9;
        for (int i = 0; i < 4; i++) {
            float px_ = ((i & 1 ? s.w : 0) - s.ox) * sx, py = ((i & 2 ? s.h : 0) - s.oy) * sy;
            float x = X + px_ * c - py * n, y = Y + px_ * n + py * c;
            lx = std::min(lx, x); hx = std::max(hx, x); ly = std::min(ly, y); hy = std::max(hy, y);
        }
        int a = std::max(0, (int)lx), b = std::min(SW, (int)hx + 2), t = std::max(0, (int)ly), u = std::min(SH, (int)hy + 2);
        uint32_t al = (uint32_t)(std::clamp(alpha, 0.f, 1.f) * 256), ta = tint >> 24;
        float dux = c / sx, dvx = -n / sy;
        for (int y = t; y < u; y++) {
            float dx = a + .5f - X, dy = y + .5f - Y;
            float U = (dx * c + dy * n) / sx + s.ox - .5f, W = (-dx * n + dy * c) / sy + s.oy - .5f;
            for (int x = a; x < b; x++, U += dux, W += dvx) {
                if (U <= -1 || W <= -1 || U >= s.w || W >= s.h) continue;
                int iu = (int)std::floor(U), iv = (int)std::floor(W);
                uint32_t fu = (uint32_t)((U - iu) * 16), fv = (uint32_t)((W - iv) * 16);
                auto at = [&](int i, int j) -> uint32_t { return i < 0 || j < 0 || i >= s.w || j >= s.h ? 0 : s.p[(size_t)j * s.w + i]; };
                uint32_t p = at(iu, iv), q = at(iu + 1, iv), r = at(iu, iv + 1), v = at(iu + 1, iv + 1);
                if (!(p | q | r | v)) continue;
                uint32_t k = mul(p, (16 - fu) * (16 - fv)) + mul(q, fu * (16 - fv)) + mul(r, (16 - fu) * fv) + mul(v, fu * fv);
                if (!(k >> 24)) continue;
                if (ta) k = (k & 0xff000000) | ((mul(k, 256 - ta) + mul(mul(tint | 0xff000000, (k >> 24) + (k >> 31)), ta)) & 0xffffff);
                if (al < 256) k = mul(k, al);
                uint32_t& o = px[(size_t)y * SW + x];
                o = over(o, k);
            }
        }
    }
    void dot(float X, float Y, float r, uint32_t rgb, float alpha, bool add = false) {
        int a = std::max(0, (int)(X - r - 1)), b = std::min(SW - 1, (int)(X + r + 1)), t = std::max(0, (int)(Y - r - 1)), u = std::min(SH - 1, (int)(Y + r + 1));
        for (int y = t; y <= u; y++) for (int x = a; x <= b; x++) {
            float d = std::sqrt((x - X) * (x - X) + (y - Y) * (y - Y));
            float k = add ? std::max(0.f, 1 - d / r) : std::clamp(r - d + .5f, 0.f, 1.f);
            if (add) k *= k;
            mixPx(px[(size_t)y * SW + x], rgb, k * alpha, add);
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
    void ring(float X, float Y, float r, float wid, uint32_t rgb, float alpha, float squash = 1) {
        int a = std::max(0, (int)(X - r - wid)), b = std::min(SW - 1, (int)(X + r + wid));
        int t = std::max(0, (int)(Y - (r + wid) * squash)), u = std::min(SH - 1, (int)(Y + (r + wid) * squash));
        for (int y = t; y <= u; y++) for (int x = a; x <= b; x++) {
            float dy = (y - Y) / squash, d = std::fabs(std::sqrt((x - X) * (x - X) + dy * dy) - r);
            if (d < wid) mixPx(px[(size_t)y * SW + x], rgb, std::min(1.f, wid - d) * alpha);
        }
    }
    void disc(float X, float Y, float r, uint32_t rgb, float alpha, float squash = 1) {
        int t = std::max(0, (int)(Y - r * squash)), u = std::min(SH - 1, (int)(Y + r * squash));
        for (int y = t; y <= u; y++) {
            float dy = (y - Y) / squash, k = r * r - dy * dy;
            if (k <= 0) continue;
            k = std::sqrt(k);
            int a = std::max(0, (int)(X - k)), b = std::min(SW - 1, (int)(X + k));
            for (int x = a; x <= b; x++) mixPx(px[(size_t)y * SW + x], rgb, alpha);
        }
    }
    void rect(int x, int y, int w, int h, uint32_t rgb, float alpha) {
        for (int j = std::max(0, y); j < std::min(SH, y + h); j++)
            for (int i = std::max(0, x); i < std::min(SW, x + w); i++) mixPx(px[(size_t)j * SW + i], rgb, alpha);
    }

    // ---- lighting: a coarse colour grid multiplied over the frame
    void ambient(Col c) {
        std::fill(lr.begin(), lr.end(), c.r); std::fill(lg.begin(), lg.end(), c.g); std::fill(lb.begin(), lb.end(), c.b);
    }
    void lamp(float X, float Y, float r, Col c) {
        X /= 8; Y /= 8; r /= 8;
        int a = std::max(0, (int)(X - r)), b = std::min(LW - 1, (int)(X + r) + 1), t = std::max(0, (int)(Y - r)), u = std::min(LH - 1, (int)(Y + r) + 1);
        for (int y = t; y <= u; y++) for (int x = a; x <= b; x++) {
            float d = ((x - X) * (x - X) + (y - Y) * (y - Y)) / (r * r);
            if (d >= 1) continue;
            float k = (1 - d) * (1 - d) * c.a;
            int i = y * LW + x;
            lr[i] += c.r * k; lg[i] += c.g * k; lb[i] += c.b * k;
        }
    }
    // cap: how far lamps may brighten past the painted colour
    void applyLight(float cap) {
        for (int y = 0; y < SH; y++) {
            int j = y >> 3;
            float v = (y & 7) / 8.f;
            uint32_t* o = &px[(size_t)y * SW];
            for (int i = 0; i < SW / 8; i++) {
                int k = j * LW + i;
                auto g = [&](const std::vector<float>& f, int d) {
                    float q = f[k + d] * (1 - v) + f[k + d + LW] * v;
                    return (int)(std::min(q, cap) * 256 * 256);
                };
                int r = g(lr, 0), gg = g(lg, 0), b = g(lb, 0);
                int dr = (g(lr, 1) - r) / 8, dg = (g(lg, 1) - gg) / 8, db = (g(lb, 1) - b) / 8;
                for (int x = 0; x < 8; x++, r += dr, gg += dg, b += db) {
                    uint32_t c = o[i * 8 + x];
                    int R = (int)(c >> 16 & 255) * (r >> 8) >> 8, G = (int)(c >> 8 & 255) * (gg >> 8) >> 8, B = (int)(c & 255) * (b >> 8) >> 8;
                    o[i * 8 + x] = (uint32_t)(std::min(R, 255) << 16 | std::min(G, 255) << 8 | std::min(B, 255));
                }
            }
        }
    }

    // ---- text: glyphs are baked per size and weight, then tinted
    struct Glyph { int w, h; float adv; std::vector<uint8_t> a; };
    std::map<int, Glyph> cache;
    const Glyph& glyphOf(char ch, int size, bool bold) {
        int key = (ch << 10 | size) * 2 + bold;
        auto it = cache.find(key);
        if (it != cache.end()) return it->second;
        float k = size / 10.f, hi = 0;
        Path g = svg(glyph(ch));
        for (auto& u : g) for (auto& v : u) hi = std::max(hi, v.x);
        Glyph r{(int)((hi + 4) * k) + 2, (int)(17 * k) + 2, (hi + 2.5f) * k, {}};
        if (ch == ' ') r.adv = 4.6f * k;
        Canvas c(r.w, r.h);
        c.move(1.5f * k, 1.5f * k); c.scale(k, k);
        c.stroke(g, 0xffffff, bold ? 2.f : 1.5f);
        for (auto& q : c.px) r.a.push_back((uint8_t)(std::min(q.a, 1.f) * 255));
        return cache[key] = r;
    }
    float width(const std::string& s, int size, bool bold = false) {
        float w = 0;
        for (char c : s) w += glyphOf(c, size, bold).adv;
        return w;
    }
    float text(const std::string& s, float x, float y, int size, uint32_t rgb, float alpha = 1, bool bold = false) {
        for (char ch : s) {
            const Glyph& g = glyphOf(ch, size, bold);
            int X = (int)(x - size * .15f + .5f), Y = (int)(y - size * .15f + .5f);
            for (int j = std::max(0, -Y); j < g.h && Y + j < SH; j++)
                for (int i = std::max(0, -X); i < g.w && X + i < SW; i++)
                    if (uint8_t a = g.a[(size_t)j * g.w + i]) mixPx(px[(size_t)(Y + j) * SW + X + i], rgb, a / 255.f * alpha);
            x += g.adv;
        }
        return x;
    }
    void center(const std::string& s, float x, float y, int size, uint32_t rgb, float alpha = 1, bool bold = false) {
        text(s, x - width(s, size, bold) / 2, y, size, rgb, alpha, bold);
    }
    // Text with a dark rim, readable on any background.
    void label(const std::string& s, float x, float y, int size, uint32_t rgb, float alpha = 1, uint32_t rim = 0x43263f) {
        x -= width(s, size, true) / 2;
        for (int i = 0; i < 8; i++) text(s, x + 2.2f * std::cos(i * .785f), y + 2.2f * std::sin(i * .785f), size, rim, alpha * .8f, true);
        text(s, x, y, size, rgb, alpha, true);
    }
};
