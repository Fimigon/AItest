// Draws the game: rooms, characters, lighting, menus.
#pragma once
#include "game.h"
#include "scenery.h"

struct Prop { const Spr* s; float x, y; bool flip; bool sway = false; };

struct View {
    Screen s;
    Backdrop bg;
    std::vector<Prop> props;
    std::vector<std::tuple<float, float, float, Col>> lamps;
    std::map<std::string, Spr> cache;
    float portraitT = 0;
    int lastWho = -2, lastMood = -1;

    template <class F> const Spr& art(const std::string& k, float w, float h, float ox, float oy, F fn, float sc = 1) {
        auto it = cache.find(k);
        if (it != cache.end()) return it->second;
        return cache[k] = bake(w, h, ox, oy, sc, fn);
    }
    enum { F_IDLE = 0, F_BLINK = 4, F_RUN = 5, F_WIND = 13, F_MID, F_END, F_DASH, F_HURT, F_HAPPY, F_HAPPY2, F_ROD, F_LOOK };
    static Pose pose(int dir, int f) {
        Pose p; p.dir = dir;
        float side = dir == 2 ? 1.f : 0.f;
        if (f < 4) { p.sway = .8f * std::sin(f * PI / 2); p.stretch = .014f * std::cos(f * PI / 2); }
        else if (f == F_BLINK) p.eyes = 1;
        else if (f < F_WIND) { float a = (f - F_RUN) * PI / 4; p.walk = a + .01f; p.sway = (dir == 2 ? -1.5f : 0) + .7f * std::sin(a); p.lean = side * .09f; p.stretch = .03f * std::cos(a * 2); }
        else if (f == F_WIND) { p.arm = 1; p.lean = side * -.13f; p.sway = 1; p.stretch = -.05f; }
        else if (f == F_MID) { p.arm = 2; p.lean = side * .12f; p.sway = -1.2f; p.stretch = .05f; }
        else if (f == F_END) { p.arm = 3; p.lean = side * .18f; p.sway = -1.8f; p.stretch = -.03f; }
        else if (f == F_DASH) { p.lean = side * .32f; p.sway = -2.6f * (dir == 2); p.walk = .9f; p.stretch = -.10f; p.eyes = dir ? 0 : 1; }
        else if (f == F_HURT) { p.eyes = 3; p.lean = side * -.22f; p.sway = 1.8f; p.stretch = -.06f; }
        else if (f == F_HAPPY || f == F_HAPPY2) { p.arm = 4; p.eyes = 2; p.sway = f == F_HAPPY ? 1.2f : -1.2f; p.stretch = f == F_HAPPY ? .06f : -.05f; }
        else if (f == F_ROD) p.arm = 5;
        return p;
    }
    const Spr& cat(int who, int dir, int frame, float sc = .92f) {
        return art("cat" + std::to_string(who) + "," + std::to_string(dir) + "," + std::to_string(frame) + (sc != .92f ? "b" : ""), 160, 170, 80, 146, [&](Canvas& c) { chibi(c, CAST[who], pose(dir, frame)); }, sc);
    }
    int idle(int who) const { float t = clk + who * .7f; return std::fmod(t, 3.4f) < .13f ? F_BLINK : (int)(t * 4) & 3; }
    float clk = 0;

    const Spr& foeArt(const Foe& f, int area) {
        char k = f.k;
        std::string n = std::string("foe") + k;
        switch (k) {
        case 's': { static const uint32_t C[6][3] = {{0xffc6dc, 0xff9dc0, 0xe8709c}, {0xffc6dc, 0xff9dc0, 0xe8709c}, {0xd0fff0, 0x8fe8cc, 0x46b498}, {0xe4ccff, 0xb890f0, 0x7a54b8}, {0xffffff, 0xc8e8ff, 0x86b8e8}, {0xb8a8f0, 0x8068c8, 0x4c3a8c}};
            if (f.max > 100) break;
            return art(n + std::to_string(area), 80, 90, 40, 76, [&](Canvas& c) { slime(c, C[area][0], C[area][1], C[area][2]); }); }
        case 'm': return art(n, 90, 90, 45, 76, [](Canvas& c) { mushroom(c); });
        case 'c': return art(n + (f.st == 1 || f.st == 2 ? "1" : "0"), 130, 110, 65, 90, [&](Canvas& c) { crab(c, f.st == 1 || f.st == 2 ? 1.f : 0.f); });
        case 'j': return art(n, 80, 90, 40, 78, [](Canvas& c) { jelly(c); });
        case 'b': { bool up = std::sin(f.a * 14) > 0; return art(n + (up ? "1" : "0"), 130, 90, 65, 76, [&](Canvas& c) { bat(c, up); }); }
        case 'g': return art(n, 130, 160, 65, 142, [](Canvas& c) { golem(c); }, .92f);
        case 'w': return art(n, 100, 100, 50, 84, [](Canvas& c) { wisp(c); });
        case 'p': return art(n, 90, 90, 45, 78, [](Canvas& c) { penguin(c); });
        case 'x': return art(n, 110, 100, 60, 84, [](Canvas& c) { shadowCat(c); });
        case 'h': return art(n, 90, 90, 45, 76, [](Canvas& c) { hushling(c); });
        case 'P': return art(n, 260, 240, 130, 210, [](Canvas& c) { bossPudding(c); });
        case 'C': return art(n + (f.st == 1 || f.st == 4 ? "1" : "0"), 330, 260, 165, 220, [&](Canvas& c) { bossCrab(c, f.st == 1 || f.st == 4 ? 1.f : 0.f); });
        case 'M': return art(n, 270, 240, 135, 212, [](Canvas& c) { bossMole(c); });
        case 'O': { bool up = f.st == 3 || std::sin(f.a * 9) > 0; return art(n + (up ? "1" : "0"), 360, 240, 180, 210, [&](Canvas& c) { bossOwl(c, up); }); }
        }
        return cat(HUSH, 0, f.st == 99 ? F_BLINK : f.st == 1 ? F_WIND : f.st >= 2 && f.st < 9 ? F_HAPPY2 : idle(0), 1.25f);
    }
    const Spr& shotArt(int k) {
        switch (k) {
        case SH_BUBBLE: return art("sh0", 44, 44, 22, 22, [](Canvas& c) { bubble(c, 15); });
        case SH_SPORE: return art("sh1", 60, 60, 30, 30, [](Canvas& c) { orb(c, 11, 0xfff0ff, 0xc77af0); });
        case SH_DROP: return art("sh2", 60, 60, 30, 30, [](Canvas& c) { orb(c, 12, 0xc8ecff, 0x2f86e0); });
        case SH_ICE: return art("sh3", 60, 60, 30, 30, [](Canvas& c) { c.fill(ell(0, 0, 18, 18), hex(0xa8e4ff, .5f), 6); c.shape(svg("M 14 0 L 0 -8 L -12 0 L 0 8 Z"), lin({0, -8}, {0, 8}, 0xb8e8ff, 0x3a90dc), INK, 4); });
        case SH_ORB: return art("sh4", 70, 70, 35, 35, [](Canvas& c) { orb(c, 13, 0xf4e8ff, 0x8a4ff0); });
        case SH_FEATHER: return art("sh5", 60, 40, 30, 20, [](Canvas& c) { feather(c); });
        }
        return art("sh6", 60, 60, 30, 30, [](Canvas& c) { c.fill(ell(0, 0, 20, 20), hex(0xe48cf5, .5f), 7); c.shape(svg("M 16 0 L 2 -9 L -14 -5 L -14 5 L 2 9 Z"), lin({0, -9}, {0, 9}, 0xffe4ff, 0xb060d8), INK, 3); });
    }
    const Spr& face(int who, int mood, bool shut = false, bool talk = false) {
        return art("face" + std::to_string(who) + "," + std::to_string(mood) + (shut ? "s" : "") + (talk ? "t" : ""), 560, 560, 280, 270, [&](Canvas& c) { portrait(c, CAST[who], mood, false, shut, talk); }, .95f);
    }
    // Drawing a portrait takes a moment, so its frames are prepared side by side.
    void warm(int who, int mood) {
        std::string k = "face" + std::to_string(who) + "," + std::to_string(mood);
        if (cache.count(k)) return;
        std::vector<std::thread> t;
        Spr r[3];
        for (int i = 0; i < 3; i++) t.emplace_back([&, i] { r[i] = bake(560, 560, 280, 270, .95f, [&](Canvas& c) { portrait(c, CAST[who], mood, false, i == 1, i == 2); }); });
        for (auto& x : t) x.join();
        cache[k] = r[0]; cache[k + "s"] = r[1]; cache[k + "t"] = r[2];
    }

