// Enemies, bosses, pickups and map objects. Origin is on the ground, centre.
#pragma once
#include "art.h"

inline void shadow(Canvas& c, float rx, float ry) { c.fill(ell(0, 0, rx, ry), hex(0x2a1838, .28f), 2); }
// Simple cute face used by many creatures.
inline void face(Canvas& c, float x, float y, float s, int mood = 0) {
    c.push(); c.move(x, y); c.scale(s, s);
    for (int k = -1; k <= 1; k += 2) {
        c.fill(ell(k * 9, 0, 3.6f, 5), INK); c.fill(ell(k * 9 - 1.2f, -2, 1.5f, 1.8f), 0xffffff);
        c.fill(ell(k * 16, 6, 4, 2.4f), hex(0xff6f8a, .55f), 1);
        if (mood == 1) c.stroke(Path{{{k * 15.f, -10}, {k * 5.f, -6}}}, INK, 2.8f);
    }
    c.stroke(svg(mood == 1 ? "M -4 8 Q 0 4 4 8" : "M -5 5 Q -2.5 8.5 0 5 Q 2.5 8.5 5 5"), INK, 2.2f);
    c.pop();
}
inline void crystal(Canvas& c, float x, float y, float s, float a, uint32_t hi, uint32_t mid, uint32_t lo) {
    c.push(); c.move(x, y); c.rot(a); c.scale(s, s);
    Path p = svg("M -11 0 L -13 -40 L 0 -62 L 13 -40 L 11 0 Z");
    c.outline(p, INK, 5); c.fill(p, mid);
    c.fill(svg("M -11 0 L -13 -40 L -3 -44 L -3 0 Z"), hi); c.fill(svg("M 5 0 L 5 -44 L 13 -40 L 11 0 Z"), lo);
    c.fill(svg("M -13 -40 L 0 -62 L -3 -44 Z"), 0xffffff); c.fill(svg("M 13 -40 L 0 -62 L 5 -44 Z"), mid);
    c.pop();
}

