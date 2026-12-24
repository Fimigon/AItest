// Software vector renderer. Everything on screen comes from this file: no
// libraries, no image files. Shapes are SVG-style path strings or polylines,
// filled with anti-aliased scanline coverage.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <string>
#include <vector>

struct V { float x, y; };
inline V operator+(V a, V b) { return {a.x + b.x, a.y + b.y}; }
inline V operator-(V a, V b) { return {a.x - b.x, a.y - b.y}; }
inline V operator*(V a, float s) { return {a.x * s, a.y * s}; }
inline float len(V a) { return std::sqrt(a.x * a.x + a.y * a.y); }

struct Col { float r, g, b, a; };
inline Col hex(uint32_t c, float a = 1) {
    return {((c >> 16) & 255) / 255.f, ((c >> 8) & 255) / 255.f, (c & 255) / 255.f, a};
}
inline Col mix(Col a, Col b, float t) {
    return {a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t, a.a + (b.a - a.a) * t};
}
inline Col alpha(Col c, float a) { c.a = a; return c; }

struct Mat {
    float a = 1, b = 0, c = 0, d = 1, e = 0, f = 0;
    V operator()(V p) const { return {a * p.x + c * p.y + e, b * p.x + d * p.y + f}; }
    Mat operator*(const Mat& m) const {
        return {a * m.a + c * m.b, b * m.a + d * m.b, a * m.c + c * m.d, b * m.c + d * m.d,
                a * m.e + c * m.f + e, b * m.e + d * m.f + f};
    }
};

typedef std::vector<std::vector<V>> Path;

// Absolute M L Q C Z only.
inline Path svg(const char* s) {
    Path p;
    V cur{0, 0};
    char cmd = 0;
    auto num = [&] { char* e; float v = std::strtof(s, &e); s = e; return v; };
    auto pt = [&] { float x = num(), y = num(); return V{x, y}; };
    for (;;) {
        while (*s == ' ' || *s == ',' || *s == '\n') s++;
        if (!*s) break;
        if (std::isalpha((unsigned char)*s)) cmd = *s++;
        if (cmd == 'Z') { cmd = 0; continue; }
        if (cmd == 'M') { cur = pt(); p.push_back({cur}); cmd = 'L'; continue; }
        if (cmd == 'L') { cur = pt(); p.back().push_back(cur); }
        else if (cmd == 'Q') {
            V a = pt(), b = pt();
            for (int i = 1; i <= 14; i++) {
                float t = i / 14.f, u = 1 - t;
                p.back().push_back(cur * (u * u) + a * (2 * u * t) + b * (t * t));
            }
            cur = b;
        } else if (cmd == 'C') {
            V a = pt(), b = pt(), c = pt();
            for (int i = 1; i <= 28; i++) {
                float t = i / 28.f, u = 1 - t;
                p.back().push_back(cur * (u * u * u) + a * (3 * u * u * t) + b * (3 * u * t * t) + c * (t * t * t));
            }
            cur = c;
        } else break;
    }
    return p;
}
inline Path ell(float x, float y, float rx, float ry) {
    Path p(1);
    for (int i = 0; i < 40; i++) {
        float t = i * 6.2831853f / 40;
        p[0].push_back({x + rx * std::cos(t), y + ry * std::sin(t)});
    }
    return p;
}
inline Path rrect(float x, float y, float w, float h, float r) {
    Path p(1);
    V c[4] = {{x + w - r, y + h - r}, {x + r, y + h - r}, {x + r, y + r}, {x + w - r, y + r}};
    for (int k = 0; k < 4; k++)
        for (int i = 0; i <= 8; i++) {
            float t = (k + i / 8.f) * 1.5707963f;
            p[0].push_back({c[k].x + r * std::cos(t), c[k].y + r * std::sin(t)});
        }
    return p;
}
// Closed smooth curve through the points (Catmull-Rom).
inline Path blob(const std::vector<V>& q) {
    Path p(1);
    int n = (int)q.size();
    for (int i = 0; i < n; i++) {
        V a = q[(i + n - 1) % n], b = q[i], c = q[(i + 1) % n], d = q[(i + 2) % n];
        for (int k = 0; k < 10; k++) {
            float t = k / 10.f, t2 = t * t, t3 = t2 * t;
            p[0].push_back((b * 2 + (c - a) * t + (a * 2 - b * 5 + c * 4 - d) * t2 + (b * 3 - a - c * 3 + d) * t3) * .5f);
        }
    }
    return p;
}
inline Path flipX(Path p) {
    for (auto& s : p) for (auto& v : s) v.x = -v.x;
    return p;
}
inline Path join(Path a, const Path& b) { a.insert(a.end(), b.begin(), b.end()); return a; }

