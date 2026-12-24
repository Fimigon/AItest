// All characters and scenery, drawn in code with gfx.h.
#pragma once
#include "gfx.h"

const uint32_t INK = 0x1f1633;

struct Look {
    uint32_t hair, hairLo, hairHi, eye, eyeLo, cloth, clothLo, trim;
    int style;  // 0 long, 1 twin tails, 2 bob, 3 ponytail
    int extra;  // 0 bell, 1 flower, 2 glasses, 3 witch hat, 4 headband
};
enum Who { MOCHI, PEACH, YORU, HAZEL, YUKI, KURO, HUSH, LUNA, CAST_N };
const char* const NAMES[CAST_N] = {"Mochi", "Peach", "Yoru", "Hazel", "Yuki", "Kuro", "Hush", "Luna"};
const Look CAST[CAST_N] = {
    {0xef7a92, 0xcf4b72, 0xffaeb5, 0x44aeb0, 0x1d4f73, 0x3e5a99, 0x2a3a6e, 0xffd766, 0, 0},
    {0xfff0c9, 0xe0b070, 0xffffff, 0x58b868, 0x1f6a4a, 0xf28b82, 0xc05a66, 0xffffff, 1, 1},
    {0x6b5a9c, 0x443670, 0xa796d8, 0xf0a93c, 0x9c4c1c, 0x4b3a78, 0x32265a, 0xc9a6ff, 0, 3},
    {0xb97a50, 0x80482f, 0xe6b487, 0x8a5cd0, 0x47287c, 0x7fae72, 0x4f7d55, 0xfff3d6, 2, 2},
    {0xf4f6ff, 0xa9b4dc, 0xffffff, 0xe05a7a, 0x8a2347, 0xb9364f, 0x7e1f3c, 0xffd873, 3, 4},
    {0x4a4358, 0x2c2738, 0x857b9e, 0x6fcf5a, 0x226b3c, 0xf5c35c, 0xc98a34, 0xffffff, 2, 5},
    {0xb9b4d6, 0x6d6499, 0xe9e6ff, 0xb56bff, 0x4a1c8c, 0x2c2446, 0x191430, 0x8d6fe0, 0, 6},
    {0xfff6df, 0xd9b98a, 0xffffff, 0xf2b632, 0xa8641c, 0xf3f0ff, 0xb9b4e6, 0xffd873, 0, 7},
};

inline float rnd(float a, float b) {
    static thread_local uint32_t s = 12345;
    s ^= s << 13; s ^= s >> 17; s ^= s << 5;
    return a + (b - a) * (s & 0xffff) / 65535.f;
}
inline void star(Canvas& c, float x, float y, float r, Col k) {
    Path p(1);
    for (int i = 0; i < 8; i++) {
        float q = i & 1 ? r * .22f : r, t = i * .785398f;
        p[0].push_back({x + q * std::sin(t), y - q * std::cos(t)});
    }
    c.fill(p, k);
}
inline void heart(Canvas& c, float x, float y, float s, Paint k) {
    c.push(); c.move(x, y); c.scale(s, s);
    c.fill(svg("M0 1 C-1.6 -.2 -1 -1.2 -.4 -1 C-.15 -.95 0 -.7 0 -.55 C0 -.7 .15 -.95 .4 -1 C1 -1.2 1.6 -.2 0 1 Z"), k);
    c.pop();
}