// ---------------------------------------------------------------- enemies
inline void slime(Canvas& c, uint32_t hi, uint32_t mid, uint32_t lo, bool crown = false) {
    shadow(c, 30, 8);
    Path b = svg("M -30 -8 C -32 -34 -16 -48 0 -48 C 16 -48 32 -34 30 -8 C 28 2 -28 2 -30 -8 Z");
    c.shape(b, lin({0, -48}, {0, 0}, mid, lo), INK, 5);
    c.clip(b);
    c.fill(svg("M -34 -30 C -22 -26 -20 -36 -12 -32 C -6 -28 0 -36 6 -32 C 14 -26 20 -36 34 -30 L 34 -60 L -34 -60 Z"), hex(hi));
    c.fill(ell(0, 2, 26, 8), hex(0xffffff, .25f), 3);
    c.unclip();
    c.fill(ell(-13, -39, 6, 3.5f), hex(0xffffff, .85f));
    face(c, 0, -19, .95f);
    c.shape(ell(4, -52, 5.5f, 5.5f), 0xf0405e, INK, 3); c.stroke(svg("M 5 -57 Q 8 -64 14 -64"), 0x4d7a45, 3);
    if (crown) c.shape(svg("M -16 -47 L -19 -66 L -8 -56 L 0 -70 L 8 -56 L 19 -66 L 16 -47 Z"), lin({0, -70}, {0, -47}, 0xfff0a0, 0xf0a830), INK, 3);
}
inline void mushroom(Canvas& c) {
    shadow(c, 26, 7);
    c.shape(svg("M -15 -28 C -20 -10 -20 0 0 1 C 20 0 20 -10 15 -28 Z"), lin({0, -30}, {0, 0}, 0xfff6e8, 0xe8cdb8), INK, 5);
    face(c, 0, -14, .8f);
    Path cap = svg("M -36 -26 C -36 -54 -16 -64 0 -64 C 16 -64 36 -54 36 -26 Q 0 -14 -36 -26 Z");
    c.shape(cap, lin({0, -64}, {0, -22}, 0xb78af2, 0x7a4fc0), INK, 5);
    c.clip(cap);
    for (V p : {V{-18, -44}, V{8, -52}, V{22, -34}, V{-4, -30}, V{-32, -28}}) c.fill(ell(p.x, p.y, 7, 5.5f), hex(0xfff3ff, .9f));
    c.unclip();
}
inline void crab(Canvas& c, float claw = 0) {
    shadow(c, 36, 8);
    for (int s = -1; s <= 1; s += 2) {
        c.push(); c.scale(s, 1);
        for (int i = 0; i < 3; i++) { Path l{{{16.f + i * 4, -12}, {30.f + i * 5, -14.f + i * 4}, {34.f + i * 4, -2.f + i}}}; c.stroke(l, INK, 8); c.stroke(l, 0xe8604c, 4); }
        c.push(); c.move(32, -30 - claw * 12); c.rot(-.5f - claw * .5f);
        c.shape(svg("M -6 8 C -12 -10 -4 -24 8 -24 L 4 -10 L 16 -20 C 20 -6 12 8 -6 8 Z"), lin({0, -24}, {0, 8}, 0xff9a78, 0xe0503f), INK, 4.5f);
        c.pop();
        c.stroke(Path{{{9, -36}, {10, -48}}}, INK, 5);
        c.pop();
    }
    Path b = svg("M -30 -20 C -30 -42 30 -42 30 -20 C 28 -2 -28 -2 -30 -20 Z");
    c.shape(b, lin({0, -40}, {0, -4}, 0xff8a6c, 0xd8483e), INK, 5);
    c.fill(ell(-10, -32, 9, 3.5f), hex(0xffffff, .5f));
    for (int s = -1; s <= 1; s += 2) { c.shape(ell(s * 10, -51, 6.5f, 7), 0xffffff, INK, 3.5f); c.fill(ell(s * 10 + 1, -50, 3, 4), INK); }
    c.stroke(svg("M -5 -18 Q 0 -13 5 -18"), INK, 2.6f);
    c.fill(ell(-17, -19, 5, 3), hex(0xffd0c0, .7f)); c.fill(ell(17, -19, 5, 3), hex(0xffd0c0, .7f));
}
inline void jelly(Canvas& c) {
    shadow(c, 20, 6); c.move(0, -14);
    for (int i = -2; i <= 2; i++) { Path t = svg(i % 2 ? "M 0 0 C 8 10 -8 16 2 28" : "M 0 0 C -8 10 8 18 -2 32"); c.push(); c.move(i * 9.f, -22); c.stroke(t, INK, 7); c.stroke(t, 0xa8d8ff, 3.5f); c.pop(); }
    Path b = svg("M -28 -22 C -32 -60 32 -60 28 -22 Q 21 -14 14 -22 Q 7 -14 0 -22 Q -7 -14 -14 -22 Q -21 -14 -28 -22 Z");
    c.shape(b, lin({0, -54}, {0, -16}, 0xe0f4ff, 0x7fb8f5), INK, 5);
    c.fill(ell(-11, -43, 7, 4), hex(0xffffff, .9f));
    face(c, 0, -31, .85f);
}
inline void bat(Canvas& c, bool up) {
    for (int s = -1; s <= 1; s += 2) {
        c.push(); c.move(s * 12, -34); c.scale(s, up ? 1 : -.55f);
        c.shape(svg("M 0 0 C 8 -24 28 -30 42 -22 C 36 -14 38 -6 40 2 Q 32 -4 26 4 Q 20 -4 13 6 Q 8 2 0 8 Z"), lin({0, -28}, {0, 6}, 0x8a6ad0, 0x54398f), INK, 4.5f);
        c.pop();
        c.push(); c.scale(s, 1); c.shape(svg("M 3 -48 L 17 -66 L 19 -42 Z"), 0x6f51b5, INK, 4.5f); c.fill(svg("M 9 -50 L 15 -59 L 16 -46 Z"), 0xffa9ba); c.pop();
    }
    c.shape(ell(0, -34, 21, 19), lin({0, -52}, {0, -16}, 0x9a7ae0, 0x5f43a0), INK, 5);
    c.fill(ell(0, -26, 12, 9), hex(0xffffff, .22f), 2);
    face(c, 0, -36, .9f);
    c.fill(svg("M -4 -27 L -1 -27 L -2.5 -22 Z M 4 -27 L 1 -27 L 2.5 -22 Z"), 0xffffff);
}
inline void golem(Canvas& c) {
    shadow(c, 42, 11);
    for (int s = -1; s <= 1; s += 2) {
        c.shape(rrect(s * 16 - 11, -18, 22, 19, 7), 0x5f6a90, INK, 5);
        c.shape(rrect(s * 40 - 12, -52, 24, 36, 10), lin({0, -52}, {0, -16}, 0x98a5cf, 0x5f6a90), INK, 5);
    }
    crystal(c, -16, -72, .55f, -.4f, 0xc8fbff, 0x6fdcf5, 0x3a97d0); crystal(c, 16, -72, .55f, .4f, 0xffd8ff, 0xe48cf5, 0xa050c8); crystal(c, 0, -76, .7f, 0, 0xc8fbff, 0x6fdcf5, 0x3a97d0);
    Path b = svg("M -34 -30 L -36 -62 L -22 -80 L 22 -80 L 36 -62 L 34 -30 L 22 -12 L -22 -12 Z");
    c.shape(b, lin({0, -80}, {0, -12}, 0xa8b4dc, 0x67729c), INK, 5.5f);
    c.fill(svg("M -36 -62 L -22 -80 L 8 -80 L -18 -58 Z"), hex(0xffffff, .3f));
    c.stroke(svg("M 20 -30 L 12 -22 L 18 -16 M -28 -34 L -20 -28"), hex(INK, .5f), 3);
    face(c, 0, -46, 1.2f, 1);
}
inline void wisp(Canvas& c) {
    c.fill(ell(0, -32, 34, 34), hex(0xbdeaff, .35f), 9);
    Path b = svg("M 0 -8 C -26 -8 -28 -40 -14 -50 C -14 -42 -8 -40 -6 -44 C -8 -58 2 -66 8 -72 C 6 -60 26 -48 24 -28 C 22 -14 12 -8 0 -8 Z");
    c.shape(b, lin({0, -70}, {0, -8}, 0xf2fdff, 0x74c4f5), INK, 5);
    c.fill(ell(0, -24, 14, 11), hex(0xffffff, .6f), 3);
    face(c, 0, -28, .9f);
}
inline void penguin(Canvas& c) {
    shadow(c, 26, 7);
    for (int s = -1; s <= 1; s += 2) { c.shape(ell(s * 11, -2, 10, 5), 0xffa83e, INK, 4); c.push(); c.move(s * 25, -30); c.rot(-s * .4f); c.shape(ell(0, 4, 6, 15), 0x3f5790, INK, 4.5f); c.pop(); }
    c.shape(svg("M -26 -22 C -28 -52 -18 -66 0 -66 C 18 -66 28 -52 26 -22 C 24 0 -24 0 -26 -22 Z"), lin({0, -66}, {0, 0}, 0x6f8fd0, 0x3f5790), INK, 5);
    c.fill(svg("M -18 -20 C -20 -40 -18 -52 -8 -52 Q 0 -52 0 -46 Q 0 -52 8 -52 C 18 -52 20 -40 18 -20 C 16 -3 -16 -3 -18 -20 Z"), 0xffffff);
    face(c, 0, -40, .85f, 1);
    c.shape(svg("M -6 -37 L 6 -37 L 0 -28 Z"), 0xffa83e, INK, 2.5f);
    c.stroke(svg("M -22 -22 Q 0 -10 22 -22"), INK, 11); c.stroke(svg("M -22 -22 Q 0 -10 22 -22"), 0xe84a62, 7);
}
inline void shadowCat(Canvas& c) {
    shadow(c, 30, 7);
    Path t = svg("M -20 -14 C -44 -14 -46 -34 -36 -46"); c.stroke(t, INK, 13); c.stroke(t, 0x584490, 8);
    c.shape(svg("M -24 -2 C -30 -24 -14 -34 6 -32 C 24 -30 28 -14 24 -2 Z"), lin({0, -34}, {0, 0}, 0x6a54a8, 0x38285f), INK, 5);
    for (int x : {-16, -4, 10, 20}) c.shape(ell(x, -1, 5.5f, 4), 0x584490, INK, 3);
    c.push(); c.move(12, -36);
    for (int s = -1; s <= 1; s += 2) { c.push(); c.scale(s, 1); c.shape(svg("M 4 -14 L 17 -32 L 21 -6 Z"), 0x584490, INK, 4.5f); c.fill(svg("M 11 -16 L 16 -24 L 18 -10 Z"), 0xc88cff); c.pop(); }
    c.shape(ell(0, 0, 22, 18), lin({0, -18}, {0, 18}, 0x7a62bc, 0x45316f), INK, 5);
    for (int s = -1; s <= 1; s += 2) { c.fill(ell(s * 8, 0, 5, 6), 0xffe45c); c.fill(ell(s * 8, 0, 1.6f, 5), INK); c.stroke(Path{{{s * 14.f, -9}, {s * 3.f, -5}}}, INK, 3); }
    c.stroke(svg("M -4 8 Q -2 10 0 8 Q 2 10 4 8"), 0xe8d8ff, 2);
    c.pop();
}
inline void hushling(Canvas& c) {
    c.fill(ell(0, -30, 30, 34), hex(0xc8b8ff, .3f), 8);
    Path b = svg("M -24 -6 C -28 -64 28 -64 24 -6 Q 18 -14 12 -6 Q 6 4 0 -6 Q -6 -14 -12 -6 Q -18 4 -24 -6 Z");
    c.shape(b, lin({0, -54}, {0, 0}, 0xffffff, 0xb8a8e8), INK, 5);
    for (int s = -1; s <= 1; s += 2) { c.fill(ell(s * 9, -34, 4, 6), INK); c.fill(ell(s * 9 - 1, -36, 1.4f, 2), 0xffffff); }
    // a paw over the mouth: shhh
    c.shape(rrect(-4, -24, 8, 18, 4), 0xffffff, INK, 3.5f);
}