struct Paint {
    int kind = 0; // 0 solid, 1 linear, 2 radial
    Col c0{}, c1{};
    V p{}, q{};
    float r = 1;
    Paint(Col c) : c0(c) {}
    Paint(uint32_t c) : c0(hex(c)) {}
};
inline Paint lin(V p, V q, Col a, Col b) { Paint t(a); t.kind = 1; t.c1 = b; t.p = p; t.q = q; return t; }
inline Paint lin(V p, V q, uint32_t a, uint32_t b) { return lin(p, q, hex(a), hex(b)); }
inline Paint rad(V p, float r, Col a, Col b) { Paint t(a); t.kind = 2; t.c1 = b; t.p = p; t.r = r; return t; }

struct Mask { int x0 = 0, y0 = 0, w = 0, h = 0; std::vector<float> v; };

struct Canvas {
    int w, h;
    std::vector<Col> px; // premultiplied
    Mat m;
    std::vector<Mat> ms;
    std::vector<Mask> clips;
    Canvas(int W, int H, Col c = {0, 0, 0, 0}) : w(W), h(H), px(W * H, Col{c.r * c.a, c.g * c.a, c.b * c.a, c.a}) {}

    void push() { ms.push_back(m); }
    void pop() { m = ms.back(); ms.pop_back(); }
    void move(float x, float y) { m = m * Mat{1, 0, 0, 1, x, y}; }
    void scale(float x, float y) { m = m * Mat{x, 0, 0, y, 0, 0}; }
    void rot(float t) { m = m * Mat{std::cos(t), std::sin(t), -std::sin(t), std::cos(t), 0, 0}; }

    Mask raster(const Path& path, float soft = 0) {
        struct E { float x0, y0, x1, y1; int d; };
        std::vector<E> es;
        float lx = 1e9, ly = 1e9, hx = -1e9, hy = -1e9;
        for (auto& s : path) {
            size_t n = s.size();
            for (size_t i = 0; i < n; i++) {
                V a = m(s[i]), b = m(s[(i + 1) % n]);
                lx = std::min(lx, a.x); hx = std::max(hx, a.x);
                ly = std::min(ly, a.y); hy = std::max(hy, a.y);
                if (a.y < b.y) es.push_back({a.x, a.y, b.x, b.y, 1});
                else if (a.y > b.y) es.push_back({b.x, b.y, a.x, a.y, -1});
            }
        }
        Mask k;
        soft *= std::sqrt(std::fabs(m.a * m.d - m.b * m.c));
        int pad = (int)(soft * 2) + 1;
        k.x0 = std::max(0, (int)std::floor(lx) - pad); k.y0 = std::max(0, (int)std::floor(ly) - pad);
        int x1 = std::min(w, (int)std::ceil(hx) + pad), y1 = std::min(h, (int)std::ceil(hy) + pad);
        if (x1 <= k.x0 || y1 <= k.y0) return k;
        k.w = x1 - k.x0; k.h = y1 - k.y0;
        k.v.assign((size_t)k.w * k.h, 0);
        const int SS = 5;
        std::sort(es.begin(), es.end(), [](const E& a, const E& b) { return a.y0 < b.y0; });
        std::vector<E> act;
        size_t next = 0;
        std::vector<std::pair<float, int>> xs;
        for (int y = 0; y < k.h * SS; y++) {
            float sy = k.y0 + (y + .5f) / SS;
            while (next < es.size() && es[next].y0 <= sy) act.push_back(es[next++]);
            xs.clear();
            for (size_t i = 0; i < act.size();) {
                if (act[i].y1 <= sy) { act[i] = act.back(); act.pop_back(); continue; }
                auto& e = act[i++];
                xs.push_back({e.x0 + (e.x1 - e.x0) * (sy - e.y0) / (e.y1 - e.y0), e.d});
            }
            std::sort(xs.begin(), xs.end());
            float* row = &k.v[(size_t)(y / SS) * k.w];
            int wn = 0;
            for (size_t i = 0; i + 1 < xs.size(); i++) {
                wn += xs[i].second;
                if (!wn) continue;
                float a = std::max(0.f, xs[i].first - k.x0), b = std::min((float)k.w, xs[i + 1].first - k.x0);
                if (b <= a) continue;
                int ia = (int)a, ib = (int)b;
                if (ia == ib) { row[ia] += (b - a) / SS; continue; }
                row[ia] += (ia + 1 - a) / SS;
                for (int x = ia + 1; x < ib; x++) row[x] += 1.f / SS;
                if (ib < k.w) row[ib] += (b - ib) / SS;
            }
        }
        if (soft > .5f) for (int it = 0; it < 2; it++) blur(k, std::max(1, (int)(soft * .7f)));
        return k;
    }
    static void blur(Mask& k, int r) {
        std::vector<float> t(std::max(k.w, k.h));
        auto pass = [&](float* p, int n, int st) {
            float s = 0;
            for (int i = 0; i < n; i++) t[i] = p[(size_t)i * st];
            for (int i = 0; i < std::min(r, n); i++) s += t[i];
            for (int i = 0; i < n; i++) {
                if (i + r < n) s += t[i + r];
                if (i - r - 1 >= 0) s -= t[i - r - 1];
                p[(size_t)i * st] = std::max(0.f, s / (2 * r + 1));
            }
        };
        for (int y = 0; y < k.h; y++) pass(&k.v[(size_t)y * k.w], k.w, 1);
        for (int x = 0; x < k.w; x++) pass(&k.v[x], k.h, k.w);
    }
    float clipAt(int x, int y) const {
        float c = 1;
        for (auto& k : clips) {
            int i = x - k.x0, j = y - k.y0;
            if (i < 0 || j < 0 || i >= k.w || j >= k.h) return 0;
            c *= k.v[(size_t)j * k.w + i];
        }
        return c;
    }
    void clip(const Path& p) { clips.push_back(raster(p)); }
    void unclip() { clips.pop_back(); }