    // --------------------------------------------------------------- rooms
    void build(Game& G) {
        G.roomDirty = false;
        int area = G.room->area;
        paintGround(bg, G.g, area);
        props.clear(); lamps.clear();
        auto bits = floorBits(area);
        for (int j = 0; j < G.gh; j++) for (int i = 0; i < G.gw; i++) {
            char c = G.g[j][i];
            float X = i * T, Y = j * T;
            if (c == '.' && G.at(i, j + 1) != 'o' && G.at(i, j + 1) != '~') for (int k = 0; k < 3; k++) {
                float a = hash2(i * 7 + k, j * 13), b = hash2(i * 5, j * 11 + k * 3), d = hash2(i + k * 31, j + 17);
                if (d < (area == 5 || area == 4 ? .22f : area == 3 ? .3f : .5f)) bg.stamp(bits[(size_t)(std::pow(hash2(i * 3 + k, j * 19 + 5), area == 2 ? 1.9f : 1.f) * bits.size() * .999f)], X + 8 + a * 48, Y + 14 + b * 46);
            }
            if (c == '=') bg.stamp(art("plank", 64, 64, 0, 0, [](Canvas& c) { c.fill(rrect(0, 0, 64, 64, 0), 0x6d4a44); for (int k = 0; k < 4; k++) { c.fill(rrect(k * 16 + 1.f, 1, 14, 62, 3), lin({0, 0}, {0, 64}, k % 2 ? 0xd8a878 : 0xcf9a6a, 0xb07c54)); c.fill(ell(k * 16 + 8.f, 7, 1.8f, 1.8f), INK); c.fill(ell(k * 16 + 8.f, 57, 1.8f, 1.8f), INK); } }), X, Y);
            if (c == '#') {
                bool inner = true;
                for (int b = -1; b <= 1; b++) for (int a = -1; a <= 1; a++) if (G.at(i + a, j + b) != '#') inner = false;
                if (inner && ((i + j) & 1)) continue;
                float h = hash2(i * 17 + 3, j * 23 + 7), jx = (hash2(i, j * 3) - .5f) * 16, jy = (hash2(i * 3, j) - .5f) * 8;
                float px = X + 32 + jx, py = Y + 50 + jy;
                const Spr* p = nullptr;
                switch (area) {
                case 0: case 1: { bool pink = h < (area ? .5f : .72f); int v = (int)(h * 100) % 3; p = &art("tree" + std::to_string(pink) + std::to_string(v), 170, 180, 80, 160, [&](Canvas& c) { tree(c, 0, 0, .9f + v * .07f, pink); }); break; }
                case 2: p = h < .5f ? &art("palm", 180, 210, 82, 185, [](Canvas& c) { palm(c); }) : &art("rockS", 110, 90, 55, 72, [](Canvas& c) { rock(c, 0xead8c8, 0xa8949c); }); break;
                case 3: if (h < .16f && !inner) { bool pk = h < .08f; p = &art(pk ? "cry1" : "cry0", 150, 150, 75, 125, [&](Canvas& c) { crystalRock(c, pk); }); lamps.push_back({px, py - 40, 210, hex(pk ? 0xf0a0ff : 0x80e8ff, .75f)}); } else p = &art("crock", 110, 130, 55, 112, [](Canvas& c) { caveRock(c); }); break;
                case 4: p = h < .7f ? &art("pine", 120, 170, 60, 150, [](Canvas& c) { pine(c); }) : &art("rockI", 110, 90, 55, 72, [](Canvas& c) { rock(c, 0xb8c8e8, 0x7888b8, true); }); break;
                default: p = h < .28f && !inner ? &art("pillar", 100, 150, 50, 134, [](Canvas& c) { pillar(c); }) : &art("dtree", 150, 160, 72, 142, [](Canvas& c) { darkTree(c); }); if (h < .28f && !inner) lamps.push_back({px, py - 66, 130, hex(0xffe0a0, .5f)});
                }
                props.push_back({p, px, py, h * 1000 - (int)(h * 1000) > .5f, p->h > 60 && area != 3 && p->h != 75});
            }
            if (c == 'f') { props.push_back({&art("lamp", 120, 160, 60, 140, [](Canvas& c) { lantern(c, 0, 0); }), X + 32, Y + 44, false}); lamps.push_back({X + 32, Y - 24, 260, hex(0xffc878, .95f)}); }
            char o = j < (int)G.room->map.size() && i < (int)std::strlen(G.room->map[j]) ? G.room->map[j][i] : '#';
            if (o == 'A') {
                static const uint32_t R[4][2] = {{0xff8fa8, 0xd45f86}, {0x86a4f0, 0x5668bb}, {0x8fd8b0, 0x4a9a7c}, {0xffc878, 0xd88a48}};
                int n = (i * 7 + j) % 4;
                props.push_back({&art("house" + std::to_string(n), 270, 260, 130, 236, [&](Canvas& c) { cottage(c, 0, 0, 1.06f, R[n][0], R[n][1]); }), X + 32, Y + 58, false});
                for (int k = -1; k <= 1; k += 2) lamps.push_back({X + 32 + k * 56, Y + 14, 150, hex(0xffc060, .9f)});
            }
            if (o == 'T') props.push_back({&art("tower", 260, 310, 130, 284, [](Canvas& c) { bellTower(c); }), X + 32, Y + 58, false});
            if (c == 'H') lamps.push_back({X + 32, Y, 220, hex(0xffe0a0, .9f)});
        }
        std::sort(props.begin(), props.end(), [](const Prop& a, const Prop& b) { return a.y < b.y; });
    }

    void tile(Game& G, char c, int i, int j, float X, float Y) {  // X,Y: screen spot of the tile's foot
        int t = j * G.gw + i;
        float clk = (float)G.clock;
        switch (c) {
        case 'G': s.blit(art("gate", 90, 110, 45, 86, [](Canvas& c) { gate(c, false); }), X, Y); break;
        case 'L': s.blit(art("lock", 90, 110, 45, 86, [](Canvas& c) { gate(c, true); }), X, Y); break;
        case 'Q': s.blit(art("lock", 90, 110, 45, 86, [](Canvas& c) { gate(c, true); }), X, Y); break;
        case 'D': s.blit(art("thorn", 110, 120, 55, 96, [](Canvas& c) { thorns(c); }), X, Y + 4); break;
        case 'R': s.blit(art("crack", 110, 90, 55, 72, [](Canvas& c) { crackedRock(c); }), X, Y); break;
        case 'I': s.blit(art("icew", 90, 120, 45, 98, [](Canvas& c) { iceWall(c); }), X, Y); break;
        case 'S': { bool on = G.rung.count(t); s.blit(art(on ? "sw1" : "sw0", 90, 100, 45, 80, [&](Canvas& c) { chime(c, -1, on); }), X, Y); break; }
        case 'M': { int n = G.index[t] % 4; bool on = G.noteFlash[n] > 0; const Spr& p = art("ch" + std::to_string(n) + (on ? "1" : "0"), 90, 100, 45, 80, [&](Canvas& c) { chime(c, n, on); }); s.spin(p, X, Y, on ? .12f * std::sin(clk * 40) : 0, 1.2f, 1.2f); break; }
        case 'Z': s.blit(art("song", 90, 120, 45, 98, [](Canvas& c) { songStone(c); }), X, Y); break;
        case 'C': { bool o = G.has(G.key('C', i, j)); s.blit(art(o ? "che1" : "che0", 80, 90, 40, 74, [&](Canvas& c) { chest(c, o); }), X, Y); break; }
        case 'H': s.blit(art("save", 80, 100, 40, 84, [](Canvas& c) { saveBell(c); }), X, Y); break;
        case 'u': s.blit(art("pot", 70, 60, 35, 48, [](Canvas& c) { pot(c); }), X, Y - 4); break;
        case 'K': { int v = (i + j) % 4; static const uint32_t K[4][2] = {{0xffd9a0, 0xe0a060}, {0xffffff, 0xc8c8e0}, {0x9a8fb8, 0x5f5484}, {0xffc4cf, 0xe08ca4}}; s.blit(art("kit" + std::to_string(v), 60, 70, 30, 54, [&](Canvas& c) { kitten(c, K[v][0], K[v][1]); }), X, Y - 10 - std::fabs(std::sin(clk * 3.5f)) * 7); break; }
        case 'N': {
            int w = Game::whoIs(G.npcOf(t));
            if (w < 0) s.blit(art("sign", 80, 80, 40, 66, [](Canvas& c) { sign(c); }), X, Y);
            else {
                float dx = G.x - (i * T + 32), dy = G.y - (j * T + 32);
                bool close = std::hypot(dx, dy) < 200;
                int d = close && std::fabs(dx) > std::fabs(dy) * 1.4f ? (dx > 0 ? 2 : 3) : close && dy < -30 ? 1 : 0;
                s.blit(cat(w, d == 3 ? 2 : d, idle(w)), X, Y, 1, d == 3);
                int m = mark(G, w);
                if (m) s.label(m == 2 ? "!" : "?", X, Y - 122 - 4 * std::fabs(std::sin(clk * 4)), 40, m == 2 ? 0xffd766 : 0xf2f8ff);
            }
            break; }
        }
    }

    // 1 has a request, 2 is waiting to say thank you
    static int mark(Game& G, int who) {
        for (int i = 0; i < QUEST_N; i++) if (QUESTS[i].who == who && !G.has("q" + std::to_string(i) + "done")) {
            if (G.tally[QUESTS[i].count] >= QUESTS[i].need) return 2;
            return G.has("q" + std::to_string(i)) || (!G.chimes && who != PEACH && who != KURO) ? 0 : 1;
        }
        return 0;
    }
    const Spr& tuft(int area, int kind, bool cut) {
        return art("tuft" + std::to_string(area) + std::to_string(kind) + (cut ? "c" : ""), 44, 40, 22, 34, [&](Canvas& c) {
            static const uint32_t C[6][3] = {{0x2f6e4c, 0x4c9150, 0xb9d567}, {0x1f4d47, 0x2f6e4c, 0x7fb552}, {0x8a5a4a, 0xb88462, 0xb9d567}, {0x1d4f73, 0x277a96, 0x86dcc0}, {0x3e5a99, 0x5f85c4, 0xf2f8ff}, {0x3a2474, 0x5d3ca3, 0xb994ec}};
            const uint32_t* k = C[area];
            for (int i = -2; i <= 2; i++) {
                float h = cut ? 7 : 27 - std::abs(i) * 5 + ((kind + i) & 1) * 5, x = i * 5.f;
                c.fill(Path{{{x - 3.6f, 1}, {x + i * 2.4f, -h}, {x + 3.6f, 1}}}, k[(i + 2 + kind) % 2]);
                if (!cut) c.fill(Path{{{x + i * 1.2f - 1.6f, -h * .5f}, {x + i * 2.4f, -h}, {x + i * 1.2f + 2.2f, -h * .5f}}}, k[2]);
            }
            if (!cut && kind == 2 && area != 2) { static const uint32_t F[] = {0xffaeb5, 0xffd766, 0, 0x86dcc0, 0xf2f8ff, 0xffd766}; c.fill(ell(-9, -26, 4, 4), F[area]); c.fill(ell(8, -29, 4, 4), F[area]); }
        });
    }
    void effect(const Fx& e, int cx, int cy) {
        float k = e.t / e.dur, X = e.x - cx, Y = e.y - cy;
        switch (e.kind) {
        case FX_STAR: s.spikes(X, Y, e.size * (k < .3f ? .7f + k : 1.f - (k - .3f) * .9f), e.ang, e.col, k); break;
        case FX_RING: { float q = 1 - (1 - k) * (1 - k); s.ring(X, Y, e.size * q, 7 * (1 - k) + 1, e.col, k > .6f ? .5f : 1, .8f); break; }
        case FX_POOF: for (int i = 0; i < 8; i++) {
            float a = i * .785f + e.ang, q = 1 - (1 - k) * (1 - k), d = e.size * (.25f + q * .75f), r = e.size * .42f * (1 - k) * (i & 1 ? 1 : .75f);
            if (r < 2) continue;
            float px = X + std::cos(a) * d, py = Y + std::sin(a) * d * .8f - k * 14;
            s.dot(px + 1, py + 3, r, 0xdcb285, 1); s.dot(px, py, r * .86f, e.col, 1);
        } break;
        case FX_SPLASH: s.ring(X, Y, e.size * k, 2, e.col, 1 - k * .6f, .5f); for (int i = 0; i < 6; i++) { float a = i * 1.05f, h = std::sin(PI * std::min(1.f, k * 1.1f)); s.dot(X + std::cos(a) * e.size * k, Y - h * e.size * (1 + (i & 1) * .5f) + std::sin(a) * 6, 3, 0xf2f8ff, 1); } break;
        }
    }