// ----------------------------------------------------------------- bosses
inline void bossPudding(Canvas& c) {
    shadow(c, 110, 24);
    c.shape(ell(0, -8, 116, 22), lin({0, -30}, {0, 14}, 0xffffff, 0xcfd6f2), INK, 6);
    Path b = svg("M -92 -14 C -96 -50 -76 -130 -62 -138 Q 0 -156 62 -138 C 76 -130 96 -50 92 -14 Q 0 14 -92 -14 Z");
    c.shape(b, lin({-80, 0}, {90, 0}, 0xffeaa0, 0xf5b84e), INK, 7);
    c.clip(b);
    c.fill(svg("M -110 -170 L 110 -170 L 90 -96 C 78 -78 66 -84 60 -100 C 52 -62 32 -64 26 -98 C 18 -80 2 -80 -6 -100 C -14 -54 -38 -56 -44 -98 C -54 -78 -70 -78 -90 -98 Z"), lin({0, -150}, {0, -60}, 0xb8642e, 0x7c3518));
    c.fill(ell(-40, -128, 28, 8), hex(0xffffff, .5f), 2); c.fill(ell(-70, -50, 9, 32), hex(0xffffff, .5f), 4);
    c.unclip();
    face(c, 0, -46, 2.6f, 1);
    c.shape(ell(0, -146, 34, 13), 0xffffff, INK, 5);
    c.push(); c.move(0, -100); c.scale(1.7f, 1.7f);
    c.shape(svg("M -20 -30 L -24 -56 L -10 -44 L 0 -62 L 10 -44 L 24 -56 L 20 -30 Q 0 -24 -20 -30 Z"), lin({0, -62}, {0, -28}, 0xfff3a8, 0xf0a42c), INK, 4);
    c.fill(ell(0, -36, 4, 4), 0xff4f78); c.fill(ell(-12, -37, 3, 3), 0x5ed0e8); c.fill(ell(12, -37, 3, 3), 0x5ed0e8);
    c.pop();
}
inline void bossCrab(Canvas& c, float claw) {
    c.push(); c.scale(2.7f, 2.7f); crab(c, claw); c.pop();
    c.push(); c.move(0, -112);
    c.shape(svg("M -58 -8 C -74 -34 -44 -58 0 -58 C 44 -58 74 -34 58 -8 Q 0 -26 -58 -8 Z"), lin({0, -58}, {0, -10}, 0x44609f, 0x26376b), INK, 6);
    c.shape(svg("M -56 -10 Q 0 -30 56 -10 Q 0 6 -56 -10 Z"), 0x1f2a50, INK, 5);
    c.stroke(svg("M -56 -16 Q 0 -36 56 -16"), 0xffd050, 6);
    c.shape(ell(0, -40, 13, 13), 0xffd050, INK, 4); c.fill(svg("M 0 -49 L 0 -32 M -7 -37 C -6 -28 6 -28 7 -37 L 0 -31 Z"), INK); c.stroke(svg("M 0 -47 L 0 -32 M -6 -37 Q 0 -28 6 -37"), INK, 2.5f);
    c.pop();
}
inline void bossMole(Canvas& c) {
    shadow(c, 84, 20);
    for (int s = -1; s <= 1; s += 2) {
        c.push(); c.scale(s, 1);
        c.shape(svg("M 60 -70 C 96 -76 112 -44 100 -20 C 88 -8 62 -20 56 -40 Z"), 0x8a6a74, INK, 6);
        for (int i = 0; i < 3; i++) { c.push(); c.move(80 + i * 11, -14 - i * 7); c.rot(-.3f * i); c.shape(svg("M -6 0 L 0 20 L 6 0 Z"), 0xfff1da, INK, 4); c.pop(); }
        c.pop();
    }
    Path b = svg("M -72 -10 C -84 -90 -56 -138 0 -138 C 56 -138 84 -90 72 -10 Q 0 14 -72 -10 Z");
    c.shape(b, lin({0, -138}, {0, 0}, 0xa88590, 0x6a4c5a), INK, 7);
    c.fill(ell(0, -34, 46, 34), 0xe8cdbc);
    c.fill(ell(-30, -112, 22, 10), hex(0xffffff, .25f), 3);
    crystal(c, -46, -106, .95f, -.7f, 0xffd8ff, 0xe48cf5, 0xa050c8); crystal(c, 46, -106, .95f, .7f, 0xffd8ff, 0xe48cf5, 0xa050c8);
    crystal(c, -20, -122, 1.1f, -.25f, 0xc8fbff, 0x6fdcf5, 0x3a97d0); crystal(c, 20, -122, 1.1f, .25f, 0xc8fbff, 0x6fdcf5, 0x3a97d0);
    for (int s = -1; s <= 1; s += 2) { c.shape(ell(s * 26, -86, 23, 21), rad({s * 26.f - 6, -92}, 30, hex(0xd8fff8), hex(0x3c9fa8)), 0x4a3038, 8); c.stroke(Path{{{s * 34.f, -98}, {s * 22.f, -76}}}, hex(0xffffff, .8f), 6); }
    c.stroke(svg("M -72 -90 L -49 -88 M 72 -90 L 49 -88"), 0x4a3038, 8);
    c.shape(ell(0, -60, 15, 11), 0xff8fa8, INK, 5); c.fill(ell(-4, -64, 5, 3), hex(0xffffff, .8f));
    c.stroke(svg("M -14 -40 Q 0 -30 14 -40"), INK, 4.5f);
    c.shape(rrect(-8, -37, 8, 11, 2), 0xffffff, INK, 3); c.shape(rrect(0, -37, 8, 11, 2), 0xffffff, INK, 3);
}
inline void bossOwl(Canvas& c, bool up) {
    for (int s = -1; s <= 1; s += 2) {
        c.push(); c.move(s * 54, -90); c.scale(s, up ? 1.f : -.45f);
        c.shape(svg("M -10 20 C 0 -40 50 -84 112 -78 C 102 -66 108 -56 116 -48 C 100 -46 100 -34 104 -24 C 88 -26 84 -14 84 -4 C 70 -8 62 4 60 16 C 40 10 20 30 -10 40 Z"), lin({0, -80}, {0, 40}, 0xffffff, 0xa6b8ea), INK, 6);
        c.stroke(svg("M 20 0 C 40 -30 70 -50 96 -54 M 30 10 C 50 -10 66 -22 84 -26"), hex(0x7f92cc, .8f), 5, 1);
        c.pop();
        c.push(); c.scale(s, 1); c.shape(svg("M 24 -150 C 40 -170 58 -186 76 -186 C 72 -160 68 -146 60 -130 Z"), 0xd4def8, INK, 5.5f); c.pop();
        c.shape(ell(s * 22, -6, 15, 8), 0xffb14a, INK, 5);
    }
    Path b = svg("M 0 -162 C 56 -162 78 -124 70 -76 C 70 -26 40 -4 0 -4 C -40 -4 -70 -26 -70 -76 C -78 -124 -56 -162 0 -162 Z");
    c.shape(b, lin({0, -160}, {0, 0}, 0xffffff, 0xc4d2f6), INK, 7);
    c.clip(b);
    for (int r = 0; r < 4; r++) for (int i = -3; i <= 3; i++) { c.push(); c.move(i * 22.f + (r % 2) * 11, -58 + r * 15.f); c.stroke(svg("M -9 0 Q 0 11 9 0"), 0x8ea2d8, 4); c.pop(); }
    c.unclip();
    for (int s = -1; s <= 1; s += 2) {
        c.shape(ell(s * 28, -108, 29, 30), 0xeaf1ff, 0x8ea2d8, 5);
        c.fill(ell(s * 26, -106, 18, 20), INK); c.fill(ell(s * 26, -105, 14, 16), lin({0, -122}, {0, -88}, 0xc46a10, 0xffd84a)); c.fill(ell(s * 26, -106, 7, 9), INK);
        c.fill(ell(s * 26 - 6, -113, 5, 6), 0xffffff);
        c.stroke(Path{{{s * 52.f, -142}, {s * 14.f, -128}}}, INK, 7);
    }
    c.shape(svg("M -11 -100 L 11 -100 L 0 -78 Z"), 0xffa83e, INK, 4.5f);
    c.stroke(svg("M -60 -66 Q 0 -44 60 -66"), INK, 26); c.stroke(svg("M -60 -66 Q 0 -44 60 -66"), 0x6a7fe0, 18);
    c.shape(svg("M 34 -62 L 60 -24 L 40 -18 L 22 -54 Z"), 0x6a7fe0, INK, 5);
    for (int i = 0; i < 3; i++) star(c, -36 + i * 34, -58 + (i % 2) * 4, 7, hex(0xffffff));
}