    void fill(const Path& path, Paint p, float soft = 0) {
        Mask k = raster(path, soft);
        float det = m.a * m.d - m.b * m.c;
        for (int y = 0; y < k.h; y++)
            for (int x = 0; x < k.w; x++) {
                float c = k.v[(size_t)y * k.w + x];
                if (c <= .002f) continue;
                if (!clips.empty()) c *= clipAt(x + k.x0, y + k.y0);
                Col s = p.c0;
                if (p.kind) {
                    float X = x + k.x0 + .5f - m.e, Y = y + k.y0 + .5f - m.f;
                    V l{(m.d * X - m.c * Y) / det, (m.a * Y - m.b * X) / det}, d = p.q - p.p;
                    float t = p.kind == 1 ? ((l.x - p.p.x) * d.x + (l.y - p.p.y) * d.y) / (d.x * d.x + d.y * d.y)
                                          : len(l - p.p) / p.r;
                    s = mix(p.c0, p.c1, std::clamp(t, 0.f, 1.f));
                }
                float a = std::min(1.f, c) * s.a;
                Col& o = px[(size_t)(y + k.y0) * w + x + k.x0];
                o = {o.r * (1 - a) + s.r * a, o.g * (1 - a) + s.g * a, o.b * (1 - a) + s.b * a, o.a * (1 - a) + a};
            }
    }
    // Pen stroke. taper 0 = even width, 1 = pointed at both ends, 2 = pointed at the end only.
    static Path pen(const Path& path, float wid, int taper = 0, bool closed = false) {
        Path out;
        for (auto s : path) {
            if (closed) s.push_back(s[0]);
            size_t n = s.size();
            std::vector<float> at(n, 0);
            for (size_t i = 1; i < n; i++) at[i] = at[i - 1] + len(s[i] - s[i - 1]);
            float L = std::max(at.back(), 1e-4f);
            auto R = [&](size_t i) {
                float t = at[i] / L;
                if (taper == 1) return wid * .5f * std::max(.08f, std::sin(t * 3.14159f));
                if (taper == 2) return wid * .5f * std::max(.08f, 1 - t);
                return wid * .5f;
            };
            for (size_t i = 0; i < n; i++) {
                std::vector<V> c;
                const int K = 12 + (int)(R(i) * .8f);
                for (int j = 0; j < K; j++) {
                    float t = j * 6.2831853f / K;
                    c.push_back({s[i].x + R(i) * std::cos(t), s[i].y + R(i) * std::sin(t)});
                }
                out.push_back(c);
                if (i + 1 == n) break;
                V d = s[i + 1] - s[i];
                float l = len(d);
                if (l < 1e-4f) continue;
                V q{-d.y / l, d.x / l};
                out.push_back({s[i] - q * R(i), s[i + 1] - q * R(i + 1), s[i + 1] + q * R(i + 1), s[i] + q * R(i)});
            }
        }
        return out;
    }
    void stroke(const Path& p, Paint c, float wid, int taper = 0) { fill(pen(p, wid, taper), c); }
    void outline(const Path& p, Paint c, float wid) { fill(pen(p, wid, 0, true), c); }
    void shape(const Path& p, Paint f, Paint line, float wid) { outline(p, line, wid); fill(p, f); }