    void world(Game& G) {
        if (G.roomDirty || bg.px.empty()) build(G);
        int area = G.room->area;
        float sh = G.shake;
        int cx = (int)std::floor(G.camX + G.kickX + (sh > .5f ? sh * std::sin(clk * 71) : 0)), cy = (int)std::floor(G.camY + G.kickY + (sh > .5f ? sh * std::cos(clk * 83) : 0));
        cx = std::clamp(cx, 0, std::max(0, bg.w * 2 - SW)) & ~1; cy = std::clamp(cy, 0, std::max(0, bg.h * 2 - SH)) & ~1;
        for (int y = 0; y < PH; y++) std::copy_n(&bg.px[(size_t)(y + cy / 2) * bg.w + cx / 2], PW, &s.px[(size_t)y * PW]);
        int i0 = cx / T, i1 = std::min(G.gw - 1, (cx + SW) / T), j0 = cy / T, j1 = std::min(G.gh - 1, (cy + SH) / T);

        // short wave crests that drift across open water
        {
            const Theme& th = THEMES[area];
            uint32_t foam = area == 5 ? 0xb994ec : 0xc3dcf5;
            int ox = cx / 2, oy = cy / 2;
            auto wet = [&](int x, int y) { return x >= 0 && y >= 0 && x < bg.w && y < bg.h && bg.kind[(size_t)y * bg.w + x] == TK_WATER; };
            for (int y = 0; y < PH; y++) {
                int wy = y + oy, row = wy / 9;
                float h = hash2(row, 5), drift = clk * (5 + 7 * h) * (row & 1 ? 1 : -1), swell = std::sin(clk * 1.3f + row) * 1.6f;
                int line = wy % 9 - 4 - (int)std::lround(swell * .5f);
                if (line != 0 && line != 1) continue;
                for (int x = 0; x < PW; x++) {
                    int wx = x + ox;
                    if (!wet(wx, wy)) { x += 3; continue; }
                    float u = std::fmod(wx + drift + h * 200 + 4000, 58.f), len = 12 + 12 * h;
                    bool on = line == 0 ? u > 2 && u < len - 2 : u < 2 || (u > len - 2 && u < len);
                    if (on && wet(wx, wy - 10) && wet(wx, wy + 3)) s.px[(size_t)y * PW + x] = line == 0 && u > 5 && u < len - 5 && h > .5f ? foam : th.w2;
                }
            }
        }
        for (auto& p : G.prints) s.disc(p.x - cx, p.y - cy, 5, area == 4 ? 0x5f85c4 : 0xb88462, std::min(.75f, p.t * .4f), .6f);
        for (auto& p : G.plates) { bool on = G.plateOn(p.first, p.second); s.blit(art(on ? "pl1" : "pl0", 64, 64, 32, 32, [&](Canvas& c) { plate(c, on); }), p.first * T + 32 - cx, p.second * T + 32 - cy); }

        for (auto& z : G.zones) {
            float k = z.t / z.dur, X = z.x - cx, Y = z.y - cy;
            uint32_t col = z.mine ? 0xffe07a : z.kind == 2 ? 0xb070ff : 0xff4f6a;
            if (z.mine && k < .55f) continue;
            s.disc(X, Y, z.r, col, .30f, .72f, true); s.disc(X, Y, z.r * k, col, .42f, .72f, true); s.ring(X, Y, z.r, 3, std::sin(clk * 26) > 0 ? 0xffffff : col, 1, .72f);
        }
        for (auto& r : G.rings) if (r.max < 1500) { float f = 1 - r.r / r.max; s.ring(r.x - cx, r.y - cy, r.r, 9, area == 5 ? 0x8a62cf : 0xeda83f, .4f + f, .9f); s.ring(r.x - cx, r.y - cy, r.r, 4, 0xffffff, 1, .9f); }

        // everything that stands on the floor, back to front
        std::vector<std::pair<float, std::function<void()>>> d;
        for (auto& p : props) {
            float X = p.x - cx, Y = p.y - cy;
            if (X < -180 || X > SW + 180 || Y < -10 || Y > SH + 300) continue;
            const Prop* q = &p;
            // fade scenery that hides the player
            bool hide = G.y < p.y && G.y > p.y - q->s->h * 1.5f && std::fabs(G.x - p.x) < q->s->w * .72f && q->s->h > 60;
            d.push_back({p.y, [=] { if (q->sway) s.sway(*q->s, X, Y, 1.6f * std::sin(clk * 1.1f + q->x * .008f + q->y * .013f) + .5f, hide ? .45f : 1, q->flip); else s.blit(*q->s, X, Y, hide ? .45f : 1, q->flip); }});
        }
        for (int j = std::max(0, j0 - 1); j <= std::min(G.gh - 1, j1 + 2); j++) for (int i = std::max(0, i0 - 1); i <= std::min(G.gw - 1, i1 + 1); i++) {
            char c = G.at(i, j);
            if (std::strchr("GLQDRISMZCHuKN", c)) { float X = i * T + 32.f - cx, Y = j * T + 50.f - cy; d.push_back({j * T + (c == 'K' ? 40.f : 48.f), [=, &G] { tile(G, c, i, j, X, Y); }}); }
        }
        if (G.room->id == std::string("village")) {
            float swing = G.state == ST_FINALE && G.finaleT > .5f && G.finaleT < 9 ? .35f * std::sin(G.finaleT * 4.2f) : 0;
            if (G.chimes >= 5) d.push_back({5 * T + 59.f, [=] { s.spin(art("bell", 200, 220, 100, 50, [](Canvas& c) { moonBell(c, true); }), 19 * T + 32.f - cx, 5 * T - 112.f - cy, swing, 1, 1); }});
            else d.push_back({5 * T + 59.f, [=] { s.blit(art("bell0", 120, 130, 60, 20, [](Canvas& c) { moonBell(c, false); }), 19 * T + 32.f - cx, 5 * T - 112.f - cy); }});
        }
        for (auto& t0 : G.tufts) {
            const Tuft* t = &t0;
            float X = t->x - cx, Y = t->y - cy;
            if (X < -30 || X > SW + 30 || Y < -10 || Y > SH + 50) continue;
            d.push_back({t->y, [=] { s.sway(tuft(area, t->kind, t->cut), X, Y, t->bend + 1.4f * std::sin(clk * 2.1f + t->x * .02f + t->y * .01f), 1, t->kind == 1); }});
        }
        for (auto& p0 : G.pets) {
            const Pet* p = &p0;
            d.push_back({p->y, [=] {
                static const uint32_t K[4][2] = {{0xffd9a0, 0xe0a060}, {0xffffff, 0xc8c8e0}, {0x9a8fb8, 0x5f5484}, {0xffc4cf, 0xe08ca4}};
                bool go = dist(p->x, p->y, p->tx, p->ty) > 4 && p->love <= 0;
                s.blit(art("kit" + std::to_string(p->col), 60, 70, 30, 54, [&](Canvas& c) { kitten(c, K[p->col][0], K[p->col][1]); }), p->x - cx, p->y - cy - (go ? std::fabs(std::sin(clk * 11 + p->col)) * 9 : p->love > 0 ? std::fabs(std::sin(clk * 9)) * 6 : 0), 1, p->tx > p->x);
            }});
        }
        for (auto& b : G.blocks) d.push_back({b.fy + 20, [=] { s.blit(art("block", 90, 100, 40, 70, [](Canvas& c) { block(c); }), b.fx - cx, b.fy + 25 - cy); }});
        for (auto& z : G.zones) if (z.mine) d.push_back({z.y, [=] { float k = 1 + .12f * std::sin(z.t * z.t * 40); s.spin(art("bomb", 80, 90, 40, 74, [](Canvas& c) { bellBomb(c); }), z.x - cx, z.y - cy, .15f * std::sin(z.t * 24), k, k, 1, z.t > .8f ? 0xa0ffffff : 0); }});
        for (auto& z : G.zones) if (!z.mine && z.kind == 1 && z.t > z.dur - .35f) d.push_back({z.y + 1, [=] { float f = (z.dur - z.t) / .35f; s.blit(art("fall", 80, 100, 40, 80, [](Canvas& c) { crystal(c, 0, 0, 1.1f, 0, 0xc8fbff, 0x6fdcf5, 0x3a97d0); }), z.x - cx, z.y - f * 500 - cy); }});
        for (auto& l : G.loot) d.push_back({l.y, [=] { const Spr& p = l.kind ? art("lheart", 44, 44, 22, 22, [](Canvas& c) { heartIcon(c, 12, 2); }) : art("lcoin", 34, 34, 17, 17, [](Canvas& c) { fishCoin(c); }); s.spin(p, l.x - cx, l.y - 10 - l.z - cy, 0, l.kind ? 1.f : std::max(.25f, std::fabs(std::cos(clk * 5 + l.x))), 1, l.t > 27 ? .5f : 1); }});
        for (auto& f0 : G.foes) {
            const Foe* f = &f0;
            d.push_back({f->y, [=, &G] {
                const Spr& p = foeArt(*f, area);
                float k = f->spawn > 0 ? std::max(.05f, 1 - f->spawn / .8f) : 1, X = f->x - cx, Y = f->y - cy;
                float flip = f->k == 'H' || f->k == 'O' ? 1 : f->face, lean = f->st == 2 && (f->k == 'p' || f->k == 'b') ? .5f * f->face : 0;
                if (f->z > 6 || f->k == 'b') s.disc(X, Y, f->boss ? 70 : 18, 0x1a1030, .22f, .3f);
                if (f->k == 'H') for (int i = 0; i < 9; i++) { float a = clk * 1.7f + i * .7f; s.dot(X + std::cos(a) * (54 + 9 * std::sin(clk * 3 + i)), Y - 60 - f->z + std::sin(a) * 60, 5 + 3 * std::sin(clk * 4 + i), i % 3 ? 0x5d3ca3 : 0xb994ec, .8f * f->alpha); }
                s.spin(p, X, Y - f->z, lean, flip * (1 + f->sq) * k, (1 - f->sq) * k, f->alpha, f->flash > .06f ? 0xffffffff : f->st == 1 && std::strchr("cbpx", f->k) && std::sin(clk * 40) > 0 ? 0x70ff4060 : 0);
                int top = f->k == 'g' ? 142 : 88;
                if (!f->boss && f->hp < f->max) { int w = 40; s.rect((int)X - w / 2 - 2, (int)(Y - f->z) - top, w + 4, 8, 0x120c1f, 1); s.rect((int)X - w / 2, (int)(Y - f->z) - top + 2, (int)(w * f->hp / f->max), 4, 0xe5574a, 1); }
                if (f->st == 1 && std::strchr("cbpxgm", f->k)) s.label("!", X, Y - f->z - top - 18, 40, 0xffd766);
            }});
        }
        for (auto& sh0 : G.shots) { const Shot* q = &sh0; d.push_back({q->y + 24, [=] { float a = std::atan2(q->vy, q->vx); s.disc(q->x - cx, q->y + 20 - cy, 9, 0x1a1030, .25f, .4f); s.spin(shotArt(q->kind), q->x - cx, q->y - cy, q->kind == SH_ICE || q->kind == SH_FEATHER || q->kind == SH_CRYSTAL ? a : 0, 1, 1); }}); }
        if (G.state != ST_FINALE || true) d.push_back({G.y, [&, cx, cy] { player(G, cx, cy); }});
        if (G.state == ST_FINALE) {
            static const struct { int who; float x, y; int dir; } C[] = {{HUSH, 21.0f, 8.2f, 1}, {PEACH, 14.2f, 8.9f, 2}, {YORU, 24.2f, 8.9f, 3}, {HAZEL, 15.3f, 10.3f, 2}, {YUKI, 23.0f, 10.4f, 3}, {KURO, 25.4f, 10.1f, 3}, {LUNA, 19.5f, 6.9f, 0}};
            for (auto& q : C) { float bob = G.finaleT > 0 ? std::fabs(std::sin(clk * 6 + q.who)) * 12 : 0; auto k = q; bool joy = G.finaleT > 0; d.push_back({q.y * T, [=] { const Spr& p = cat(k.who, k.dir == 3 ? 2 : k.dir, joy ? (std::sin(clk * 6 + k.who) > 0 ? F_HAPPY : F_HAPPY2) : idle(k.who)); s.blit(p, k.x * T - cx, k.y * T - bob - cy, k.who == LUNA ? .85f : 1, k.dir == 3); }}); }
        }
        std::stable_sort(d.begin(), d.end(), [](auto& a, auto& b) { return a.first < b.first; });
        for (auto& f : d) f.second();

        lights(G, cx, cy);
        for (auto& r : G.rings) if (r.max > 1500) { float f = 1 - r.r / r.max; s.ring(r.x - cx, r.y - cy, r.r, 16, 0xffd766, .6f * f); s.ring(r.x - cx, r.y - cy, r.r, 5, 0xffffff, f); }
        weather(G, cx, cy);
        for (auto& e : G.fx) effect(e, cx, cy);
        for (auto& p : G.parts) {
            float k = p.life / p.max, X = p.x - cx, Y = p.y - cy;
            switch (p.kind) {
            case 1: { int w = std::max(2, (int)(p.size * k)) & ~1; s.rect((int)X - w / 2, (int)Y - w / 2, w, w, pal(p.col), 1); break; }
            case 2: s.twinkle(X, Y, (int)(p.size * k / 3), p.col); break;
            case 3: s.dot(X + 1, Y + 2, p.size * (k > .7f ? (1 - k) * 3.3f : k * 1.4f), 0xb88462, .5f); s.dot(X, Y, p.size * (k > .7f ? (1 - k) * 3.3f : k * 1.4f) * .85f, p.col, 1); break;
            case 4: s.line(X, Y, X + 6 * std::cos(p.life * 14), Y + 5 * std::sin(p.life * 14), p.col); break;
            case 5: s.line(X, Y, X - p.vx * .05f, Y - p.vy * .05f, p.col); break;
            case 6: s.blit(art("lheart2", 44, 44, 22, 22, [](Canvas& c) { heart(c, 0, 0, 9, 0xef7a92); }), X, Y); break;
            default: s.dot(X, Y, p.size * k * .7f, p.col, 1);
            }
        }
        for (auto& p : G.pops) { float up = p.t < .16f ? p.t / .16f * 44 : 44 - 10 * std::min(1.f, (p.t - .16f) * 6); bool num = p.s.size() < 4; if (!num || p.t < .75f) s.label(p.s, p.x - cx + (num ? std::sin(p.x * 7) * 40 * std::min(1.f, p.t * 3) : 0), p.y - cy - up, num ? (p.s.back() == '!' ? 60 : 34) : 22, p.col); }
        if (G.fish.st) fishing(G, cx, cy);
        prompt(G, cx, cy);
    }