// ------------------------------------------------------------ map objects
inline void palm(Canvas& c) {
    c.fill(ell(8, 0, 50, 13), hex(0x1d2a4a, .28f), 5);
    c.shape(svg("M -10 0 C -4 -40 -14 -70 2 -108 L 16 -104 C 4 -70 8 -36 12 0 Z"), lin({-10, 0}, {14, 0}, 0xd8a070, 0x9a6448), INK, 4.5f);
    for (int i = 0; i < 5; i++) c.stroke(Path{{{-8.f + i * .6f, -14.f - i * 18}, {9, -18.f - i * 18}}}, hex(0x6d3f42, .6f), 3);
    float a[] = {-2.9f, -.25f, -2.4f, -.75f, -1.57f};
    for (int i = 0; i < 5; i++) { c.push(); c.move(8, -106); c.rot(a[i] + 1.57f); if (i % 2) c.scale(-1, 1);
        c.shape(svg("M 0 6 C -26 -10 -34 -44 -16 -72 C -8 -58 2 -50 6 -34 C 12 -20 10 0 0 6 Z"), lin({0, -72}, {0, 0}, 0x8fdc7e, 0x3f9a68), INK, 4.5f);
        c.stroke(svg("M -1 0 C -14 -18 -20 -40 -15 -64"), hex(0x2f7a58, .8f), 3, 1); c.pop(); }
    c.shape(ell(0, -100, 8, 8), 0xa4694f, INK, 4); c.shape(ell(15, -98, 8, 8), 0xa4694f, INK, 4);
}
inline void rock(Canvas& c, uint32_t hi, uint32_t lo, bool snow = false) {
    c.fill(ell(4, 0, 42, 11), hex(0x1d2a4a, .3f), 4);
    Path p = svg("M -38 -4 C -44 -30 -26 -56 -4 -58 C 20 -60 40 -34 38 -6 Q 0 8 -38 -4 Z");
    c.shape(p, lin({-20, -58}, {20, 0}, hi, lo), INK, 5);
    c.clip(p);
    c.fill(svg("M -40 -20 C -36 -50 -14 -62 4 -58 C -14 -46 -22 -30 -20 -6 Z"), hex(0xffffff, .28f));
    if (snow) c.fill(svg("M -50 -70 L 50 -70 L 40 -34 C 30 -26 24 -40 14 -34 C 4 -24 -4 -42 -14 -34 C -24 -26 -30 -36 -42 -28 Z"), 0xffffff);
    c.unclip();
    c.stroke(svg("M 12 -24 L 20 -16 L 16 -8"), hex(INK, .45f), 3);
}
inline void crystalRock(Canvas& c, bool pink) {
    c.fill(ell(4, 0, 42, 11), hex(0x0a0620, .45f), 4);
    uint32_t a = pink ? 0xffd8ff : 0xc8fbff, b = pink ? 0xe48cf5 : 0x6fdcf5, d = pink ? 0xa050c8 : 0x3a97d0;
    c.fill(ell(0, -44, 50, 46), hex(b, .25f), 14);
    crystal(c, -20, -12, .95f, -.35f, a, b, d); crystal(c, 20, -12, .85f, .4f, a, b, d); crystal(c, 0, -12, 1.35f, 0, a, b, d);
    Path p = svg("M -38 -2 C -40 -18 -28 -24 -14 -22 Q 0 -30 14 -22 C 30 -24 40 -16 38 -2 Q 0 8 -38 -2 Z");
    c.shape(p, lin({0, -26}, {0, 4}, 0x7c74a8, 0x4a4272), INK, 5);
}
inline void caveRock(Canvas& c) {
    c.fill(ell(4, 0, 44, 11), hex(0x0a0620, .45f), 4);
    Path p = svg("M -40 0 L -42 -40 L -26 -78 L -4 -98 L 20 -84 L 38 -46 L 40 0 Q 0 10 -40 0 Z");
    c.shape(p, lin({0, -96}, {0, 0}, 0x8a80b4, 0x463e6c), INK, 5);
    c.fill(svg("M -26 -78 L -4 -98 L 2 -60 L -14 -30 L -34 -36 Z"), hex(0xffffff, .16f));
    c.fill(svg("M 20 -84 L 38 -46 L 40 0 L 18 0 L 12 -40 Z"), hex(0x1c1440, .3f));
    c.stroke(svg("M -14 -28 L -6 -14 M 14 -56 L 20 -44"), hex(INK, .5f), 3);
}
inline void pine(Canvas& c) {
    c.fill(ell(6, 0, 46, 13), hex(0x2a3a6a, .28f), 5);
    c.shape(rrect(-9, -26, 18, 28, 4), 0x8a5a4c, INK, 4.5f);
    for (int i = 0; i < 3; i++) {
        c.push(); c.move(0, -22 - i * 34.f); float k = 1 - i * .2f; c.scale(k, k);
        Path p = svg("M 0 -62 C 14 -36 32 -16 50 -2 Q 36 8 24 0 Q 12 10 0 2 Q -12 10 -24 0 Q -36 8 -50 -2 C -32 -16 -14 -36 0 -62 Z");
        c.shape(p, lin({0, -60}, {0, 4}, 0x5fa89c, 0x2f6f78), INK, 5);
        c.fill(svg("M 0 -58 C 12 -36 26 -20 38 -12 C 28 -10 24 -18 16 -14 C 8 -8 2 -20 -8 -14 C -16 -8 -24 -14 -36 -12 C -24 -22 -12 -36 0 -58 Z"), 0xffffff);
        c.pop();
    }
}
inline void pillar(Canvas& c) {
    c.fill(ell(4, 0, 38, 11), hex(0x0a0620, .5f), 4);
    c.shape(rrect(-30, -16, 60, 18, 6), 0x59508c, INK, 5);
    Path b = rrect(-22, -110, 44, 98, 5);
    c.shape(b, lin({-22, 0}, {22, 0}, 0x8a80c4, 0x4c437c), INK, 5);
    for (float x : {-11.f, 0.f, 11.f}) c.stroke(Path{{{x, -100}, {x, -20}}}, hex(0x2c2456, .5f), 3.5f);
    c.shape(rrect(-30, -126, 60, 20, 6), lin({0, -126}, {0, -106}, 0xa89ee0, 0x655aa0), INK, 5);
    c.fill(svg("M 5 -82 C -14 -78 -14 -54 5 -50 C -5 -58 -5 -74 5 -82 Z"), 0xffe9a0);
}
inline void darkTree(Canvas& c) {
    c.fill(ell(6, 0, 46, 13), hex(0x0a0620, .45f), 5);
    c.shape(svg("M -10 0 C -4 -24 -14 -40 -24 -58 L -14 -62 C -8 -50 -2 -46 2 -44 C 4 -56 14 -66 24 -70 L 30 -62 C 18 -52 12 -30 14 0 Z"), 0x4a3c74, INK, 4.5f);
    float bx[] = {-30, 30, 0, -4}, by[] = {-72, -82, -92, -112}, br[] = {26, 27, 32, 24};
    for (int i = 0; i < 4; i++) c.fill(ell(bx[i], by[i], br[i] + 3, br[i] * .9f + 3), INK);
    for (int i = 0; i < 4; i++) c.fill(ell(bx[i], by[i], br[i], br[i] * .9f), 0x4f4a9a);
    for (int i = 0; i < 4; i++) c.fill(ell(bx[i] - 4, by[i] - 6, br[i] * .75f, br[i] * .62f), 0x7468c8);
    for (int i = 0; i < 4; i++) c.fill(ell(bx[i] - 7, by[i] - 10, br[i] * .4f, br[i] * .3f), 0xa99cf0);
    for (V p : {V{-20, -60}, V{20, -70}, V{4, -100}, V{38, -92}, V{-34, -82}}) star(c, p.x, p.y, 6, hex(0xfff0b0));
}
inline void bellTower(Canvas& c) {
    c.fill(rrect(-104, -22, 226, 40, 18), hex(0x1d2a4a, .32f), 6);
    c.shape(rrect(-96, -26, 192, 30, 8), lin({0, -26}, {0, 4}, 0xe8dcf4, 0xb0a0cc), INK, 5);
    c.shape(rrect(-80, -44, 160, 22, 7), 0xd4c6e8, INK, 5);
    for (int s = -1; s <= 1; s += 2) c.shape(rrect(s * 58 - 11, -190, 22, 150, 5), lin({s * 58.f - 11, 0}, {s * 58.f + 11, 0}, 0xf6eefc, 0xb8a6d4), INK, 5);
    c.shape(svg("M -96 -186 C -70 -200 -58 -226 -56 -262 L -30 -232 Q 0 -240 30 -232 L 56 -262 C 58 -226 70 -200 96 -186 Q 0 -170 -96 -186 Z"), lin({0, -250}, {0, -180}, 0x6a7fe0, 0x3f4f94), INK, 6);
    c.fill(svg("M -51 -246 L -36 -230 L -52 -218 Z M 51 -246 L 36 -230 L 52 -218 Z"), 0xffb6c4);
    c.shape(svg("M 10 -224 C -12 -220 -12 -196 10 -192 C 0 -200 0 -216 10 -224 Z"), 0xffe9a0, INK, 3);
    c.stroke(Path{{{0, -180}, {0, -160}}}, INK, 8);
}
inline void moonBell(Canvas& c, bool lit) {  // hangs from its origin
    if (lit) c.fill(ell(0, 40, 80, 80), hex(0xfff0b0, .5f), 24);
    c.shape(ell(0, 4, 9, 9), 0xe0a040, INK, 4);
    Path b = svg("M -14 10 C -40 20 -36 56 -46 76 Q 0 94 46 76 C 36 56 40 20 14 10 Q 0 4 -14 10 Z");
    c.shape(b, lit ? lin({-40, 0}, {40, 0}, 0xfff6c0, 0xf0a830) : lin({-40, 0}, {40, 0}, 0xb4aec8, 0x706a8c), INK, 6);
    c.stroke(svg("M -41 66 Q 0 82 41 66"), lit ? 0xb8701c : 0x55506e, 5);
    c.fill(svg("M 6 26 C -12 30 -12 54 6 58 C -4 50 -4 34 6 26 Z"), lit ? 0xffffff : 0xd8d4e8);
    c.fill(svg("M -28 62 C -30 40 -24 24 -16 20 C -22 34 -22 50 -20 66 Z"), hex(0xffffff, .55f));
    c.shape(ell(0, 88, 9, 9), lit ? 0xe0a040 : 0x706a8c, INK, 4);
}
inline void saveBell(Canvas& c) {
    c.fill(ell(2, 0, 26, 8), hex(0x1d2a4a, .3f), 3);
    c.shape(rrect(-20, -9, 40, 12, 5), 0xc9b8dc, INK, 4);
    c.stroke(svg("M -14 -8 L -14 -52 Q -14 -66 0 -66 Q 14 -66 14 -52 L 14 -8"), INK, 10); c.stroke(svg("M -14 -8 L -14 -52 Q -14 -66 0 -66 Q 14 -66 14 -52 L 14 -8"), 0xb07a62, 5);
    c.push(); c.move(0, -62); c.scale(.3f, .36f); moonBell(c, true); c.pop();
}
inline void chest(Canvas& c, bool open) {
    c.fill(ell(3, 0, 32, 9), hex(0x1d2a4a, .3f), 3);
    c.shape(rrect(-27, -28, 54, 30, 6), lin({0, -28}, {0, 2}, 0xc9835a, 0x8f4f42), INK, 5);
    if (open) { c.shape(svg("M -27 -28 L -31 -50 Q 0 -60 31 -50 L 27 -28 Z"), 0x7a4038, INK, 5); c.fill(ell(0, -28, 22, 5), hex(0xffe9a0, .9f), 2); }
    else {
        c.shape(svg("M -29 -26 C -31 -50 -20 -54 0 -54 C 20 -54 31 -50 29 -26 Z"), lin({0, -54}, {0, -26}, 0xff9ab4, 0xd85f86), INK, 5);
        c.shape(svg("M -24 -48 L -22 -64 L -9 -53 Z M 24 -48 L 22 -64 L 9 -53 Z"), 0xf27f9f, INK, 4);
    }
    c.stroke(svg("M -26 -25 L 26 -25"), 0xffd050, 5);
    c.shape(ell(0, -22, 7, 7), 0xffd050, INK, 3.5f); c.fill(ell(0, -21, 2, 3), INK);
}
inline void pot(Canvas& c) {
    c.fill(ell(2, 0, 20, 6), hex(0x1d2a4a, .3f), 2);
    c.shape(svg("M -13 -34 C -28 -22 -24 -2 -12 1 L 12 1 C 24 -2 28 -22 13 -34 Z"), lin({-20, 0}, {20, 0}, 0x8fb8ee, 0x4f6fb4), INK, 5);
    c.shape(rrect(-16, -40, 32, 9, 4), 0xa8caf5, INK, 4);
    c.fill(ell(0, -15, 5, 4), 0xffffff); for (int i = -1; i <= 1; i++) c.fill(ell(i * 5.f, -22 + std::abs(i), 2, 2.4f), 0xffffff);
}
inline void block(Canvas& c) {
    c.fill(rrect(-30, -20, 66, 28, 10), hex(0x1d2a4a, .3f), 3);
    c.shape(rrect(-29, -54, 58, 58, 9), lin({0, -20}, {0, 4}, 0xb9a6cf, 0x86739f), INK, 5);
    c.fill(rrect(-27, -52, 54, 38, 8), 0xe6d8f2);
    c.fill(ell(0, -28, 9, 6.5f), 0xb29cc8); for (int i = -1; i <= 1; i++) c.fill(ell(i * 9.f, -40 + std::abs(i) * 3, 3.6f, 4), 0xb29cc8);
}
inline void plate(Canvas& c, bool on) {
    c.shape(rrect(-27, -27, 54, 54, 12), on ? 0xffe9a0 : 0xb9a9c9, INK, 4);
    c.fill(rrect(-21, on ? -20 : -23, 42, 42, 9), on ? 0xfff8d8 : 0xe0d4ea);
    c.fill(ell(0, 4, 8, 6), on ? 0xffb84a : 0xa893bd); for (int i = -1; i <= 1; i++) c.fill(ell(i * 8.f, -8 + std::abs(i) * 3, 3.2f, 3.6f), on ? 0xffb84a : 0xa893bd);
}
// A small ringable chime. col < 0 is the plain switch.
inline void chime(Canvas& c, int col, bool on) {
    static const uint32_t hi[] = {0xff9db4, 0xffe07a, 0x8fe6a0, 0x8fc8ff}, lo[] = {0xd84a70, 0xe09a2c, 0x3f9f68, 0x4a78d8};
    c.fill(ell(2, 0, 18, 6), hex(0x1d2a4a, .3f), 2);
    Path st = svg("M -12 0 L -12 -44 Q 0 -58 12 -44 L 12 0"); c.stroke(st, INK, 9); c.stroke(st, 0x9a7ac0, 4);
    if (on) c.fill(ell(0, -30, 30, 30), hex(col < 0 ? 0xfff0a0 : hi[col], .6f), 9);
    Path b = svg("M -5 -44 C -14 -40 -11 -28 -16 -20 Q 0 -13 16 -20 C 11 -28 14 -40 5 -44 Z");
    c.shape(b, col >= 0 ? lin({0, -44}, {0, -16}, hi[col], lo[col]) : on ? lin({0, -44}, {0, -16}, 0xfff6c0, 0xf0a830) : lin({0, -44}, {0, -16}, 0xd0c8e0, 0x8078a0), INK, 4);
    c.fill(ell(0, -14, 4, 4), INK); c.fill(ell(-6, -32, 2, 5), hex(0xffffff, .8f));
}
inline void gate(Canvas& c, bool lock) {
    c.fill(rrect(-32, -8, 70, 16, 6), hex(0x1d2a4a, .3f), 3);
    for (int i = 0; i < 3; i++) c.shape(svg("M -8 2 L -8 -52 L -9 -66 L -3 -59 L 3 -59 L 9 -66 L 8 -52 L 8 2 Z"), lin({-8, 0}, {8, 0}, lock ? 0xffd98a : 0xc9b4ff, lock ? 0xc98a34 : 0x7a62bc), INK, 4.5f), c.move(i < 2 ? 21.f : 0, 0), (void)0;
    c.move(-42, 0); c.move(21, 0); c.move(-21, 0);
    c.shape(rrect(-10, -44, 62, 9, 4), lock ? 0xe0a850 : 0x9a82dc, INK, 3.5f); c.shape(rrect(-10, -18, 62, 9, 4), lock ? 0xe0a850 : 0x9a82dc, INK, 3.5f);
    c.move(21, 0);
    if (lock) { c.shape(svg("M -8 -34 Q -8 -48 0 -48 Q 8 -48 8 -34"), hex(0, 0), INK, 5); c.shape(rrect(-13, -36, 26, 23, 7), lin({0, -36}, {0, -13}, 0xfff0a0, 0xe89a2c), INK, 4.5f); c.fill(ell(0, -26, 3.4f, 3.6f), INK); c.fill(rrect(-1.6f, -25, 3.2f, 8, 1), INK); }
    else { c.shape(ell(0, -30, 11, 11), 0xfff0ff, INK, 4); c.fill(svg("M 4 -38 C -9 -36 -9 -24 4 -22 C -2 -27 -2 -33 4 -38 Z"), 0x7a62bc); }
}
inline void thorns(Canvas& c) {
    for (int i = 0; i < 4; i++) {
        Path t = i % 2 ? svg("M -36 0 C -20 -60 20 10 36 -50") : svg("M -36 -46 C -10 -10 0 -70 36 -4");
        c.push(); c.move(0, -i * 6.f); c.stroke(t, INK, 15); c.stroke(t, i % 2 ? 0x6a54a8 : 0x4f3d88, 9); c.pop();
    }
    for (int i = 0; i < 7; i++) c.shape(Path{{{-30.f + i * 10, -20.f - (i * 17 % 30)}, {-34.f + i * 10, -36.f - (i * 17 % 30)}, {-24.f + i * 10, -24.f - (i * 17 % 30)}}}, 0xb89cff, INK, 2.5f);
}
inline void iceWall(Canvas& c) {
    c.fill(rrect(-30, -10, 66, 18, 8), hex(0x2a3a6a, .28f), 3);
    Path p = svg("M -32 4 L -32 -50 L -20 -72 L -4 -60 L 10 -80 L 32 -56 L 32 4 Z");
    c.shape(p, lin({-20, -80}, {20, 4}, 0xf2fdff, 0x7cc4ee), INK, 5);
    c.fill(svg("M -20 -72 L -4 -60 L -14 -16 L -32 -30 L -32 -50 Z"), hex(0xffffff, .65f)); c.stroke(svg("M 6 -54 L 14 -30 L 6 -10 M 14 -30 L 26 -24"), hex(0xffffff, .9f), 4);
}
inline void crackedRock(Canvas& c) {
    rock(c, 0xb8a4c0, 0x77648c);
    c.stroke(svg("M -6 -56 L 2 -40 L -8 -28 L 4 -14 L -2 0 M 2 -40 L 18 -34 M -8 -28 L -24 -24"), INK, 4.5f);
}
inline void sign(Canvas& c) {
    c.fill(ell(2, 0, 18, 6), hex(0x1d2a4a, .3f), 2);
    c.shape(rrect(-4, -30, 8, 32, 3), 0x8a5a4c, INK, 4);
    c.shape(rrect(-27, -58, 54, 34, 8), lin({0, -58}, {0, -24}, 0xf2cf9c, 0xcf9a6a), INK, 5);
    for (int i = 0; i < 3; i++) c.stroke(Path{{{-17, -49.f + i * 8}, {i == 2 ? 4.f : 17.f, -49.f + i * 8}}}, hex(0x8a5a4c), 3.5f);
}
inline void songStone(Canvas& c) {
    c.fill(ell(3, 0, 34, 9), hex(0x0a0620, .35f), 3);
    c.shape(svg("M -27 0 L -30 -52 Q -26 -80 0 -82 Q 26 -80 30 -52 L 27 0 Q 0 8 -27 0 Z"), lin({0, -80}, {0, 0}, 0xa8b4dc, 0x67729c), INK, 5);
    c.stroke(svg("M -7 -26 L -7 -56 L 12 -62 L 12 -32"), 0xfff0a0, 5); c.fill(ell(-12, -25, 7, 5.5f), 0xfff0a0); c.fill(ell(7, -31, 7, 5.5f), 0xfff0a0);
}
inline void kitten(Canvas& c, uint32_t col, uint32_t lo) {
    c.fill(ell(0, 0, 17, 5), hex(0x2a1838, .28f), 2);
    Path t = svg("M 10 -6 C 24 -6 26 -18 20 -24"); c.stroke(t, INK, 9); c.stroke(t, col, 5);
    c.shape(ell(0, -8, 13, 9), hex(col), INK, 4.5f);
    for (int s = -1; s <= 1; s += 2) { c.push(); c.move(0, -24); c.scale(s, 1); c.shape(svg("M 4 -8 L 14 -23 L 16 -4 Z"), hex(col), INK, 4); c.fill(svg("M 9 -9 L 13 -17 L 14 -6 Z"), 0xffa9ba); c.pop(); }
    c.shape(ell(0, -22, 16, 13), lin({0, -35}, {0, -9}, col, lo), INK, 4.5f);
    face(c, 0, -22, .72f);
}
inline void cushion(Canvas& c) { c.fill(ell(2, 2, 34, 13), hex(0x1d2a4a, .3f), 3); c.shape(ell(0, -3, 32, 13), lin({0, -16}, {0, 10}, 0xff9ab4, 0xc9527c), INK, 5); c.fill(ell(0, -6, 20, 6), hex(0xffffff, .3f), 2); }