    // Uncompressed PNG, used for screenshots.
    bool png(const char* name) const {
        std::vector<uint8_t> raw;
        for (int y = 0; y < h; y++) {
            raw.push_back(0);
            for (int x = 0; x < w; x++) {
                const Col& c = px[(size_t)y * w + x];
                for (float f : {c.r, c.g, c.b}) raw.push_back((uint8_t)(std::clamp(f, 0.f, 1.f) * 255 + .5f));
            }
        }
        std::vector<uint8_t> z = {0x78, 1};
        uint32_t A = 1, B = 0;
        for (uint8_t c : raw) { A = (A + c) % 65521; B = (B + A) % 65521; }
        for (size_t i = 0; i < raw.size(); i += 65535) {
            size_t n = std::min<size_t>(65535, raw.size() - i);
            z.push_back(i + n == raw.size());
            for (int v : {(int)n & 255, (int)n >> 8, (int)~n & 255, ((int)~n >> 8) & 255}) z.push_back((uint8_t)v);
            z.insert(z.end(), raw.begin() + i, raw.begin() + i + n);
        }
        auto be = [](std::vector<uint8_t>& o, uint32_t v) { for (int i = 24; i >= 0; i -= 8) o.push_back((uint8_t)(v >> i)); };
        be(z, B << 16 | A);
        FILE* f = std::fopen(name, "wb");
        if (!f) return false;
        auto chunk = [&](const char* t, const std::vector<uint8_t>& d) {
            std::vector<uint8_t> o;
            be(o, (uint32_t)d.size());
            o.insert(o.end(), t, t + 4);
            o.insert(o.end(), d.begin(), d.end());
            uint32_t c = ~0u;
            for (size_t i = 4; i < o.size(); i++) {
                c ^= o[i];
                for (int k = 0; k < 8; k++) c = c >> 1 ^ (c & 1 ? 0xEDB88320u : 0);
            }
            be(o, ~c);
            std::fwrite(o.data(), 1, o.size(), f);
        };
        std::fwrite("\x89PNG\r\n\x1a\n", 1, 8, f);
        std::vector<uint8_t> hd;
        be(hd, w); be(hd, h);
        for (int v : {8, 2, 0, 0, 0}) hd.push_back((uint8_t)v);
        chunk("IHDR", hd); chunk("IDAT", z); chunk("IEND", {});
        std::fclose(f);
        return true;
    }
};