// ---------------------------------------------------------------- portrait
// Origin is the centre of the head. Head is about 230 wide.
// expr: 0 smile, 1 laughing, 2 sad, 3 surprised, 4 determined.
inline void portrait(Canvas& c, const Look& L, int expr = 0, bool paw = false, bool shut = false, bool talk = false) {
    uint32_t skin = 0xffe6d8, skinLo = 0xf3b7a8;

    // tail
    Path tail = svg("M 120 400 C 230 390 270 300 232 226 C 212 186 236 150 262 160");
    c.stroke(tail, INK, 50); c.stroke(tail, L.hairLo, 42); 
    c.push(); c.move(-5, -5); c.stroke(tail, L.hair, 26); c.pop();
    c.fill(ell(258, 164, 20, 18), hex(0xffffff, .55f), 5);

    // back hair
    if (L.style == 1) for (int s = -1; s <= 1; s += 2) {
        c.push(); c.scale(s, 1);
        Path t = svg("M 96 -70 C 190 -120 236 -30 214 70 C 200 140 214 200 246 236 C 200 250 160 226 146 180 C 140 214 146 232 156 250 C 118 236 104 180 112 110 C 118 50 112 0 88 -30 Z");
        c.shape(t, lin({0, -80}, {0, 240}, L.hair, L.hairLo), INK, 5);
        c.stroke(svg("M 130 -60 C 180 -40 180 60 168 130"), hex(L.hairHi, .7f), 9, 1);
        c.stroke(svg("M 120 -30 C 150 40 130 130 140 200"), hex(L.hairLo), 6, 1);
        c.pop();
    }
    if (L.style == 3) {
        Path t = svg("M 40 -130 C 130 -190 220 -120 206 0 C 198 80 214 150 250 200 C 200 206 160 180 150 130 C 140 60 150 -10 60 -70 Z");
        c.shape(t, lin({0, -140}, {0, 200}, L.hair, L.hairLo), INK, 5);
        c.stroke(svg("M 110 -130 C 190 -110 170 20 186 120"), hex(L.hairLo), 8, 1);
        c.stroke(svg("M 130 -120 C 210 -80 180 20 200 110"), hex(L.hairHi, .8f), 7, 1);
    }
    Path back = L.style ? svg("M 0 -136 C -90 -138 -134 -70 -130 20 C -130 70 -140 100 -132 132 Q -100 150 -70 138 L 70 138 Q 100 150 132 132 C 140 100 130 70 130 20 C 134 -70 90 -138 0 -136 Z") : svg("M 0 -136 C -90 -138 -134 -70 -128 20 C -124 110 -166 170 -158 262 C -154 312 -176 330 -190 344 "
                    "C -150 348 -128 330 -118 306 C -112 340 -120 362 -132 380 C -92 372 -70 340 -66 300 L 66 300 "
                    "C 70 340 92 372 132 380 C 120 362 112 340 118 306 C 128 330 150 348 190 344 C 176 330 154 312 158 262 "
                    "C 166 170 124 110 128 20 C 134 -70 90 -138 0 -136 Z");
    c.shape(back, lin({0, 0}, {0, 330}, L.hairLo, L.hair), INK, 5);
    c.clip(back);
    c.fill(ell(0, 130, 108, 120), hex(L.hairLo, .85f), 16);
    if (!L.style) for (int s = -1; s <= 1; s += 2) for (int i = 0; i < 4; i++) {
        float x = s * (106 + i * 11.f);
        Path k = svg("M 0 0 C 6 80 -18 140 4 250");
        c.push(); c.move(x, 50 + i * 20); c.scale(-s, 1); c.stroke(k, hex(i % 2 ? L.hairHi : L.hairLo, .6f), 6, 1); c.pop();
    }
    c.unclip();

    // neck and body
    Path neck = svg("M -27 88 C -26 120 -30 138 -46 150 L 46 150 C 30 138 26 120 27 88 Z");
    c.shape(neck, skin, INK, 5);
    c.clip(neck); c.fill(ell(0, 98, 52, 26), skinLo, 3); c.unclip();
    Path dress = svg("M -92 200 C -98 280 -110 340 -128 430 L 128 430 C 110 340 98 280 92 200 Z");
    c.shape(dress, lin({-90, 0}, {110, 0}, 0xfffaf2, 0xe3d3e6), INK, 5);
    for (int i = -1; i <= 1; i++) c.stroke(svg(i ? "M 0 290 C 4 340 10 380 18 430" : "M 0 250 L 0 430"), hex(0xc9b0cf, .8f), 4, 1);

    // capelet
    Path cape = svg("M -40 138 C -84 150 -134 168 -152 214 C -166 252 -168 280 -170 304 Q -146 322 -122 306 Q -92 326 -62 308 "
                    "Q -30 326 0 308 Q 30 326 62 308 Q 92 326 122 306 Q 146 322 170 304 C 168 280 166 252 152 214 C 134 168 84 150 40 138 Q 0 168 -40 138 Z");
    c.shape(cape, lin({-60, 140}, {60, 330}, L.cloth, L.clothLo), INK, 5);
    c.clip(cape);
    c.fill(svg("M -170 330 C -150 240 -130 200 -80 170 C -112 220 -120 270 -118 330 Z"), hex(0xffffff, .10f), 3);
    c.stroke(svg("M -186 288 Q -146 306 -122 290 Q -92 310 -62 292 Q -30 310 0 292 Q 30 310 62 292 Q 92 310 122 290 Q 146 306 186 288"), L.trim, 5);
    c.stroke(svg("M -70 190 C -86 230 -90 260 -92 300"), hex(L.clothLo, .9f), 6, 1);
    c.stroke(svg("M 76 190 C 92 230 94 260 94 300"), hex(0x1c2148, .8f), 7, 1);
    for (int i = 0; i < 5; i++) star(c, -128 + i * 64, 262 + (i % 2 ? 0 : -14), 9, hex(L.trim));
    c.unclip();
    // white collar
    Path col = svg("M -42 134 C -70 146 -92 160 -100 178 C -70 206 -40 208 -6 184 L 0 170 L 6 184 C 40 208 70 206 100 178 C 92 160 70 146 42 134 Q 0 176 -42 134 Z");
    c.shape(col, lin({0, 140}, {0, 206}, 0xffffff, 0xe5dcf0), INK, 4);
    // ribbon and bell
    for (int s = -1; s <= 1; s += 2) {
        c.push(); c.move(0, 186); c.scale(s, 1);
        Path tl = svg("M 4 4 C 12 30 20 50 34 66 L 38 48 L 54 52 C 36 34 24 16 16 0 Z");
        c.shape(tl, 0xc93a5e, INK, 4);
        Path bow = svg("M 0 0 C 14 -30 48 -36 60 -24 C 66 -8 64 14 56 24 C 40 28 16 18 0 0 Z");
        c.shape(bow, lin({0, -30}, {0, 26}, 0xff6f8c, 0xd23f64), INK, 4);
        c.stroke(svg("M 8 0 C 22 -6 34 -6 44 -10"), hex(0x9c2348), 4, 2);
        c.stroke(svg("M 22 -20 C 32 -26 44 -26 50 -20"), hex(0xffc4cf), 4, 1);
        c.pop();
    }
    c.shape(ell(0, 190, 19, 19), rad({-6, 183}, 26, hex(0xfff3b8), hex(0xe9a52e)), INK, 4);
    c.stroke(svg("M -18 190 Q 0 197 18 190"), 0x9c5a1a, 3);
    c.fill(ell(0, 199, 3.5f, 3.5f), INK); c.stroke(svg("M 0 200 L 0 208"), INK, 2.5f);
    c.fill(ell(-7, 181, 5, 3.5f), hex(0xffffff, .9f));

    // face
    Path face = svg("M -95 -30 C -99 14 -96 46 -76 72 C -56 96 -22 117 0 118 C 22 117 56 96 76 72 C 96 46 99 14 95 -30 C 94 -116 -94 -116 -95 -30 Z");
    c.shape(face, lin({0, 0}, {0, 120}, 0xffeee3, skin), INK, 5);
    c.clip(face);
    c.fill(svg("M -110 -110 L 110 -110 L 110 -12 Q 90 14 66 8 Q 44 -26 24 14 Q 6 -28 -14 10 Q -34 -26 -58 8 Q -84 12 -110 40 Z"), hex(0xefa79c, .55f), 3);
    c.fill(ell(-62, 66, 24, 13), hex(0xff7f8e, .5f), 9);
    c.fill(ell(62, 66, 24, 13), hex(0xff7f8e, .5f), 9);
    c.unclip();
    for (int s = -1; s <= 1; s += 2) for (int i = 0; i < 3; i++)
        c.stroke(Path{{{s * 62 - 9.f + i * 9, 70}, {s * 62 - 4.f + i * 9, 61}}}, hex(0xe8566e, .75f), 2.4f);

    // eyes
    for (int s = -1; s <= 1; s += 2) {
        c.push(); c.move(s * 47, 28);
        if (shut && expr != 1) { c.push(); c.scale(s, 1); c.stroke(svg("M -28 10 C -16 24 14 24 32 6"), INK, 9, 1); c.stroke(svg("M 24 14 L 38 16 M 28 8 L 42 6"), INK, 4, 2); c.pop(); c.pop(); continue; }
        if (expr == 1) {
            c.push(); c.scale(s, 1);
            c.stroke(svg("M -30 12 C -18 -20 16 -22 33 8"), INK, 10, 1); c.stroke(svg("M 26 -2 L 40 -8 M 30 4 L 43 2"), INK, 4, 2);
            c.pop(); c.pop();
            continue;
        }
        c.push(); c.scale(s, 1);
        Path wh = svg("M -27 -2 C -22 -30 14 -34 28 -10 C 31 12 20 31 2 32 C -14 32 -26 18 -27 -2 Z");
        c.fill(wh, lin({0, -28}, {0, 10}, 0xd9cfe6, 0xffffff));
        c.clip(wh); c.pop();
        c.push(); if (expr == 3) c.scale(.78f, .8f);
        c.fill(ell(0, 2, 21, 29), hex(L.eyeLo));
        c.fill(ell(0, 3, 18.5f, 26), lin({0, -24}, {0, 28}, L.eyeLo, L.eye));
        c.fill(ell(0, 17, 14, 12), alpha(mix(hex(L.eye), hex(0xffffff), .65f), .6f), 4);
        c.fill(ell(0, 1, 7, 13.5f), hex(0x1b1838));
        c.pop();
        if (expr == 2) { c.fill(ell(0, 26, 15, 7), hex(0xffffff, .7f), 3); }
        c.fill(svg("M -30 -40 L 30 -40 L 30 -12 Q 0 -24 -30 -10 Z"), hex(0x1b1838, .45f), 2);
        c.fill(ell(-8, -9, 7.5f, 9), hex(0xffffff));
        c.fill(ell(8, 14, 4.2f, 5), hex(0xffffff, .95f));
        c.fill(ell(-7, 19, 2.4f, 2.4f), hex(0xffffff, .8f));
        c.unclip();
        c.push(); c.scale(s, 1);
        c.fill(svg("M -31 3 C -29 -30 10 -42 31 -17 L 43 -25 C 41 -16 38 -11 34 -7 L 43 -7 C 38 0 33 4 28 6 C 28 -8 20 -22 4 -23 C -12 -25 -24 -14 -31 3 Z"), INK);
        c.stroke(svg("M 24 24 C 16 34 4 37 -8 33"), hex(0xa8566e), 2.4f, 1);
        c.stroke(svg("M -20 -36 C -8 -46 14 -46 28 -34"), hex(0xb0607a, .9f), 2.6f, 1);
        c.pop(); c.pop();
    }
    // nose, mouth, fang
    c.stroke(svg("M -2 61 L 2 63"), hex(0xd07a78), 3);
    if (talk && expr != 1) { c.shape(ell(0, expr == 2 ? 88.f : 84.f, expr == 4 ? 14.f : 10.f, 10), 0x9c2c48, INK, 4); c.fill(ell(0, 91, 6, 3.5f), 0xff8c98); }
    else if (expr == 0 && !paw) c.stroke(svg("M -15 78 Q -7 88 0 79 Q 7 88 15 78"), INK, 4, 0);
    else if (expr == 2) c.stroke(svg("M -13 88 Q 0 76 13 88"), INK, 4.5f, 1);
    else if (expr == 3) { c.shape(ell(0, 86, 8, 11), 0x9c2c48, INK, 4); c.fill(ell(0, 92, 5, 4), 0xff8c98); }
    else if (expr == 4) c.stroke(svg("M -14 84 Q 2 78 16 82"), INK, 4.5f, 1);
    else {
        Path mouth = svg("M -20 77 Q -10 83 0 77 Q 10 83 20 77 C 17 99 6 104 0 104 C -6 104 -17 99 -20 77 Z");
        c.fill(mouth, 0x9c2c48);
        c.clip(mouth); c.fill(ell(0, 102, 13, 10), 0xff8c98); c.fill(svg("M 7 76 L 16 76 L 12 88 Z"), 0xffffff); c.unclip();
        c.stroke(svg("M -24 75 Q -10 84 0 77 Q 10 84 24 75"), INK, 3.6f);
    }

    // side locks
    for (int s = -1; s <= 1; s += 2) {
        c.push(); c.scale(s, L.style == 2 ? .74f : 1);
        Path lk = svg("M 92 -70 C 122 -30 120 40 112 90 C 106 130 110 160 92 192 C 88 170 84 160 80 146 C 84 100 92 60 82 20 C 78 0 78 -30 80 -60 Z");
        c.shape(lk, lin({0, -40}, {0, 190}, L.hair, L.hairLo), INK, 4.5f);
        c.stroke(svg("M 102 -20 C 106 40 98 90 96 160"), hex(L.hairLo), 4, 1);
        c.stroke(svg("M 110 -10 C 112 30 108 60 105 90"), hex(L.hairHi, .8f), 5, 1);
        c.pop();
    }
    // ears, tucked behind the bangs
    for (int s = -1; s <= 1; s += 2) {
        c.push(); c.scale(s, 1);
        Path er = svg("M 4 -120 C 26 -158 62 -190 104 -204 C 122 -168 126 -120 112 -50 L 60 -60 Z");
        c.shape(er, lin({60, -200}, {80, -70}, L.hair, L.hairLo), INK, 5);
        Path in = svg("M 36 -118 C 52 -150 74 -170 97 -181 C 109 -150 110 -110 100 -70 L 60 -70 Z");
        c.fill(in, lin({0, -185}, {0, -90}, 0xff93ae, 0xffd5d6));
        c.clip(in);
        c.stroke(svg("M 104 -190 C 118 -150 116 -110 104 -60"), hex(0xd9607f, .5f), 12);
        c.unclip();
        for (int i = 0; i < 5; i++) { c.push(); c.move(44 + i * 12, -112 + i * 9); c.rot(-.1f + i * .1f);
            c.fill(svg("M -10 40 C -11 6 -4 -16 3 -34 C 9 -16 13 6 11 40 Z"), hex(i % 2 ? 0xffe9ea : 0xfff8f6)); c.pop(); }
        c.pop();
    }
    // bangs
    Path bang = svg("M -116 44 C -132 -80 -78 -142 0 -142 C 78 -142 132 -80 116 44 Q 108 10 90 -30 Q 90 -8 72 8 Q 72 -22 54 -48 "
                    "Q 50 -10 25 13 Q 27 -20 12 -52 Q 6 -14 -17 8 Q -14 -22 -30 -50 Q -38 -12 -64 6 Q -60 -16 -84 -40 Q -104 -10 -116 44 Z");
    c.shape(bang, lin({0, -140}, {0, 20}, hex(L.hair), mix(hex(L.hair), hex(L.hairLo), .35f)), INK, 4.5f);
    c.clip(bang);
    const char* lines[] = {"M 0 -140 C 40 -120 60 -80 54 -46", "M 0 -140 C 16 -110 18 -80 12 -48", "M 0 -140 C -20 -110 -34 -80 -30 -46",
                           "M 0 -140 C -50 -120 -82 -80 -84 -38", "M 0 -140 C 60 -126 92 -80 90 -28"};
    for (auto l : lines) c.stroke(svg(l), hex(L.hairLo), 5, 1);
    c.fill(svg("M -112 -52 Q -96 -84 -82 -92 L -76 -72 L -64 -100 L -52 -80 L -40 -108 L -24 -84 L -10 -111 L 6 -86 L 22 -110 L 34 -84 L 48 -106 L 58 -78 L 72 -98 L 80 -72 Q 96 -84 112 -52 "
               "Q 88 -92 60 -108 Q 0 -134 -60 -108 Q -88 -92 -112 -52 Z"), hex(L.hairHi, .85f), 1);
    c.fill(svg("M 116 44 Q 108 10 90 -30 Q 100 -60 88 -90 L 130 -90 L 130 44 Z"), hex(L.hairLo, .45f), 5);
    c.unclip();
    // ahoge
    c.shape(svg("M -8 -138 C -14 -176 14 -190 36 -176 C 18 -176 6 -162 10 -138 Z"), L.hair, INK, 4);
    // brows sit over the hair, slightly see-through, so moods always read
    for (int s = -1; s <= 1; s += 2) {
        c.push(); c.move(s * 47, -30); c.scale(s, 1);
        c.rot(expr == 4 ? .32f : expr == 2 ? -.36f : 0); c.move(0, expr == 4 ? 8 : expr == 3 ? -9 : 0);
        c.stroke(svg("M -20 3 C -6 -8 14 -8 28 2"), hex(INK, .62f), 5.5f, 1);
        c.pop();
    }
    if (expr == 3) for (int i = 0; i < 3; i++) c.stroke(Path{{{118.f + i * 9, -108.f + i * 22}, {142.f + i * 10, -124.f + i * 27}}}, 0xffffff, 6, 1);
    auto bloom = [&](float x, float y, uint32_t col, float k) {
        c.push(); c.move(x, y); c.scale(k, k);
        for (int i = 0; i < 5; i++) { c.push(); c.rot(i * 1.2566f); c.shape(ell(0, -13, 9, 11), 0xffffff, INK, 3); c.pop(); }
        for (int i = 0; i < 5; i++) { c.push(); c.rot(i * 1.2566f); c.fill(ell(0, -13, 9, 11), lin({0, -24}, {0, 0}, hex(0xffffff), hex(col))); c.pop(); }
        c.fill(ell(0, 0, 6.5f, 6.5f), 0xffc94a);
        c.pop();
    };
    if (L.extra == 0) bloom(-82, -62, 0xffd0dc, 1);
    if (L.extra == 1) { bloom(-100, -72, 0xff8fae, 1.25f); bloom(100, -72, 0xff8fae, 1.25f); }
    if (L.extra == 2) {
        for (int s = -1; s <= 1; s += 2) { c.fill(ell(s * 47, 30, 37, 35), hex(0xffffff, .13f)); c.outline(ell(s * 47, 30, 37, 35), 0x8a3f3a, 5); c.stroke(Path{{{s * 84.f, 24}, {s * 100.f, 16}}}, 0x8a3f3a, 5); }
        c.stroke(svg("M -10 28 Q 0 22 10 28"), 0x8a3f3a, 5);
    }
    if (L.extra == 3) {
        Path cone = svg("M -84 -112 C -66 -170 -40 -218 30 -250 C 60 -256 84 -240 92 -220 C 66 -226 50 -214 58 -186 C 66 -160 76 -136 84 -112 Z");
        c.shape(cone, lin({-60, 0}, {80, 0}, L.cloth, L.clothLo), INK, 5);
        c.clip(cone); c.stroke(svg("M -90 -134 Q 0 -110 90 -134"), L.trim, 20); c.unclip();
        Path brim = svg("M -168 -92 C -120 -132 120 -132 168 -92 C 120 -66 -120 -66 -168 -92 Z");
        c.shape(brim, lin({0, -126}, {0, -70}, L.cloth, L.clothLo), INK, 5);
        c.stroke(svg("M -140 -96 C -90 -118 60 -120 130 -100"), hex(0xffffff, .22f), 6, 1);
        star(c, 0, -126, 22, hex(0xffe27a)); star(c, 48, -186, 10, hex(0xffe27a));
    }
    if (L.extra == 4) {
        c.stroke(svg("M -112 -64 Q 0 -104 112 -64"), INK, 26); c.stroke(svg("M -112 -64 Q 0 -104 112 -64"), 0xd8344f, 18);
        c.shape(ell(0, -84, 13, 13), 0xffd873, INK, 4);
    }
    if (L.extra == 5) { c.shape(svg("M 60 -70 L 104 -44 L 98 -34 L 54 -60 Z"), 0xffffff, INK, 3); c.shape(svg("M 96 -72 L 106 -64 L 64 -32 L 56 -42 Z"), 0xffffff, INK, 3); }
    if (L.extra == 6) {
        c.shape(svg("M -84 -84 C -108 -60 -100 -28 -72 -26 C -88 -40 -90 -64 -72 -82 Z"), 0xc9b4ff, INK, 4);
    }
    if (L.extra == 7) {
        c.stroke(svg("M -96 -96 Q 0 -140 96 -96"), INK, 13); c.stroke(svg("M -96 -96 Q 0 -140 96 -96"), 0xffd873, 7);
        c.shape(svg("M 8 -152 C -22 -146 -22 -106 8 -100 C -8 -110 -8 -142 8 -152 Z"), 0xfff0a8, INK, 4);
    }

    if (!paw) return;
    // raised paw glove
    Path arm = svg("M 158 420 C 196 380 208 320 204 262 L 146 262 C 146 300 128 330 108 360 Z");
    c.shape(arm, lin({110, 0}, {210, 0}, 0xffffff, 0xdccbe2), INK, 5);
    c.push(); c.move(176, 214); c.rot(.16f);
    Path glove = svg("M -46 14 C -56 -14 -50 -40 -36 -46 C -28 -62 -8 -66 0 -56 C 10 -68 32 -62 36 -46 C 52 -38 56 -12 46 14 C 40 44 -40 44 -46 14 Z");
    c.shape(glove, lin({0, -60}, {0, 40}, 0xffffff, L.hair), INK, 5);
    Path pad = svg("M 0 -14 C 12 -14 26 4 22 14 C 16 24 6 16 0 16 C -6 16 -16 24 -22 14 C -26 4 -12 -14 0 -14 Z");
    c.fill(pad, 0xff8fa8); c.fill(ell(-7, -4, 5, 3), hex(0xffffff, .5f));
    c.fill(ell(-31, -16, 7, 9), 0xff8fa8); c.fill(ell(-12, -34, 7.5f, 9.5f), 0xff8fa8);
    c.fill(ell(13, -34, 7.5f, 9.5f), 0xff8fa8); c.fill(ell(32, -16, 7, 9), 0xff8fa8);
    Path cuff = rrect(-46, 32, 90, 26, 13);
    c.shape(cuff, lin({0, 32}, {0, 58}, 0xffffff, 0xe6d3e6), INK, 5);
    c.pop();
}