// ----------------------------------------------- pickups, shots, UI pieces
inline void fishCoin(Canvas& c) {
    c.shape(ell(0, 0, 11, 11), lin({0, -11}, {0, 11}, 0xfff0a0, 0xf0a42c), INK, 3.5f);
    c.fill(svg("M -6 0 C -3 -5 3 -5 5 0 L 8 -3 L 8 3 L 5 0 C 3 5 -3 5 -6 0 Z"), 0xb8701c);
}
inline void heartIcon(Canvas& c, float s, int fillHalf) {
    heart(c, 0, 0, s * 1.24f, INK); heart(c, 0, 0, s, 0xd9c4cf);
    if (fillHalf) { c.clip(rrect(-s * 2, -s * 2, fillHalf == 2 ? s * 4 : s * 2, s * 4, 0)); heart(c, 0, 0, s, lin({0, -1}, {0, 1}, 0xff7f9c, 0xf0406a)); c.unclip(); c.fill(ell(-s * .5f, -s * .5f, s * .22f, s * .16f), hex(0xffffff, .9f)); }
}
inline void bubble(Canvas& c, float r) {
    c.fill(ell(0, 0, r, r), rad({-r * .3f, -r * .3f}, r * 1.5f, hex(0xffffff, .5f), hex(0x5ec8f5, .85f)));
    c.outline(ell(0, 0, r, r), hex(0x2a78b8), 2.5f); c.fill(ell(-r * .35f, -r * .4f, r * .28f, r * .2f), 0xffffff);
}
inline void orb(Canvas& c, float r, uint32_t hi, uint32_t lo) {
    c.fill(ell(0, 0, r * 1.7f, r * 1.7f), hex(lo, .45f), r * .7f); c.fill(ell(0, 0, r, r), INK); c.fill(ell(0, 0, r - 2, r - 2), rad({-r * .3f, -r * .3f}, r * 1.3f, hex(hi), hex(lo)));
}
inline void bellBomb(Canvas& c) { c.fill(ell(0, 0, 16, 5), hex(0x1d2a4a, .3f), 2); c.push(); c.move(0, -34); c.scale(.36f, .36f); moonBell(c, true); c.pop(); c.stroke(svg("M 0 -34 Q 6 -46 14 -42"), INK, 3); star(c, 15, -43, 9, hex(0xffa03c)); }
inline void feather(Canvas& c) { Path p = svg("M -22 0 C -10 -12 14 -10 22 0 C 14 10 -10 12 -22 0 Z"); c.shape(p, lin({-20, 0}, {20, 0}, 0xa6b8ea, 0xffffff), INK, 3.5f); c.stroke(svg("M -24 0 L 16 0"), 0x6a7fc0, 2.5f); }
inline void slashArc(Canvas& c, uint32_t col) {  // opens to the right of the origin
    c.fill(svg("M -6 -66 C 60 -58 84 0 40 58 C 62 6 44 -38 -6 -66 Z"), hex(col, .55f), 7);
    c.fill(svg("M 0 -62 C 56 -52 76 4 38 54 C 54 6 42 -34 0 -62 Z"), 0xffffff);
}
inline void chimeIcon(Canvas& c, int i, bool got) {
    static const uint32_t col[] = {0xff9db4, 0x7ad8e8, 0xc79cff, 0xbfe4ff, 0xffe07a};
    if (got) c.fill(ell(0, 0, 17, 17), hex(col[i], .5f), 5);
    c.shape(svg("M -4 -11 C -11 -8 -9 0 -13 7 Q 0 12 13 7 C 9 0 11 -8 4 -11 Z"), got ? hex(col[i]) : hex(0x6a5a78, .55f), INK, 3.5f);
    if (got) c.fill(ell(-5, -1, 1.6f, 4), hex(0xffffff, .9f));
    c.fill(ell(0, 12, 3, 3), INK);
}
inline void keyIcon(Canvas& c) {
    Path p = svg("M 0 -2 L 0 13 L 6 13 M 0 7 L 5 7"); c.stroke(p, INK, 8); c.outline(ell(0, -7, 6, 6), INK, 9); c.stroke(p, 0xffc83e, 3.5f); c.outline(ell(0, -7, 6, 6), 0xffc83e, 4.5f);
}