    void player(Game& G, int cx, int cy) {
        float X = G.x - cx, Y = G.y - cy;
        int d = G.dir == 3 ? 2 : G.dir, fr = idle(0);
        bool flip = G.dir == 3;
        if (G.fallT > 0) { float k = G.fallT / .55f; s.spin(cat(MOCHI, d, F_HURT), X, Y - 30 + (1 - k) * 40, (1 - k) * 7, k, k, k); return; }
        for (auto& q : G.ghosts) s.blit(cat(MOCHI, d, F_DASH), q.first.x - cx, q.first.y - cy, q.second * 2, flip, G.chimes >= 3 ? 0xffffd766 : 0xffef7a92);
        float k = 1 - G.atkT / .24f;
        if (G.state == ST_DEAD) { d = 0; fr = F_HURT; }
        else if (G.fish.st == 5 || (G.happyT > 0 && G.dashT <= 0 && !G.fish.st)) { d = 0; flip = false; fr = std::sin(clk * 9) > 0 ? F_HAPPY : F_HAPPY2; Y -= std::fabs(std::sin(clk * 9)) * 12; }
        else if (G.fish.st) fr = G.fish.st == 1 ? F_WIND : F_ROD;
        else if (G.dashT > 0) fr = F_DASH;
        else if (G.inv > .75f && G.stop <= 0 && G.roomT > 1 && G.atkT <= 0 && G.spinT <= 0) fr = F_HURT;
        else if (G.spinT > 0) fr = F_MID;
        else if (G.atkT > 0) { int q = k < .18f ? 0 : k < .5f ? 1 : 2; fr = F_WIND + (G.swing == 1 ? 2 - q : q); }
        else if (G.charge > .15f) fr = F_WIND;
        else if (G.walk > 0) fr = F_RUN + (int)(G.walk * 1.35f) % 8;
        if (G.spinT > 0) { static const int S[] = {0, 2, 1, 3}; int q = S[(int)(clk * 20) % 4]; d = q == 3 ? 2 : q; flip = q == 3; }
        float a = G.inv > 0 && G.spinT <= 0 && G.state == ST_PLAY && std::fmod(clk, .16f) < .08f && G.roomT > 1 ? .4f : 1;
        static const uint32_t PINK[3] = {0xffffff, 0xffdcd6, 0xef7a92}, GOLD[3] = {0xffffff, 0xfff3b0, 0xeda83f};
        auto slash = [&] {
            float q = 1 - (1 - k) * (1 - k) * (1 - k), sg = G.swing == 1 ? -1.f : 1.f, big = (G.swing == 2 ? 1.3f : 1) * (G.wears(CH_BELL) ? 1.25f : 1);
            s.smear(X, Y - 26, 92 * big, G.face + sg * (-1.5f + 3.1f * q), (G.swing == 2 ? 2.9f : 2.2f) * (1 - k * k * .85f), sg, G.swing == 2 ? GOLD : PINK);
        };
        if (G.atkT > 0 && G.dir == 1) slash();
        uint32_t tint = G.inv > 1.02f && G.roomT > 1 ? 0xffffffff : G.charge >= .7f && std::sin(clk * 24) > 0 ? 0x90fff3b0 : 0;
        if (G.state == ST_DEAD) s.spin(cat(MOCHI, d, fr), X, Y - 8, std::min(1.45f, G.finaleT * 4), 1, 1); else s.blit(cat(MOCHI, d, fr), X, Y, a, flip, tint);
        if (G.charge > .15f) for (int i = 0; i < 6; i++) { float q = std::fmod(clk * 1.6f + i * .37f, 1.f), an = i * 1.05f; s.twinkle(X + std::cos(an) * 70 * (1 - q), Y - 34 + std::sin(an) * 60 * (1 - q), q > .5f ? 2 : 1, 0xffd766); }
        if (G.atkT > 0 && G.dir != 1) slash();
        if (G.spinT > 0) for (int i = 0; i < 2; i++) s.smear(X, Y - 24, 140, (float)(-G.spinT * 24 + i * PI), 2.6f, 1, GOLD);
    }
    const Spr& fishArt(int k, bool known = true) {
        return art("fish" + std::to_string(k) + (known ? "" : "?"), 90, 60, 45, 30, [&](Canvas& c) { fishDraw(c, FISH[k], known); });
    }
    void fishing(Game& G, int cx, int cy) {
        auto& f = G.fish;
        float X = G.x - cx, Y = G.y - cy, fx = f.x - cx, fy = f.y - cy;
        float hx = X + (G.dir == 3 ? -46 : G.dir == 2 ? 46 : 22), hy = Y - (G.dir == 1 ? 92 : 62);
        if (f.st < 5) {
            float q = f.st == 1 ? std::min(1.f, f.t / .45f) : 1, bx = hx + (fx - hx) * q, by = hy + (fy - hy) * q - (f.st == 1 ? 90 * std::sin(PI * q) : 0) + (f.st == 3 ? 6 * std::sin(clk * 40) : 2 * std::sin(clk * 3));
            for (int i = 0; i < 14; i++) { float u = i / 14.f; s.dot(hx + (bx - hx) * u, hy + (by - hy) * u + 14 * std::sin(PI * u) * (f.st == 4 ? 0 : 1), 1, 0xf2f8ff, 1); }
            s.dot(bx, by, 6, 0x120c1f, 1); s.dot(bx, by - 1, 4, 0xe5574a, 1); s.dot(bx, by - 4, 2, 0xffffff, 1);
        }
        if (f.st == 3) { s.label("!", X, Y - 150, 60, 0xffd766); key("E", X, Y - 180, true); }
        if (f.st == 4) {
            int bx = (int)X + 60, by = std::clamp((int)Y - 220, 20, SH - 260);
            box(bx, by, 62, 220);
            int h = 188, z = (int)(h * .32f), zy = by + 16 + (int)((1 - f.zone - .32f) * h) + (int)(0 * z);
            s.rect(bx + 12, by + 14, 24, h + 4, 0x1b2347, 1);
            bool in = f.pos > f.zone - .02f && f.pos < f.zone + .32f;
            s.rect(bx + 14, std::max(by + 14, zy), 20, z, in ? 0x7fb552 : 0x4c9150, 1);
            s.blit(art("fmark", 36, 26, 18, 13, [](Canvas& c) { c.scale(.45f, .45f); fishDraw(c, FISH[0], true); }), bx + 24, by + 16 + (1 - f.pos) * h);
            int g = (int)(h * f.got); s.rect(bx + 42, by + 14, 8, h + 4, 0x120c1f, 1); s.rect(bx + 42, by + 16 + h - g, 8, g, f.got > .6f ? 0xffd766 : 0xf98a5e, 1);
            key("J", bx + 30, by - 22, G.in.down[K_ATK]);
        }
        if (f.st == 5) {
            const FishKind& k = FISH[f.kind];
            s.spin(fishArt(f.kind), X, Y - 124, .12f * std::sin(clk * 6), 1, 1);
            bool first = G.tally["fish" + std::to_string(f.kind)] == 1;
            float w = std::max(s.width(k.note, 20), s.width(k.name, 40)) + 56;
            box((int)(X - w / 2), (int)Y - 262, (int)w, 96);
            s.center(k.name, X, Y - 248, 40, 0xffd766); s.center(k.note, X, Y - 206, 20, 0xfff0dc);
            if (first) s.label("New!", X + w / 2 - 10, Y - 276, 24, 0xffaeb5);
        }
    }