// ------------------------------------------------------------------- chibi
// Origin between the feet, about 100 tall. dir: 0 front, 1 back, 2 right, 3 left.
struct Pose {
    int dir = 0;
    float walk = 0;      // step phase, 0 stands still
    float sway = 0;      // hair and tail, -1 to 1
    float lean = 0;      // body tilt
    float stretch = 0;   // tall (+) or flat (-)
    int eyes = 0;        // 0 open, 1 closed, 2 happy, 3 hurt
    int arm = 0;         // 0 hanging, 1 bell pulled back, 2 mid swing, 3 follow through, 4 both up, 5 rod
};
inline void chibi(Canvas& c, const Look& L, const Pose& P) {
    int dir = P.dir;
    const float walk = P.walk;
    const bool blink = P.eyes == 1, swing = P.arm >= 1 && P.arm <= 3;
    c.push();
    c.fill(ell(0, 0, 24, 6), hex(0x060410, .36f));
    if (dir == 3) { c.scale(-1, 1); dir = 2; }
    c.rot(P.lean); c.scale(1 - P.stretch * .6f, 1 + P.stretch);
    auto shear = [&](float k, float pivot) { c.move(0, pivot); c.m = c.m * Mat{1, 0, -k, 1, 0, 0}; c.move(0, -pivot); };
    float sw = std::sin(walk), bob = std::fabs(std::cos(walk)) * (walk != 0 ? 2.f : 0);
    const float O = 4;
    Paint hg = lin({0, -92}, {0, -30}, hex(L.hair), mix(hex(L.hair), hex(L.hairLo), .5f));
    auto tail = [&] {
        Path t = svg(dir == 2 ? "M -10 -18 C -30 -14 -38 -30 -32 -42 C -30 -48 -34 -52 -38 -50" : "M 8 -16 C 30 -10 38 -26 32 -38 C 29 -46 34 -50 38 -48");
        c.push(); c.move(0, -17); c.rot(P.sway * .22f); c.move(0, 17);
        c.stroke(t, INK, 11); c.stroke(t, hex(L.hair), 7); c.pop();
    };
    // legs
    for (int s = -1; s <= 1; s += 2) {
        c.push();
        if (dir == 2) { c.move(s * 3.f, -12); c.rot(-sw * s * .55f); }
        else c.move(s * 7.f, -12 + std::max(0.f, sw * s) * -4);
        c.shape(rrect(-4.5f, -4, 9, 14, 4), 0xffe6d8, INK, O);
        c.fill(rrect(-4.5f, 1, 9, 5, 2), 0xffffff);
        c.fill(rrect(dir == 2 ? -4.5f : -5.f, 4, dir == 2 ? 12.f : 10.f, 8, 4), 0x7a4450);
        c.pop();
    }
    c.move(0, -bob);
    if (dir != 1) tail();
    // back hair
    Path bh;
    if (L.style == 0) bh = dir == 2 ? svg("M 6 -84 C -34 -92 -36 -56 -30 -40 C -30 -28 -36 -20 -40 -16 C -22 -12 -10 -20 -6 -34 Z")
                                    : svg("M 0 -88 C -34 -88 -32 -52 -30 -40 C -30 -28 -34 -22 -38 -16 C -28 -14 -22 -18 -20 -22 L 20 -22 C 22 -18 28 -14 38 -16 C 34 -22 30 -28 30 -40 C 32 -52 34 -88 0 -88 Z");
    if (L.style == 1) {
        Path t = svg("M 24 -70 C 44 -76 50 -52 44 -36 C 42 -26 44 -20 48 -14 C 34 -14 28 -26 28 -40 C 28 -50 24 -58 22 -62 Z");
        bh = dir == 2 ? svg("M -10 -74 C -36 -82 -46 -56 -40 -38 C -38 -28 -42 -20 -46 -16 C -30 -14 -22 -26 -22 -42 Z") : join(t, flipX(t));
    }
    if (L.style == 2) bh = dir == 2 ? svg("M 8 -86 C -32 -92 -34 -60 -30 -40 Q -18 -32 -4 -38 Z") : svg("M 0 -86 C -36 -88 -34 -54 -30 -38 Q 0 -30 30 -38 C 34 -54 36 -88 0 -86 Z");
    if (L.style == 3) bh = dir == 2 ? svg("M -8 -84 C -40 -96 -52 -64 -42 -44 C -38 -32 -42 -24 -46 -18 C -28 -20 -24 -36 -26 -50 Z")
                                    : svg("M -8 -84 C 20 -100 48 -84 42 -54 C 40 -40 44 -32 48 -26 C 32 -26 24 -40 26 -54 Z");
    auto backHair = [&] { c.push(); shear(P.sway * .16f, -70); c.outline(bh, INK, O); c.fill(bh, lin({0, -80}, {0, -16}, dir == 1 ? L.hair : L.hairLo, dir == 1 ? L.hairLo : L.hair)); c.pop(); };
    if (dir != 1) backHair();

    // dress, arms
    auto arm = [&](float x, float a) {
        c.push(); c.move(x, -36); c.rot(a);
        c.shape(rrect(-4.5f, -2, 9, 17, 4.5f), hex(L.cloth), INK, O);
        c.fill(ell(0, 14.5f, 4.2f, 4), 0xffe6d8); c.fill(rrect(-4.5f, 8, 9, 3, 1), hex(L.trim));
        c.pop();
    };
    if (dir == 2) arm(-1, sw * .8f);
    Path dr = dir == 2 ? svg("M -8 -42 C -12 -28 -16 -16 -17 -11 Q 0 -6 16 -11 C 14 -18 11 -30 8 -42 Z")
                       : svg("M -10 -42 C -13 -28 -19 -16 -20 -11 Q 0 -5 20 -11 C 19 -16 13 -28 10 -42 Z");
    c.shape(dr, lin({-12, 0}, {16, 0}, L.cloth, L.clothLo), INK, O);
    c.clip(dr);
    c.stroke(svg("M -24 -14.5 Q 0 -8.5 24 -14.5"), hex(L.trim), 2.6f);
    if (dir != 1) c.fill(svg("M -11 -44 L 11 -44 L 4 -33 L 0 -36 L -4 -33 Z"), 0xffffff);
    c.unclip();
    auto wand = [&] {
        c.stroke(svg("M 0 12 L 0 34"), INK, 6.5f); c.stroke(svg("M 0 12 L 0 34"), 0xf7e3b5, 3);
        c.shape(svg("M -8 42 C -8 30 8 30 8 42 L 10 47 L -10 47 Z"), 0xffd050, INK, 3); c.fill(ell(0, 49, 2.6f, 2.6f), INK);
    };
    if (swing) {
        static const float A[3][3] = {{1.5f, -.5f, -1.6f}, {-3.6f, -2.6f, -1.5f}, {-3.1f, -1.6f, -.5f}};  // front, back, side
        float a = A[dir][P.arm - 1], x = dir == 2 ? 3.f : 13.f;
        if (dir != 2) arm(-13, .5f);
        c.push(); c.move(x, -36); c.rot(a); wand(); c.pop();
        arm(x, a);
    } else if (P.arm == 4) { if (dir == 2) arm(1, -2.7f); else { arm(-13, 2.6f); arm(13, -2.6f); } }
    else if (P.arm == 5) { float a = dir == 2 ? -1.5f : dir == 1 ? -2.6f : -.6f, x = dir == 2 ? 3.f : 12.f; c.push(); c.move(x, -36); c.rot(a); c.stroke(svg("M 0 10 L -3 52"), INK, 6); c.stroke(svg("M 0 10 L -3 52"), 0xb88462, 2.6f); c.pop(); arm(x, a); if (dir != 2) arm(-12, .3f); }
    else if (dir == 2) arm(1, -sw * .8f);
    else { arm(-13, .35f + sw * .25f); arm(13, -.35f + sw * .25f); }
    if (dir != 1) {
        float x = dir == 2 ? 6 : 0;
        c.fill(svg("M 0 -35 C 4 -41 10 -40 10 -36 C 10 -31 4 -31 0 -35 C -4 -41 -10 -40 -10 -36 C -10 -31 -4 -31 0 -35 Z"), 0xf0506e);
        c.shape(ell(x * .3f, -34, 3, 3), 0xffd050, INK, 1.5f);
    } else tail();

    // ears
    auto ear = [&](float x, float s) {
        c.push(); c.move(x, -80); c.scale(s, 1);
        c.shape(svg("M -8 4 C -4 -10 4 -20 10 -24 C 15 -14 17 0 14 12 Z"), hex(L.hair), INK, O);
        if (dir != 1) c.fill(svg("M -1 0 C 1 -8 6 -14 9 -17 C 12 -9 13 0 11 6 Z"), 0xffa9ba);
        c.pop();
    };
    if (dir == 2) { ear(8, 1); }
    // head
    Path head = dir == 2 ? svg("M -22 -62 C -22 -90 24 -90 26 -62 C 27 -48 18 -37 4 -37 C -12 -37 -22 -46 -22 -62 Z")
                         : svg("M -27 -62 C -27 -90 27 -90 27 -62 C 27 -46 14 -36 0 -36 C -14 -36 -27 -46 -27 -62 Z");
    c.shape(head, 0xffe9dc, INK, O);
    auto eye = [&](float x, float rx) {
        if (blink) { c.stroke(Path{{{x - 5, -55}, {x, -52}, {x + 5, -55}}}, INK, 2.6f); return; }
        if (P.eyes == 2) { c.stroke(Path{{{x - 6, -52}, {x, -58}, {x + 6, -52}}}, INK, 3); return; }
        if (P.eyes == 3) { float s = x < 0 ? 1.f : -1.f; c.stroke(Path{{{x - 5 * s, -60}, {x + 4 * s, -55}, {x - 5 * s, -50}}}, INK, 3); return; }
        c.fill(ell(x, -55, rx + 1.2f, 8), INK);
        c.fill(ell(x, -54, rx, 6.6f), lin({0, -60}, {0, -48}, L.eyeLo, L.eye));
        c.fill(ell(x, -54.5f, rx * .4f, 3.2f), hex(0x1b1838));
        c.fill(ell(x - 1.6f, -57.5f, 1.9f, 2.3f), 0xffffff); c.fill(ell(x + 1.8f, -51, 1.1f, 1.2f), 0xffffff);
        c.stroke(Path{{{x - rx - 1.5f, -59}, {x, -63.5f}, {x + rx + 1.5f, -59}}}, INK, 2.4f);
    };
    if (dir == 0) {
        c.fill(ell(-18, -46, 5, 2.8f), hex(0xff7f90, .6f), 1); c.fill(ell(18, -46, 5, 2.8f), hex(0xff7f90, .6f), 1);
        eye(-11.5f, 4.8f); eye(11.5f, 4.8f);
        c.stroke(svg("M -4 -45 Q -2 -42.5 0 -45 Q 2 -42.5 4 -45"), INK, 1.7f);
        if (L.extra == 2) for (int s = -1; s <= 1; s += 2) { c.outline(ell(s * 11.5f, -54, 8.4f, 8), 0x8a3f3a, 1.8f); c.stroke(svg("M -3 -54 L 3 -54"), 0x8a3f3a, 1.8f); }
    }
    if (dir == 2) {
        c.fill(ell(11, -46, 4.5f, 2.6f), hex(0xff7f90, .6f), 1); eye(16, 3.9f);
        c.stroke(svg("M 19 -44.5 Q 21 -43 23 -45"), INK, 1.7f);
        if (L.extra == 2) { c.outline(ell(16, -54, 7, 8), 0x8a3f3a, 1.8f); c.stroke(svg("M 9 -55 L -2 -57"), 0x8a3f3a, 1.8f); }
    }
    // hair on top
    Path top;
    if (dir == 0) top = svg("M -30 -48 C -38 -101 38 -101 30 -48 Q 27 -56 24 -65 Q 22 -59 17 -57 Q 17 -65 12 -70 Q 9 -61 2 -57 Q 4 -66 -2 -70 Q -7 -61 -14 -57 Q -13 -64 -17 -69 Q -27 -60 -30 -48 Z");
    if (dir == 1) top = svg("M -30 -50 C -38 -101 38 -101 30 -50 Q 27 -40 22 -36 L 16 -40 L 9 -34 L 1 -39 L -7 -34 L -15 -40 L -22 -36 Q -27 -40 -30 -50 Z");
    if (dir == 2) top = svg("M 27 -58 C 34 -101 -30 -104 -28 -60 Q -28 -44 -18 -37 Q -4 -42 -3 -58 Q 1 -52 -1 -46 Q 6 -52 5 -66 Q 10 -59 16 -58 Q 14 -65 17 -70 Q 21 -62 27 -58 Z");
    if (dir == 2) ear(-12, 1);
    else { ear(16, 1); ear(-16, -1); }
    c.outline(top, INK, O);
    if (dir == 1) { backHair(); }
    c.fill(top, hg);
    c.clip(top);
    c.fill(svg("M -26 -68 L -20 -78 L -15 -72 L -9 -82 L -3 -74 L 4 -83 L 9 -74 L 16 -80 L 20 -71 L 26 -68 Q 18 -87 0 -87 Q -18 -87 -26 -68 Z"), hex(L.hairHi, .7f));
    c.unclip();
    if (dir == 1 && L.style == 0) for (int i = -2; i <= 2; i++) c.stroke(Path{{{i * 7.f, -70}, {i * 10.f, -46}, {i * 11.f, -24}}}, hex(L.hairLo, .7f), 2.2f, 1);

    if (L.extra == 3) {
        c.shape(ell(0, -80, 34, 8), lin({0, -86}, {0, -72}, L.cloth, L.clothLo), INK, O);
        c.shape(svg("M -20 -82 C -14 -100 -8 -116 14 -124 C 10 -112 16 -98 20 -82 Q 0 -74 -20 -82 Z"), lin({-14, 0}, {16, 0}, L.cloth, L.clothLo), INK, O);
        c.stroke(svg("M -18 -86 Q 0 -79 18 -86"), hex(L.trim), 4);
        star(c, 0, -84, 6, hex(0xffe27a));
    }
    if (L.extra == 1) for (int s = (dir == 2 ? 1 : -1); s <= 1; s += 2) {
        c.push(); c.move(dir == 2 ? -8 : s * 25, -72);
        for (int i = 0; i < 5; i++) { c.push(); c.rot(i * 1.2566f); c.fill(ell(0, -4, 3.6f, 4.2f), 0xff8fae); c.pop(); }
        c.fill(ell(0, 0, 2.6f, 2.6f), 0xfff0a0); c.pop();
    }
    if (L.extra == 7) { c.stroke(svg("M -27 -72 Q 0 -86 27 -72"), INK, 6); c.stroke(svg("M -27 -72 Q 0 -86 27 -72"), 0xffd873, 3); }
    if (L.extra == 4 && dir != 1) c.stroke(svg(dir == 2 ? "M -27 -70 Q 2 -78 27 -67" : "M -29 -68 Q 0 -78 29 -68"), 0xd8344f, 4.5f);
    c.pop();
}