// Rounded stroke font. Cap height 0..10, x-height 4, descender to 13.
inline const char* glyph(char c) {
    switch (c) {
    case 'A': return "M0 10 L3.5 0 L7 10 M1.4 6.5 L5.6 6.5";
    case 'B': return "M0 0 L0 10 L3 10 C7 10 7 5 3 5 L0 5 M3 5 C6 5 6 0 3 0 L0 0";
    case 'C': return "M6.5 2 C4 -1.5 0 0 0 5 C0 10 4 11.5 6.5 8";
    case 'D': return "M0 0 L0 10 L2.5 10 C8 10 8 0 2.5 0 L0 0";
    case 'E': return "M5.5 0 L0 0 L0 10 L5.5 10 M0 5 L4.5 5";
    case 'F': return "M5.5 0 L0 0 L0 10 M0 5 L4.5 5";
    case 'G': return "M6.5 2 C4 -1.5 0 0 0 5 C0 11.5 7 11.5 7 5.5 L4 5.5";
    case 'H': return "M0 0 L0 10 M6.5 0 L6.5 10 M0 5 L6.5 5";
    case 'I': return "M0.5 0 L0.5 10";
    case 'J': return "M4.5 0 L4.5 7 C4.5 11 0 11 0 7.5";
    case 'K': return "M0 0 L0 10 M6 0 L0 6 M2 4.2 L6.3 10";
    case 'L': return "M0 0 L0 10 L5.5 10";
    case 'M': return "M0 10 L0.6 0 L4.2 7 L7.8 0 L8.4 10";
    case 'N': return "M0 10 L0 0 L6.5 10 L6.5 0";
    case 'O': return "M4 0 C-1.3 0 -1.3 10 4 10 C9.3 10 9.3 0 4 0";
    case 'P': return "M0 10 L0 0 L3 0 C7.5 0 7.5 6 3 6 L0 6";
    case 'Q': return "M4 0 C-1.3 0 -1.3 10 4 10 C9.3 10 9.3 0 4 0 M5 7.5 L8 11";
    case 'R': return "M0 10 L0 0 L3 0 C7.2 0 7.2 5.5 3 5.5 L0 5.5 M3 5.5 L6.5 10";
    case 'S': return "M6 1.5 C4 -1 0 -0.3 0.3 2.6 C0.6 5.6 6.3 4.4 6.3 7.4 C6.3 10.8 1.5 10.8 0 8.3";
    case 'T': return "M0 0 L7 0 M3.5 0 L3.5 10";
    case 'U': return "M0 0 L0 6.5 C0 11.2 6.5 11.2 6.5 6.5 L6.5 0";
    case 'V': return "M0 0 L3.5 10 L7 0";
    case 'W': return "M0 0 L2.2 10 L4.6 2.5 L7 10 L9.2 0";
    case 'X': return "M0 0 L6.5 10 M6.5 0 L0 10";
    case 'Y': return "M0 0 L3.4 5 L6.8 0 M3.4 5 L3.4 10";
    case 'Z': return "M0 0 L6 0 L0 10 L6 10";
    case 'a': return "M5 4 L5 10 M5 7 C5 3 0 3 0 7 C0 11 5 11 5 7";
    case 'b': return "M0 0 L0 10 M0 7 C0 3 5.2 3 5.2 7 C5.2 11 0 11 0 7";
    case 'c': return "M4.6 5 C2.8 3 0 4 0 7 C0 10 2.8 11 4.6 9";
    case 'd': return "M5 0 L5 10 M5 7 C5 3 0 3 0 7 C0 11 5 11 5 7";
    case 'e': return "M0 7 L5 7 C5 3 0 3 0 7 C0 10.6 3.4 11 4.8 9";
    case 'f': return "M3.8 0.3 C2 -0.3 1.3 0.8 1.3 2.5 L1.3 10 M0 4.3 L3.4 4.3";
    case 'g': return "M5 4 L5 10.5 C5 14 1.5 13.8 0.4 12.4 M5 7 C5 3 0 3 0 7 C0 11 5 11 5 7";
    case 'h': return "M0 0 L0 10 M0 6.5 C0.5 3.2 4.6 3.2 4.6 6.5 L4.6 10";
    case 'i': return "M0.5 4 L0.5 10 M0.5 1.2 L0.5 1.3";
    case 'j': return "M1.5 4 L1.5 11 C1.5 13 0.5 13.2 -0.5 12.8 M1.5 1.2 L1.5 1.3";
    case 'k': return "M0 0 L0 10 M4.3 4 L0 7.5 M1.6 6.3 L4.6 10";
    case 'l': return "M0.5 0 L0.5 8.5 C0.5 9.7 1 10 1.8 10";
    case 'm': return "M0 4 L0 10 M0 6.5 C0.4 3.2 3.8 3.2 3.8 6.5 L3.8 10 M3.8 6.5 C4.2 3.2 7.6 3.2 7.6 6.5 L7.6 10";
    case 'n': return "M0 4 L0 10 M0 6.5 C0.5 3.2 4.6 3.2 4.6 6.5 L4.6 10";
    case 'o': return "M2.7 4 C-0.9 4 -0.9 10 2.7 10 C6.3 10 6.3 4 2.7 4";
    case 'p': return "M0 4 L0 13 M0 7 C0 3 5.2 3 5.2 7 C5.2 11 0 11 0 7";
    case 'q': return "M5 4 L5 13 M5 7 C5 3 0 3 0 7 C0 11 5 11 5 7";
    case 'r': return "M0 4 L0 10 M0 6.8 C0.3 4.6 1.6 3.8 3.2 4.2";
    case 's': return "M4.2 4.8 C2.6 3.4 0 3.9 0.2 5.6 C0.4 7.4 4.4 6.7 4.4 8.5 C4.4 10.5 1.2 10.5 0 9.1";
    case 't': return "M1.4 1.5 L1.4 8 C1.4 9.8 2.4 10.2 3.6 9.8 M0 4 L3.5 4";
    case 'u': return "M0 4 L0 7.5 C0 10.8 4.6 10.8 4.6 7.5 M4.6 4 L4.6 10";
    case 'v': return "M0 4 L2.5 10 L5 4";
    case 'w': return "M0 4 L1.7 10 L3.6 5.2 L5.5 10 L7.2 4";
    case 'x': return "M0 4 L4.6 10 M4.6 4 L0 10";
    case 'y': return "M0 4 L2.5 10 M5 4 L2 11.5 C1.6 12.8 0.8 13.1 0 12.9";
    case 'z': return "M0 4 L4.5 4 L0 10 L4.5 10";
    case '0': return "M3 0 C-1 0 -1 10 3 10 C7 10 7 0 3 0";
    case '1': return "M0.5 2 L3 0 L3 10";
    case '2': return "M0.2 2.5 C0.6 -1 5.8 -0.8 5.6 2.8 C5.5 5 2 7 0 10 L6 10";
    case '3': return "M0.3 1.2 C2 -0.8 5.6 -0.3 5.4 2.4 C5.3 4.3 3.6 4.8 2.2 4.8 C4 4.8 6 5.5 5.9 7.4 C5.7 10.7 1.5 10.8 0 8.6";
    case '4': return "M4.5 10 L4.5 0 L0 7 L6.3 7";
    case '5': return "M5.4 0 L0.8 0 L0.4 4.6 C3 3.2 6 4.2 5.9 7 C5.8 10.6 1.6 10.8 0 8.8";
    case '6': return "M5 0.4 C1 0.4 0 4 0 6.8 C0 11 5.8 11 5.8 6.8 C5.8 3 0.8 3 0 6.4";
    case '7': return "M0 0 L6 0 L2 10";
    case '8': return "M3 4.8 C-0.8 4.4 -0.4 0 3 0 C6.4 0 6.8 4.4 3 4.8 C-1.4 5.3 -1 10 3 10 C7 10 7.4 5.3 3 4.8";
    case '9': return "M5.8 3.6 C5 7 0 7 0 3.2 C0 -1 5.8 -1 5.8 3.2 C5.8 6 4.8 9.6 0.8 9.6";
    case '.': return "M0.5 9.8 L0.5 9.9";
    case ',': return "M0.8 9.6 L0.2 11.6";
    case '!': return "M0.5 0 L0.5 6.8 M0.5 9.8 L0.5 9.9";
    case '?': return "M0 2 C0.4 -0.8 5.2 -0.8 5 2.4 C4.9 4.6 2.6 4.6 2.6 7 M2.6 9.8 L2.6 9.9";
    case '\'': return "M0.5 0 L0.3 2.4";
    case '-': return "M0 6 L3.6 6";
    case ':': return "M0.5 5 L0.5 5.1 M0.5 9.6 L0.5 9.7";
    case '/': return "M0 11 L4 -0.5";
    case '(': return "M2.6 -0.8 C-0.8 3 -0.8 8 2.6 11.6";
    case ')': return "M0 -0.8 C3.4 3 3.4 8 0 11.6";
    case '+': return "M0 5.5 L5 5.5 M2.5 3 L2.5 8";
    case '%': return "M0 10 L6.5 0 M1.3 0.5 L1.3 2 M5.2 8 L5.2 9.5";
    case '~': return "M0 6 C1.5 3.6 3.5 8.4 5.4 5.6";
    }
    return "";
}
// Draws text with its top left at x,y. Returns the width. Pass null to measure.
inline float text(Canvas* c, const std::string& s, float x, float y, float size, Paint p, float wid = 1.5f) {
    float k = size / 10, at = 0;
    for (char ch : s) {
        if (ch == ' ') { at += 4.6f; continue; }
        Path g = svg(glyph(ch));
        float hi = 0;
        for (auto& u : g) for (auto& v : u) hi = std::max(hi, v.x);
        if (c) {
            c->push(); c->move(x + at * k, y); c->scale(k, k);
            c->stroke(g, p, wid);
            c->pop();
        }
        at += hi + 2.5f;
    }
    return at * k;
}