    void lights(Game& G, int cx, int cy) {
        int area = G.room->area;
        float clk = (float)G.clock;
        Col amb = THEMES[area].light;
        if (area == 0) amb = mix(amb, hex(0xffffff), std::min(.6f, G.chimes * .1f));
        if (G.chimes >= 5 || G.state == ST_FINALE) amb = mix(hex(0x9a96d8), Col{1.08f, 1.03f, .97f, 1}, G.state == ST_FINALE ? G.ambientBoost : 1);
        bool hush = area == 5 && G.bossArea();
        if (hush) { Foe* b = G.boss(); if (b && b->phase == 2 && b->st != 99) amb = mix(amb, hex(0x100820), .5f); }
        s.ambient(amb);
        for (auto& l : lamps) { float X = std::get<0>(l) - cx, Y = std::get<1>(l) - cy, r = std::get<2>(l); if (X > -r && X < SW + r && Y > -r && Y < SH + r) { Col c = std::get<3>(l); if (G.chimes >= 5) c.a *= .35f; c.a *= .93f + .07f * std::sin(clk * 5 + X * .3f); s.lamp(X, Y, r, c); } }
        s.lamp(G.x - cx, G.y - 30 - cy, 290, hex(0xffe8d0, area == 3 || area == 5 ? .75f : .4f));
        for (auto& q : G.shots) s.lamp(q.x - cx, q.y - cy, 90, hex(q.kind == SH_BUBBLE ? 0x90e0ff : q.kind == SH_ORB ? 0xb080ff : q.kind == SH_SPORE ? 0xe0a0ff : 0xc0e0ff, .8f));
        for (auto& z : G.zones) s.lamp(z.x - cx, z.y - cy, z.r * 1.4f, hex(z.mine ? 0xffd070 : z.kind == 2 ? 0x9060ff : 0xff6070, z.t / z.dur));
        for (auto& f : G.foes) if (f.k == 'w' || f.k == 'j') s.lamp(f.x - cx, f.y - 30 - cy, 150, hex(0x9fe0ff, .6f)); else if (f.boss) s.lamp(f.x - cx, f.y - 70 - cy, 320, hex(f.k == 'H' ? 0xa080ff : 0xffe8d0, .6f * f.alpha));
        for (int t : G.rung) s.lamp((t % G.gw) * T + 32.f - cx, (t / G.gw) * T + 10.f - cy, 170, hex(0xffe090, .8f));
        if (G.room->id == std::string("village") && G.chimes >= 5) s.lamp(19.5f * T - cx, 4 * T - cy, 420, hex(0xffe8a0, .7f));
        if (G.flash > 0) s.lamp(SW / 2.f, SH / 2.f, 1400, hex(0xffffff, G.flash));
        if (area < 3 || area == 4) for (int y = 0; y < Screen::LH; y++) for (int x = 0; x < Screen::LW; x++) {  // drifting cloud shadows
            float n = noise((x * 16 + cx) * .0028f + clk * .05f, (y * 16 + cy) * .0042f + clk * .02f), k = 1 - .22f * std::clamp((n - .52f) * 9, 0.f, 1.f);
            int i = y * Screen::LW + x; s.lr[i] *= k; s.lg[i] *= k; s.lb[i] *= k + (1 - k) * .3f;
        }
        for (int y = 0; y < Screen::LH; y++) for (int x = 0; x < Screen::LW; x++) {  // vignette
            float u = x / (float)Screen::LW - .5f, v = y / (float)Screen::LH - .5f, k = 1 - std::max(0.f, (u * u * 1.1f + v * v * 1.3f) - .16f) * 1.1f;
            int i = y * Screen::LW + x; s.lr[i] *= k; s.lg[i] *= k; s.lb[i] *= k;
        }
        s.applyLight((area == 4 ? 1.03f : area == 2 ? 1.06f : 1.16f) + G.flash * .8f);
    }
    void weather(Game& G, int cx, int cy) {
        int area = G.room->area;
        float t = (float)G.clock;
        int n = area == 4 ? 110 : area == 3 ? 40 : area == 2 ? 24 : 46;
        for (int i = 0; i < n; i++) {
            float a = hash2(i, 1), b = hash2(i, 2), c = hash2(i, 3), par = .6f + c * .7f;
            auto wrap = [](float v, float m) { v = std::fmod(v, m); return v < 0 ? v + m : v; };
            if (area < 2 && i % 3 == 0) {  // fireflies
                float X = wrap(a * 1400 + 70 * std::sin(t * .4f + i) - cx, 1400) - 60, Y = wrap(b * 800 + 50 * std::sin(t * .6f + i * 2) - cy, 800) - 40, g = std::sin(t * 1.8f + i * 1.7f);
                if (g > -.2f) s.twinkle(X, Y, g > .6f ? 2 : 1, 0xffd766);
            }
            else if (area < 2) petal(wrap(a * 1400 - t * (30 + 40 * c) + 30 * std::sin(t + i) - cx * par, 1400) - 60, wrap(b * 800 + t * (35 + 30 * c) - cy * par, 800) - 40, t * 3 + i);
            else if (area == 4) s.dot(wrap(a * 1400 - t * (20 + 60 * c) + 20 * std::sin(t * 1.3f + i) - cx * par, 1400) - 60, wrap(b * 800 + t * (60 + 70 * c) - cy * par, 800) - 40, c > .7f ? 3.f : 1.f, 0xffffff, 1);
            else { float al = .35f + .35f * std::sin(t * 1.6f + i * 2); uint32_t col = area == 2 ? 0xfff4c0 : area == 3 ? 0x8ff0ff : 0xc8a8ff; s.dot(wrap(a * 1400 + 40 * std::sin(t * .5f + i) - cx * par, 1400) - 60, wrap(b * 800 - t * (area == 5 ? 26 : 9) - cy * par, 800) - 40, c > .75f ? 3.f : 1.f, col, al * 1.4f); }
        }
    }
    void petal(float X, float Y, float a) {
        int k = (int)(a * 2) & 3, x = Screen::snap(X), y = Screen::snap(Y);
        s.put(x, y, 0xffdcd6); s.put(x + 1, y, 0xffaeb5);
        if (k == 0) s.put(x + 2, y, 0xffaeb5); else if (k == 1) s.put(x + 1, y + 1, 0xef7a92); else if (k == 2) s.put(x, y + 1, 0xffaeb5); else s.put(x + 2, y - 1, 0xffaeb5);
    }