// ------------------------------------------------------------------ scenery
// Leafy mass: ink rim, then many small clumps, lit from the upper left.
struct Puff { float x, y, r; };
inline void foliage(Canvas& c, const std::vector<Puff>& b, const uint32_t (&k)[5], int n = 70) {
    float top = 1e9, bot = -1e9, l = 1e9, r = -1e9;
    for (auto& q : b) { top = std::min(top, q.y - q.r); bot = std::max(bot, q.y + q.r); l = std::min(l, q.x - q.r); r = std::max(r, q.x + q.r); }
    std::vector<Puff> t;
    for (auto& q : b) for (int i = 0; i < 9; i++) t.push_back({q.x + q.r * .86f * std::cos(i * .7f), q.y + q.r * .82f * std::sin(i * .7f), 6});
    while ((int)t.size() < n + (int)b.size() * 9) { auto& q = b[(size_t)rnd(0, b.size() - .01f)]; float a = rnd(0, 6.28f), d = q.r * std::sqrt(rnd(0, .8f)); t.push_back({q.x + d * std::cos(a), q.y + d * std::sin(a) * .92f, rnd(5.5f, 9)}); }
    for (auto& q : b) c.fill(ell(q.x, q.y, q.r + 2, q.r * .94f + 2), INK);
    for (auto& q : t) c.fill(ell(q.x, q.y, q.r + 2.2f, q.r * .85f + 2.2f), INK);
    for (auto& q : b) c.fill(ell(q.x, q.y, q.r, q.r * .94f), k[0]);
    std::sort(t.begin(), t.end(), [](const Puff& a, const Puff& b) { return a.y < b.y; });
    for (auto& q : t) {
        float v = (bot - q.y) / (bot - top) * .72f + (r - q.x) / (r - l) * .38f + rnd(-.09f, .09f);
        int m = v > .86f ? 4 : v > .64f ? 3 : v > .42f ? 2 : v > .22f ? 1 : 0;
        c.fill(ell(q.x + 1, q.y + 2, q.r, q.r * .8f), k[std::max(0, m - 1)]);
        c.fill(ell(q.x - .5f, q.y - 1, q.r * .82f, q.r * .55f), k[m]);
    }
}
const uint32_t LEAF[5] = {0x1f4d47, 0x2f6e4c, 0x4c9150, 0x7fb552, 0xb9d567}, BLOOM[5] = {0x962f5e, 0xcf4b72, 0xef7a92, 0xffaeb5, 0xffdcd6}, NIGHT[5] = {0x1b2347, 0x2a3a6e, 0x3e5a99, 0x8a62cf, 0xb994ec}, AUTUMN[5] = {0x7a1f35, 0xb8323f, 0xe5574a, 0xf98a5e, 0xffd766};
inline void tree(Canvas& c, float x, float y, float s, int kind) {
    c.push(); c.move(x, y); c.scale(s, s);
    c.fill(ell(8, 0, 54, 15), hex(0x060410, .36f));
    c.shape(svg("M -13 2 C -7 -14 -8 -34 -14 -56 L 15 -56 C 9 -36 8 -16 17 2 Q 8 -2 4 4 Q -2 -2 -13 2 Z"), 0x613a3f, INK, 4);
    c.fill(svg("M -8 0 C -4 -14 -5 -34 -9 -56 L -1 -56 C -2 -36 -2 -16 0 0 Z"), 0x8a5a4a); c.fill(svg("M -7 -4 C -4 -14 -5 -24 -7 -40 L -4 -40 C -3 -24 -3 -14 -4 -4 Z"), 0xb88462);
    foliage(c, {{-36, -70, 27}, {36, -72, 27}, {-23, -102, 28}, {25, -104, 28}, {0, -84, 36}, {-2, -124, 25}}, kind == 1 ? BLOOM : kind == 2 ? AUTUMN : LEAF);
    c.pop();
}
inline void flower(Canvas& c, float x, float y, uint32_t k) {
    c.stroke(Path{{{x, y}, {x, y - 7}}}, 0x3f8a5c, 1.8f);
    for (int i = 0; i < 5; i++) c.fill(ell(x + 3 * std::cos(i * 1.2566f), y - 9 + 3 * std::sin(i * 1.2566f), 2.4f, 2.4f), hex(k));
    c.fill(ell(x, y - 9, 1.7f, 1.7f), 0xfff2a8);
}
inline void lantern(Canvas& c, float x, float y) {
    c.push(); c.move(x, y);
    c.fill(ell(2, 0, 12, 4), hex(0x1d2a4a, .3f), 2);
    c.shape(rrect(-3, -58, 6, 58, 3), 0x7a5058, INK, 3);
    c.shape(rrect(-11, -82, 22, 26, 7), rad({0, -69}, 16, hex(0xfffbd8), hex(0xffc35c)), INK, 3);
    c.shape(svg("M -15 -80 L -12 -94 L -5 -86 L 5 -86 L 12 -94 L 15 -80 Z"), 0x5a4478, INK, 3);
    c.fill(ell(0, -69, 44, 44), hex(0xffd98a, .35f), 14);
    c.pop();
}
inline void cottage(Canvas& c, float x, float y, float s, uint32_t roof, uint32_t roofLo) {
    c.push(); c.move(x, y); c.scale(s, s);
    c.fill(rrect(-96, -18, 214, 34, 16), hex(0x1d2a4a, .32f), 6);
    Path wall = rrect(-88, -88, 176, 90, 8);
    c.shape(wall, lin({0, -88}, {0, 0}, 0xe9cdb6, 0xfff1da), INK, 5);
    c.clip(wall);
    c.fill(rrect(-88, -12, 176, 16, 1), 0xb58a8a);
    for (int i = 0; i < 9; i++) c.fill(rrect(-86 + i * 20.f, -11, 17, 12, 4), hex(i % 2 ? 0xcfa7a0 : 0xc29893));
    for (float q : {-86.f, 78.f}) c.fill(rrect(q, -88, 9, 78, 2), 0x9a6152);
    c.fill(rrect(-88, -92, 176, 22, 1), hex(0x5a3050, .35f), 4);
    c.unclip();
    // round door with paw sign
    c.shape(svg("M -20 1 L -20 -36 C -20 -62 20 -62 20 -36 L 20 1 Z"), lin({-20, 0}, {20, 0}, 0xb8735a, 0x8a4c4a), INK, 4.5f);
    c.stroke(svg("M -7 -1 L -7 -52 M 7 -1 L 7 -52"), hex(0x6d3a40, .8f), 2);
    c.fill(ell(13, -24, 3, 3), 0xffd05a);
    for (int k = -1; k <= 1; k += 2) {
        c.push(); c.move(k * 53, -40);
        c.shape(rrect(-17, -18, 34, 34, 13), rad({0, 0}, 26, hex(0xfff3b0), hex(0xffb95e)), INK, 4.5f);
        c.stroke(svg("M 0 -17 L 0 15 M -16 -1 L 16 -1"), 0x8a4c4a, 3);
        c.shape(rrect(-21, 16, 42, 10, 4), 0x9a6152, INK, 3);
        for (int i = -1; i <= 1; i++) flower(c, i * 11.f, 18, i ? 0xff86a8 : 0xffffff);
        c.pop();
    }
    // cat head roof
    Path rf = svg("M -112 -74 C -108 -112 -98 -140 -84 -158 L -88 -214 C -66 -206 -48 -190 -38 -174 Q 0 -182 38 -174 C 48 -190 66 -206 88 -214 L 84 -158 C 98 -140 108 -112 112 -74 "
                  "Q 98 -62 84 -74 Q 70 -62 56 -74 Q 42 -62 28 -74 Q 14 -62 0 -74 Q -14 -62 -28 -74 Q -42 -62 -56 -74 Q -70 -62 -84 -74 Q -98 -62 -112 -74 Z");
    c.shape(rf, lin({0, -200}, {0, -70}, roof, roofLo), INK, 5.5f);
    c.clip(rf);
    for (int r = 0; r < 5; r++) for (int i = -7; i <= 7; i++)
        c.push(), c.move(i * 28 + (r % 2 ? 14 : 0), -92 - r * 20),
        c.stroke(svg("M -14 0 Q 0 13 14 0"), hex(0x43263f, .28f), 3), c.pop();
    c.fill(svg("M -110 -90 C -100 -140 -80 -166 -30 -172 C -70 -150 -84 -120 -88 -70 Z"), hex(0xffffff, .22f), 5);
    c.unclip();
    for (int k = -1; k <= 1; k += 2) { c.push(); c.scale(k, 1); c.fill(svg("M 80 -202 C 68 -196 60 -186 54 -176 L 77 -164 Z"), 0xffb6c4); c.pop(); }
    // sleepy face on the roof
    c.stroke(svg("M -46 -122 Q -36 -112 -26 -122 M 26 -122 Q 36 -112 46 -122 M -9 -110 Q -4.5 -104 0 -110 Q 4.5 -104 9 -110"), INK, 4.5f);
    c.fill(ell(-56, -108, 11, 6), hex(0xffffff, .3f), 2); c.fill(ell(56, -108, 11, 6), hex(0xffffff, .3f), 2);
    c.pop();
}