    // ------------------------------------------------------------ interface
    // Dark plum window with a cream frame and notched corners.
    void box(int x, int y, int w, int h, uint32_t frame = 0xf4d9b0) {
        x >>= 1; y >>= 1; w >>= 1; h >>= 1;
        for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) {
            int e = std::min(i, w - 1 - i), f = std::min(j, h - 1 - j), c = e + f;
            if (c < 2) continue;
            uint32_t k = e == 0 || f == 0 || c == 2 ? 0x120c1f : e == 1 || f == 1 || c <= 4 ? frame : e == 2 || f == 2 || c <= 6 ? 0x6e4f85 : j < h * 2 / 5 + BAYER[j & 3][i & 3] / 4 ? 0x33234d : 0x1f1633;
            s.put(x + i, y + j, k);
        }
    }
    // A keyboard key; it sinks when pressed. Returns its width.
    int key(const std::string& l, float X, float Y, bool down = false) {
        int w = (int)s.width(l, 20) / 2 + 10, x = Screen::snap(X) - w / 2, y = Screen::snap(Y) + (down ? 2 : 0), h = 15, deep = down ? 1 : 3;
        for (int j = 0; j < h + deep; j++) for (int i = 0; i < w; i++) {
            bool edge = i == 0 || i == w - 1 || j == 0 || j == h + deep - 1, corner = (i == 0 || i == w - 1) && (j == 0 || j == h + deep - 1);
            if (corner) continue;
            s.put(x + i, y + j, edge ? 0x120c1f : j >= h - 1 ? 0xb88462 : j == 1 ? 0xffffff : 0xfff0dc);
        }
        s.text(l, (x + 5) * 2.f, (y + 4) * 2.f, 20, 0x33234d);
        return w * 2;
    }
    void prompt(Game& G, int cx, int cy) {
        if (G.state != ST_PLAY || !G.talk.empty() || G.menu.open() || G.page || G.irisDir || G.fish.st) return;
        int t = G.target();
        if (t < 0) return;
        char c = G.at(t % G.gw, t / G.gw);
        const char* w = c == 'N' ? (Game::whoIs(G.npcOf(t)) < 0 ? "Read" : "Talk") : c == 'C' ? "Open" : c == 'Z' ? "Listen" : c == 'H' ? "Rest" : c == '~' ? "Fish" : "Unlock";
        float X = (t % G.gw) * T + 32.f - cx, Y = (t / G.gw) * T - (c == 'N' && Game::whoIs(G.npcOf(t)) >= 0 ? 90.f : 62.f) - cy;
        if (c == '~') { X = G.x - cx; Y = G.y - cy - 134; }
        if (c == 'N' && Game::whoIs(G.npcOf(t)) >= 0 && mark(G, Game::whoIs(G.npcOf(t)))) X += 60;
        float wd = s.width(w, 20);
        int kw = key("E", X - wd / 2 - 6, Y, std::fmod(clk, 1.f) < .2f);
        s.label(w, X + kw / 2.f, Y + 8, 20, 0xfff0dc);
    }
    // The paw arrow that shows the way to the next chime.
    void guide(Game& G, int cx, int cy) {
        if (!G.guide || !G.foes.empty() || G.state != ST_PLAY) return;
        float ax = 0, ay = 0; int n = 0;
        for (int j = 0; j < G.gh; j++) for (int i = 0; i < G.gw; i++) if (G.at(i, j) == G.guide) { ax += i * T + 32; ay += j * T + 32; n++; }
        if (!n) return;
        ax /= n; ay /= n;
        float ex = ax < 1.5f * T ? -1 : ax > (G.gw - 1.5f) * T ? 1 : 0, ey = ex ? 0 : ay < G.gh * T / 2.f ? -1 : 1, bob = 5 * std::sin(clk * 5);
        float X = std::clamp(ax - cx - ex * 70, 46.f, SW - 46.f), Y = std::clamp(ay - cy - ey * 80, 130.f, SH - 60.f);
        bool away = std::fabs(X - (ax - cx - ex * 70)) + std::fabs(Y - (ay - cy - ey * 80)) > 30;
        float a = away ? std::atan2(ay - cy - Y, ax - cx - X) : std::atan2(ey, ex);
        s.spin(art("arrow", 60, 60, 30, 30, [](Canvas& c) { c.shape(svg("M 20 0 L -4 -18 L -4 -7 L -18 -7 L -18 7 L -4 7 L -4 18 Z"), 0xffd766, 0x120c1f, 5); c.fill(svg("M 14 -2 L -3 -14 L -3 -5 L -16 -5 L -16 -2 Z"), 0xfff3b0); }), X + bob * std::cos(a), Y + bob * std::sin(a), a, 1, 1, away ? .7f : 1);
    }
    void coin(float X, float Y) { s.blit(art("lcoin", 34, 34, 17, 17, [](Canvas& c) { fishCoin(c); }), X, Y); }
    void shade(const std::string& t, float x, float y, int size, uint32_t c) { s.text(t, x + 2, y + 2, size, 0x120c1f); s.text(t, x, y, size, c); }
    void hud(Game& G) {
        int hearts = G.hpMax / 2, per = 10, rows = (hearts + per - 1) / per;
        for (int i = 0; i < hearts; i++) {
            int f = std::clamp(G.hp - i * 2, 0, 2);
            float up = G.hp <= 3 && f ? 3 * std::fabs(std::sin(clk * 8)) : G.inv > .9f && G.roomT > 1 ? 4 * std::sin(clk * 50 + i) : 0;
            s.blit(art("hh" + std::to_string(f), 44, 44, 22, 22, [&](Canvas& c) { heartIcon(c, 12.5f, f); }), 40.f + (i % per) * 32, 38.f + (i / per) * 30 - up);
        }
        int by = 30 + rows * 30, bw = 90 + G.mpMax / 2;
        s.rect(26, by, bw + 4, 14, 0x120c1f, 1); s.rect(28, by + 2, bw, 10, 0x33234d, 1);
        int fw = (int)(bw * G.mp / G.mpMax);
        s.rect(28, by + 2, fw, 10, 0x277a96, 1); s.rect(28, by + 2, fw, 6, 0x44aeb0, 1); s.rect(28, by + 2, fw, 2, 0x86dcc0, 1);
        // coins, keys, chimes
        std::string n = std::to_string(G.coins);
        float nx = SW - 28 - s.width(n, 34);
        s.label(n, nx + s.width(n, 34) / 2, 26, 34, 0xfff3b0); coin(nx - 22, 38);
        if (G.keys) { s.blit(art("key", 34, 40, 17, 20, [](Canvas& c) { keyIcon(c); }), nx - 104, 40); s.label("x" + std::to_string(G.keys), nx - 74, 32, 20, 0xfff3b0); }
        for (int i = 0; i < 5; i++) s.blit(art("ci" + std::to_string(i) + (G.chimes > i ? "1" : "0"), 60, 60, 30, 30, [&](Canvas& c) { chimeIcon(c, i, G.chimes > i); }), SW - 150.f + i * 30, 76);
        // powers
        static const char* K[] = {"K", "L", "I"};
        int cost[] = {0, G.wears(CH_BERRY) ? 6 : 12, 25};
        for (int i = 0, X = 24; i < 1 + (G.chimes >= 1) + (G.chimes >= 2); i++, X += 76) {
            bool ok = G.mp >= cost[i] && !(i == 0 && G.dashCd > 0);
            box(X, SH - 78, 58, 54, ok ? 0xf4d9b0 : 0x62657d);
            float a = ok ? 1.f : .5f;
            if (i == 0) s.blit(art(G.chimes >= 3 ? "dash3" : "dash", 44, 44, 22, 22, [&](Canvas& c) { uint32_t q = G.chimes >= 3 ? 0xffd766 : 0x8fb4e3; for (int k = -1; k <= 1; k++) c.stroke(Path{{{-15.f + std::abs(k) * 5, k * 9.f}, {4.f - std::abs(k) * 3, k * 9.f}}}, q, 4); c.fill(Path{{{3, -13}, {18, 0}, {3, 13}}}, 0xffffff); }), X + 28.f, SH - 52, a);
            if (i == 1) s.blit(shotArt(SH_BUBBLE), X + 28.f, SH - 52, a);
            if (i == 2) s.spin(art("bomb", 80, 90, 40, 74, [](Canvas& c) { bellBomb(c); }), X + 28.f, SH - 34, 0, .75f, .75f, a);
            key(K[i], X + 52.f, SH - 44.f, i == 0 ? G.dashT > 0 : i == 1 ? G.bubCd > 0 : false);
        }
        if (G.chain > 2) { float p = std::max(0.f, G.chainT - 2.4f) * 40; s.label(std::to_string(G.chain), SW - 74.f, 150 - p, G.chain >= 20 ? 84 : 60, G.chain >= 20 ? 0xffd766 : G.chain >= 10 ? 0xf98a5e : 0xffffff); s.label("hits", SW - 74.f, 208, 20, 0xffdcd6); s.rect(SW - 110, 232, (int)(72 * std::max(0.f, G.chainT) / 2.6f), 4, 0xffd766, 1); }
        if (Foe* b = G.boss()) if (b->st != 99 && G.bossCard <= 0) {
            s.label(Game::bossName(b->k), SW / 2.f, SH - 78.f, 24, 0xfff0dc);
            int w = 608, X = SW / 2 - w / 2, fw2 = (int)((w - 8) * std::max(0.f, b->hp / b->max));
            s.rect(X, SH - 50, w, 22, 0x120c1f, 1); s.rect(X + 2, SH - 48, w - 4, 18, 0xf4d9b0, 1); s.rect(X + 4, SH - 46, w - 8, 14, 0x33234d, 1);
            uint32_t c1 = b->k == 'H' ? 0x5d3ca3 : 0xb8323f, c2 = b->k == 'H' ? 0x8a62cf : 0xe5574a, c3 = b->k == 'H' ? 0xb994ec : 0xf98a5e;
            s.rect(X + 4, SH - 46, fw2, 14, b->flash > .06f ? 0xffffff : c1, 1); if (b->flash <= .06f) { s.rect(X + 4, SH - 46, fw2, 8, c2, 1); s.rect(X + 4, SH - 46, fw2, 2, c3, 1); }
            for (float q : {.33f, .66f}) s.rect(X + 4 + (int)((w - 8) * q), SH - 46, 2, 14, 0x120c1f, 1);
        }
        if (G.hasGate && !G.solved) {
            int need = 0;
            std::string t;
            if (!G.foes.empty() || G.wave < G.waves.size()) t = G.waves.empty() ? "Clear the room" : "Wave " + std::to_string(std::min(G.waves.size() + 1, G.wave + 1)) + " of " + std::to_string(G.waves.size() + 1);
            else { for (auto& p : G.plates) need += !G.plateOn(p.first, p.second); if (need) t = std::to_string(need) + (need > 1 ? " paw plates left" : " paw plate left"); else if (G.melodyAt < (int)std::strlen(G.room->melody)) t = "Play the stone's song"; else t = "Ring the silent chimes"; }
            int w2 = (int)s.width(t, 20) + 44;
            box(SW / 2 - w2 / 2, 14, w2, 40); s.center(t, SW / 2.f, 27, 20, 0xfff0dc);
        }
        else if (G.tipAt >= 0 && G.banner <= 0 && !G.bossArea()) lesson(G);
    }
    void lesson(Game& G) {
        const Game::Tip& t = Game::tip(G.tipAt);
        bool ok = G.tipOk > 0;
        std::string k = t.keys;
        int keys = (int)k.size() * 32, w = (int)s.width(t.text, 20) + keys + 100, X = SW / 2 - w / 2, Y = 18;
        box(X, Y, w, 56, ok ? 0xb9d567 : 0xf4d9b0);
        for (size_t i = 0; i < k.size(); i++) key(std::string(1, k[i]), X + 36.f + i * 32, Y + 10.f, k.size() == 1 ? std::fmod(clk, .9f) < .25f : (size_t)(clk * 4) % k.size() == i);
        s.text(t.text, X + keys + 32.f, Y + 21.f, 20, 0xfff0dc);
        float cx = X + w - 38.f;
        if (ok) s.blit(art("tick", 40, 40, 20, 20, [](Canvas& c) { c.stroke(svg("M -11 0 L -3 9 L 12 -10"), 0x120c1f, 11); c.stroke(svg("M -11 0 L -3 9 L 12 -10"), 0xb9d567, 6); }), cx, Y + 27.f);
        else s.center(std::to_string(G.tipN) + "/" + std::to_string(t.times), cx, Y + 21.f, 20, 0xffd766);
    }
    void dialogue(Game& G) {
        const Game::Line& l = G.talk[std::min(G.talkAt, G.talk.size() - 1)];
        if (l.who != lastWho) { portraitT = 0; lastWho = l.who; }
        portraitT = std::min(1.f, portraitT + .09f);
        float e = 1 - (1 - portraitT) * (1 - portraitT);
        s.rect(0, 0, SW, SH, 0x120c1f, .45f);
        bool right = l.who == MOCHI || l.who == HUSH;
        size_t n = (size_t)(G.talkT * 45);
        bool talking = n < l.text.size();
        if (l.who >= 0) {
            warm(l.who, l.mood);
            float X = right ? SW - 270 + (1 - e) * 120 : 270 - (1 - e) * 120, Y = 262 + (1 - e) * 40;
            bool flap = talking && std::fmod(G.talkT, .2f) < .11f && l.text[std::min(n, l.text.size() - 1)] != '.', shut = !flap && std::fmod(clk, 3.3f) < .12f;
            s.blit(face(l.who, l.mood, shut, flap), X, Y + (int)(1.5f * std::sin(clk * 2)) * 2, e);
        }
        const int X0 = 130, Y0 = 516, W = 1020;
        box(X0, Y0, W, 172);
        if (l.who >= 0) {
            int w = (int)s.width(NAMES[l.who], 34) + 52, X = right ? X0 + W - 30 - w : X0 + 30;
            box(X, Y0 - 26, w, 48, 0xffd766);
            s.center(NAMES[l.who], X + w / 2.f, Y0 - 16.f, 34, 0xffd766);
        }
        float x = X0 + 44, y = Y0 + 46;  // word wrap
        size_t shown = 0;
        std::stringstream ss(l.text);
        std::string w;
        while (ss >> w) {
            if (x + s.width(w, 34) > X0 + W - 44) { x = X0 + 44; y += 34; }
            if (shown >= n) break;
            shade(w.substr(0, n - shown), x, y, 34, 0xfff0dc);
            x += s.width(w, 34) + 14; shown += w.size() + 1;
        }
        if (!talking) key("J", X0 + W - 44.f, Y0 + 124.f, std::fmod(clk, .8f) < .25f);
    }
    void menuBox(Game& G, int cx, int y, int w) {
        Menu& m = G.menu;
        bool shop = m.title == "Peach's Bakery";
        const int step = 38;
        int h = (int)m.items.size() * step + (m.title.empty() ? 40 : 96);
        box(cx - w / 2, y, w, h);
        int Y = y + 24;
        if (!m.title.empty()) { s.center(m.title, (float)cx, (float)Y, 34, 0xffd766); Y += 42; s.rect(cx - w / 2 + 24, Y - 6, w - 48, 2, 0x6e4f85, 1); Y += 12; }
        for (int i = 0; i < (int)m.items.size(); i++, Y += step) {
            auto& it = m.items[i];
            bool on = i == m.sel;
            if (on) { s.rect(cx - w / 2 + 16, Y - 10, w - 32, 34, 0x6e4f85, 1); s.blit(art("paw", 40, 40, 20, 20, [](Canvas& c) { c.fill(ell(0, 4, 8, 6.5f), 0xffaeb5); for (int k = -1; k <= 1; k++) c.fill(ell(k * 8.f, -5.f + std::abs(k) * 3, 3.4f, 4), 0xffaeb5); }), cx - w / 2 + 38.f + 3 * std::sin(clk * 6), Y + 7.f); }
            shade(it.label, cx - w / 2 + 60.f, (float)Y, 20, on ? 0xffffff : 0xdcb285);
            std::string v = it.value ? it.value() : shop && i < 5 ? (it.price < 0 ? "sold out" : std::to_string(it.price)) : "";
            if (!v.empty()) { float vw = s.width(v, 20); shade(v, cx + w / 2 - 32 - vw, (float)Y, 20, shop && (it.price < 0 || it.price > G.coins) ? 0x8f90a3 : 0xffd766); if (shop && it.price >= 0) coin(cx + w / 2 - 52 - vw, Y + 7.f); }
        }
        if (m.title.rfind("Charms", 0) == 0 && m.sel < (int)m.items.size() - 1) for (int i = 0; i < CHARM_N; i++) if (m.items[m.sel].label == CHARMS[i].name) { int bw = (int)s.width(CHARMS[i].text, 20) + 50; box(cx - bw / 2, y + h + 12, bw, 44); s.center(CHARMS[i].text, (float)cx, y + h + 27.f, 20, 0xfff0dc); }
    }
    // ---- full pages: controls, journal, fish book
    void page(Game& G) {
        s.rect(0, 0, SW, SH, 0x120c1f, .6f);
        box(150, 50, 980, 620);
        const char* title = G.page == PG_CONTROLS ? "Controls" : G.page == PG_JOURNAL ? "Journal" : "Fish book";
        s.center(title, SW / 2.f, 76, 46, 0xffd766); s.rect(190, 118, 900, 2, 0x6e4f85, 1);
        if (G.page == PG_CONTROLS) {
            auto dirs = [&](float X, float Y, const char* a, const char* b, const char* c, const char* d) { int q = (int)(clk * 2) % 4; key(a, X, Y, q == 0); key(b, X - 34, Y + 38, q == 1); key(c, X, Y + 38, q == 2); key(d, X + 34, Y + 38, q == 3); };
            dirs(270, 146, "W", "A", "S", "D"); s.text("or", 330, 178, 20, 0xdcb285); s.center("arrow keys", 430, 178, 20, 0xfff0dc);
            s.blit(cat(MOCHI, 2, F_RUN + (int)(clk * 9) % 8), 580, 224); shade("Walk", 660, 178, 34, 0xffffff);
            struct R { const char *a, *b, *name, *what; int need, pose; };
            static const R rows[] = {{"J", "Z", "Swing", "The third quick swing is strong. Also picks menu items.", 0, F_MID}, {"K", "Space", "Dash", "Short burst. Nothing hurts you during it. Crosses small gaps.", 0, F_DASH}, {"E", "Enter", "Use", "Talk, read, open, rest, fish.", 0, F_IDLE},
                                     {"L", "C", "Bubble", "Flies over water. Uses moon energy, the blue bar.", 1, F_WIND}, {"I", "V", "Bell Bomb", "Breaks cracked rock. Step back!", 2, F_HAPPY}, {"J", "hold", "Moon Spin", "Hold until you glow, then let go.", 4, F_END}, {"R", "", "Restart room", "Handy when a block gets stuck in a corner.", 0, F_IDLE}, {"Esc", "P", "Pause", "Journal, charms, volume. F11 switches full screen.", 0, F_IDLE}};
            float Y = 250;
            for (auto& r : rows) {
                bool got = G.state == ST_TITLE || G.chimes >= r.need;
                int w = key(r.a, 236, Y); if (*r.b) { if (!std::strcmp(r.b, "hold")) s.text("(hold)", 236 + w / 2.f + 14, Y + 8, 20, 0xdcb285); else key(r.b, 236 + w / 2.f + 14 + s.width(r.b, 20) / 2 + 10, Y); }
                shade(got ? r.name : "???", 370, Y + 6, 20, got ? 0xffd766 : 0x8f90a3); s.text(got ? r.what : "A chime will teach you this.", 560, Y + 6, 20, got ? 0xfff0dc : 0x8f90a3);
                Y += 44;
            }
        } else if (G.page == PG_JOURNAL) {
            shade(G.objective(), 200, 140, 34, 0xfff0dc);
            float Y = 196;
            for (int i = 0; i < QUEST_N; i++, Y += 62) {
                const Quest& q = QUESTS[i];
                std::string id = "q" + std::to_string(i);
                bool got = G.has(id), done = G.has(id + "done");
                int n = std::min(q.need, G.tally[q.count]);
                s.blit(cat(q.who, 0, done ? F_HAPPY : idle(q.who), .5f), 222, Y + 42, got || done ? 1 : .4f);
                shade(got || done ? q.name : std::string(NAMES[q.who]) + " may need something", 270, Y, 20, done ? 0xb9d567 : got ? 0xffd766 : 0x8f90a3);
                if (done) s.text(std::string("Done. ") + CHARMS[q.charm].name + ": " + CHARMS[q.charm].text, 270, Y + 24, 20, 0xdcb285);
                else if (got) { s.rect(270, (int)Y + 26, 304, 14, 0x120c1f, 1); s.rect(272, (int)Y + 28, 300 * n / q.need, 10, n >= q.need ? 0xb9d567 : 0xeda83f, 1); s.text(n >= q.need ? std::string("Go and see ") + NAMES[q.who] + "!" : std::to_string(n) + " of " + std::to_string(q.need), 590, Y + 26, 20, 0xfff0dc); }
            }
            int m = (int)G.played / 60;
            s.center("Kittens home " + std::to_string(G.kittens) + "/10     Longest streak " + std::to_string(G.tally["chain"]) + "     Monsters " + std::to_string(G.tally["kills"]) + "     Time " + std::to_string(m) + " min", SW / 2.f, 588, 20, 0xffaeb5);
        } else {
            for (int i = 0; i < FISH_N; i++) {
                int X = 190 + i % 4 * 228, Y = 140 + i / 4 * 150, n = G.tally["fish" + std::to_string(i)];
                box(X, Y, 216, 138, n ? 0xf4d9b0 : 0x62657d);
                s.blit(fishArt(i, n > 0), X + 108.f, Y + 44.f);
                s.center(n ? FISH[i].name : "???", X + 108.f, Y + 80.f, 20, n ? 0xffd766 : 0x8f90a3);
                static const char* where[] = {"Bellflower", "Petal Woods", "Seashell Shore", "Crystal Hollow", "Snowbell Peak", "Silent Shrine"};
                s.center(n ? "caught " + std::to_string(n) : where[FISH[i].area], X + 108.f, Y + 104.f, 20, 0xdcb285);
            }
        }
        key("J", SW / 2.f - 34, 626); s.text("Back", SW / 2.f - 8, 634, 20, 0xfff0dc);
    }
    void petals(float t, int n = 60) {
        for (int i = 0; i < n; i++) { float a = hash2(i, 1), b = hash2(i, 2), c = hash2(i, 3); petal(std::fmod(a * 1400 + 20000 - t * (30 + 40 * c) + 30 * std::sin(t + i), 1400.f) - 60, std::fmod(b * 800 + t * (35 + 30 * c), 800.f) - 40, t * 3 + i); }
    }
    const Spr& view(int kind) { std::string k = "vista" + std::to_string(kind); auto it = cache.find(k); return it != cache.end() ? it->second : cache[k] = vista(kind); }
    void stars() { for (int i = 0; i < 16; i++) if (std::sin(clk * 1.7f + i * 2.1f) > .5f) s.twinkle(hash2(i, 41) * SW, hash2(i, 42) * 260, 1, 0xc3dcf5); }
    void titleScreen(Game& G) {
        s.blit(view(VS_NIGHT), 0, 0);
        stars();
        bool blink = std::fmod(clk, 3.7f) < .13f;
        s.blit(art(blink ? "heroS" : "hero", 560, 760, 280, 270, [&](Canvas& c) { portrait(c, CAST[MOCHI], 0, false, blink); }, 1.16f), 984, 330 + (int)(2 * std::sin(clk * 1.4f)) * 2);
        petals(clk);
        s.blit(art("logo", 560, 210, 280, 0, [](Canvas& c) { c.move(-280, 0); logo(c); }), 380, 40 + (int)(2 * std::sin(clk * 1.1f)) * 2);
        s.label("and the Moon Bell", 380, 236, 40, 0xfff3b0);
        if (G.menu.open()) menuBox(G, 380, 306, 330);
        s.label("W/S or arrows to choose, J or Enter to pick", 380, 682, 20, 0xffdcd6);
    }
    // The opening: five moving pictures with a line of text under each.
    void intro(Game& G) {
        float t = G.introT;
        int p = G.introAt, sx = G.shake > .5f ? (int)(G.shake * std::sin(clk * 71)) : 0;
        auto bell = [&](float X, float Y, float sc, bool lit, float swing) { s.spin(art(lit ? "bell" : "bell0", 200, 220, 100, 50, [&](Canvas& c) { moonBell(c, lit); }), X, Y, swing, sc, sc); };
        if (p == 0) {
            s.blit(view(VS_DUSK), 0, -40);
            const float X = 520, Y = 560;
            s.blit(art("bigtower", 300, 330, 150, 300, [](Canvas& c) { bellTower(c); }, 1.75f), X, Y);
            bell(X, Y - 290, 1.5f, true, .3f * std::sin(t * 3.4f));
            for (int i = 0; i < 3; i++) { float k = std::fmod(t * .5f + i / 3.f, 1.f); s.ring(X, Y - 220, 60 + k * 560, 4, 0xfff3b0, 1 - k, .7f); }
            for (int i = 0; i < 4; i++) s.blit(cat(PEACH + i, i < 2 ? 2 : 2, idle(i + 1)), 170.f + i * 100 + (i > 1) * 360, 556, 1, i > 1);
        } else if (p == 1) {
            s.blit(view(VS_DAWN), 0, -40 + (int)std::max(0.f, 60 - t * 30));
            for (int i = 0; i < 6; i++) { float h = std::fabs(std::sin(t * 5 + i * 1.1f)); s.blit(cat(i, 0, h > .5f ? F_HAPPY : F_HAPPY2), 250.f + i * 156, 552 - h * 26); }
            petals(t, 40);
        } else if (p == 2) {
            s.rect(0, 0, SW, SH, 0x120c1f, 1);
            for (int i = 0; i < 9; i++) s.rect(i * 150 - 20 + (i & 1) * 14, 0, 120, 190 + (i * 37 % 30), 0x1f1633, 1);
            for (int i = 0; i < 9; i++) s.rect(i * 150 - 20 + (i & 1) * 14, 186 + (i * 37 % 30), 120, 4, 0x33234d, 1);
            for (int y = 95; y < 300; y++) for (int x = 0; x < PW; x++) { float c = 330 + (y - 95) * .12f, w = 26 + (y - 95) * .34f; if (std::fabs(x - c) < w && BAYER[y & 3][x & 3] < 7 - (y - 95) * .022f) s.px[(size_t)y * PW + x] = 0x33234d; }
            s.disc(690, 566, 130, 0x33234d, 1, .24f); s.disc(690, 562, 100, 0x4d3566, 1, .22f);
            s.blit(cat(HUSH, 0, std::fmod(t, 2.6f) < .4f ? F_BLINK : idle(0), 1.6f), 690, 570);
            for (int i = 0; i < 4; i++) { float k = std::fmod(t * .45f + i / 4.f, 1.f); s.ring(690, 40, 60 + k * 700, 3, 0x6e4f85, (1 - k) * .8f, .6f); }
            for (int i = 0; i < 14; i++) s.dot(hash2(i, 3) * SW + 20 * std::sin(t + i), std::fmod(hash2(i, 4) * 500 + t * 14, 520.f) + 80, 1, 0x6e4f85, 1);
        } else if (p == 3) {
            s.blit(view(VS_NIGHT), sx, -40);
            const float X = 500, Y = 408;
            static const uint32_t C[] = {0xffaeb5, 0x44aeb0, 0xb994ec, 0xc3dcf5, 0xffd766};
            if (t < 1.2f) { for (int i = 0; i < 3; i++) s.ring(X, Y, 120 * (1.2f - t) + i * 16, 4, 0xb994ec, .8f); s.spikes(X, Y, 30 + t * 60, clk * 3, 0xfff3b0, 0); }
            else for (int i = 0; i < 5; i++) {
                float k = std::min(1.f, (t - 1.2f) / 2.4f), a = -2.9f + i * .66f;
                for (int j = 0; j < 26; j++) { float q = k - j * .012f; if (q <= 0) break; float d = q * q * 900, px = X + std::cos(a) * d, py = Y + std::sin(a) * d * .8f - 120 * std::sin(PI * std::min(1.f, q)); if (j == 0) s.spikes(px, py, 34, clk * 6 + i, C[i], 0); else s.dot(px, py, 9 - j * .33f, C[i], 1 - j / 30.f); }
            }
            if (G.flash > .3f) s.rect(0, 0, SW, SH, 0xffffff, G.flash);
        } else {
            s.blit(view(VS_NIGHT), 260, -60);
            bool awake = t > 3.2f;
            for (int j = 0; j < PH; j++) for (int i = 0; i < PW; i++) { int u = std::abs(i - 455), v = j - 28; if (u > 128 || v < 0 || v > 190 || u < 2 || std::abs(v - 92) < 2) s.px[(size_t)j * PW + i] = u > 136 || v < -8 || v > 198 ? ((i / 40 + j / 14) & 1 ? 0x33234d : 0x1f1633) : 0x613a3f; }
            if (!awake) for (int i = 0; i < 3; i++) { float k = std::fmod(t * .5f + i / 3.f, 1.f); s.label("z", 560 + k * 60 + i * 8, 200 - k * 120, 34 + (i == 2) * 30, 0xc3dcf5, 1 - k); }
            else for (int i = 0; i < 3; i++) { float k = std::fmod(t * .6f + i / 3.f, 1.f); s.ring(900, 150, 30 + k * 300, 3, 0xfff3b0, 1 - k); }
            warm(MOCHI, 3); warm(MOCHI, 0);
            s.blit(face(MOCHI, awake ? 3 : 0, !awake), 400, awake ? 300 - 24 * std::max(0.f, 1 - (t - 3.2f) * 5) : 312 + (int)(2 * std::sin(t * 2)) * 2);
        }
        s.rect(0, 0, SW, 52, 0x120c1f, 1); s.rect(0, 566, SW, 154, 0x120c1f, 1);
        std::string l = INTRO[p].text;
        size_t half = l.size() < 56 ? l.size() : l.find(' ', l.size() / 2), n = (size_t)(t * 28);
        std::string a = l.substr(0, half), b = half < l.size() ? l.substr(half + 1) : "";
        s.text(a.substr(0, n), SW / 2.f - s.width(a, 34) / 2, b.empty() ? 624 : 602, 34, 0xfff0dc);
        if (n > a.size()) s.text(b.substr(0, n - a.size()), SW / 2.f - s.width(b, 34) / 2, 642, 34, 0xfff0dc);
        key("J", SW - 220.f, 684); s.text("Next", SW - 198.f, 692, 20, 0x8f90a3); key("Esc", SW - 112.f, 684); s.text("Skip", SW - 82.f, 692, 20, 0x8f90a3);
        float fade = std::min({1.f, t * 2.5f, (INTRO[p].secs - t) * 2.5f});
        if (fade < 1 && p != 3) for (int y = 0; y < PH; y++) for (int x = 0; x < PW; x++) if (!Screen::keep(x, y, fade)) s.px[(size_t)y * PW + x] = 0x120c1f;
    }
    void credits(Game& G) {
        s.blit(view(VS_DAWN), 0, 0);
        float f = G.finaleT;
        for (int i = 0; i < CAST_N; i++) { float X = std::fmod(f * 62 - i * 118 + 4000 * 1.f, 1500.f) - 110; s.blit(cat(i, 2, F_RUN + (int)(clk * 9 + i) % 8), X, 700); }
        petals(clk, 40);
        static const char* L[] = {"*Mochi and the Moon Bell", "", "Morning came back to Bellflower,", "a little softer than before.", "", "*The Bell Keepers", "Mochi, apprentice of the bell", "Luna, voice of the bell", "Hush, who can finally be heard", "", "*The Village", "Peach, baker of nine moon buns", "Yoru, keeper of careful spells", "Hazel, librarian to ten kittens", "Yuki, builder of bigger dojos", "Kuro, awake at least once", "",
                                  "*Also Starring", "The Grand Pudding", "Captain Clawdia", "Digby the Loud", "Madame Hoot", "", "*Made From Scratch", "Every picture is drawn by code.", "Every note is played by code.", "No engine, no libraries, no asset files.", "", "", "*Thank you for playing!"};
        int n = 0, N = (int)(sizeof L / sizeof *L);
        float Y = SH + 20 - f * 40;
        if (f > 40) Y = std::max(Y, 200.f - (N - 1) * 46);
        for (auto l : L) { float y = Y + n++ * 46; if (y > -50 && y < 560 && *l) s.label(*l == '*' ? l + 1 : l, SW / 2.f, y, *l == '*' ? 46 : 34, *l == '*' ? 0xffd766 : 0xffffff, std::clamp((560 - y) / 60, 0.f, 1.f)); }
        if (f > 48) {
            box(300, 280, 680, 130);
            s.center("Time " + std::to_string((int)G.played / 60) + " min    Kittens " + std::to_string(G.kittens) + "/10    Fish " + std::to_string(G.tally["kinds"]) + "/12    Naps " + std::to_string(G.naps), SW / 2.f, 312, 20, 0xfff0dc);
            if (f > 58) { key("J", SW / 2.f - 80, 356); s.text("Back to the title", SW / 2.f - 56, 364, 20, 0xffd766); }
        }
    }
    void frame(Game& G) {
        clk = (float)G.clock;
        if (G.state == ST_TITLE) titleScreen(G);
        else if (G.state == ST_INTRO) intro(G);
        else if (G.state == ST_CREDITS) credits(G);
        else {
            world(G);
            if (G.talk.empty()) lastWho = -2;
            bool plain = G.talk.empty() && !G.menu.open() && !G.page;
            if (G.state != ST_FINALE && plain) {
                guide(G, (int)G.camX, (int)G.camY);
                if (G.state == ST_PLAY) hud(G);
                if (G.banner > 0) {
                    float a = std::min({1.f, G.banner * 2, (3.4f - G.banner) * 3});
                    float w = s.width(G.bannerText, 60) / 2 + 26;
                    s.label(G.bannerText, SW / 2.f, 140, 60, 0xfff3b0, a);
                    for (int k = -1; k <= 1; k += 2) { s.line(SW / 2 + k * w, 162, SW / 2 + k * (w + 90 * a), 162, 0xffd766, a); s.twinkle(SW / 2 + k * w, 162, 2, 0xffd766); }
                    if (!G.bannerSub.empty()) s.label(G.bannerSub, SW / 2.f, 206, 20, 0xffffff, a);
                }
                if (G.bossCard > 0) if (Foe* b = G.boss()) {
                    float k = std::min({1.f, G.bossCard * 4, (2.6f - G.bossCard) * 5});
                    s.rect(0, 0, SW, (int)(84 * k), 0x120c1f, 1); s.rect(0, SH - (int)(150 * k), SW, 150, 0x120c1f, 1);
                    if (k > .9f) { s.center(Game::bossName(b->k), SW / 2.f, SH - 116, 84, 0xffd766); s.center(b->k == 'P' ? "Wobbles with royal dignity" : b->k == 'C' ? "Terror of the tide pools" : b->k == 'M' ? "Cannot hear you over the drill" : b->k == 'O' ? "Would like some peace, please" : "The cat under the tower", SW / 2.f, SH - 46, 20, 0xffdcd6); }
                }
            }
            if (!G.talk.empty()) dialogue(G);
            if (G.menu.open() && !G.page) {
                bool p = G.menu.title == "Paused";
                s.rect(0, 0, SW, SH, 0x120c1f, .5f); menuBox(G, SW / 2, p ? 108 : 140, p ? 480 : 600);
                if (p) s.label(G.objective(), SW / 2.f, 60, 34, 0xfff3b0); else if (G.menu.title == "Peach's Bakery") { coin(SW / 2.f - 30, 106); s.label(std::to_string(G.coins), SW / 2.f + 14, 94, 34, 0xfff3b0); }
            }
            if (G.state == ST_DEAD) { s.rect(0, 0, SW, SH, 0x120c1f, std::min(.7f, std::fabs(G.finaleT))); if (G.finaleT > .6f) { s.label("Mochi needs a catnap", SW / 2.f, 250, 60, 0xffaeb5); key("J", SW / 2.f - 92, 330); s.label("Try this room again", SW / 2.f + 30, 338, 20, 0xffffff); } }
        }
        if (G.page) page(G);
        if (G.iris < 1) wipe(G);
    }
    // Cat-head shaped iris.
    void wipe(Game& G) {
        bool in = G.state == ST_PLAY || G.state == ST_DEAD;
        float X = in ? G.x - G.camX : SW / 2.f, Y = in ? G.y - 40 - G.camY : SH / 2.f, r = G.iris * G.iris * 1000;
        for (int y = 0; y < PH; y++) for (int x = 0; x < PW; x++) {
            float dx = std::fabs(x * 2 - X), dy = y * 2 - Y;
            bool ok = dx * dx + dy * dy < r * r;
            if (!ok && dy < 0) { float u = dx / std::max(1.f, r), v = -dy / std::max(1.f, r); ok = u > .22f && u < .95f && v < .2f + 1.25f * (u < .72f ? u * 1.45f : (0.95f - u) * 4.2f) && v > 0; }
            if (!ok) s.px[(size_t)y * PW + x] = 0x120c1f;
        }
    }
};
