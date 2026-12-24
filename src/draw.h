// Draws the game: rooms, characters, lighting, menus.
#pragma once
#include "game.h"

struct Prop { const Spr* s; float x, y; bool flip; };

struct View {
    Screen s;
    Backdrop bg;
    std::vector<Prop> props;
    std::vector<std::tuple<float, float, float, Col>> lamps;
    std::map<std::string, Spr> cache;
    std::vector<uint32_t> title, dawn;
    float portraitT = 0;
    int lastWho = -2, lastMood = -1;

    template <class F> const Spr& art(const std::string& k, float w, float h, float ox, float oy, F fn, float sc = 1) {
        auto it = cache.find(k);
        if (it != cache.end()) return it->second;
        return cache[k] = bake(w, h, ox, oy, sc, fn);
    }
    // frame 0 idle, 1-8 walking, 9 blink, 10 swinging
    const Spr& cat(int who, int dir, int frame, float sc = .92f) {
        return art("cat" + std::to_string(who) + "," + std::to_string(dir) + "," + std::to_string(frame) + (sc != .92f ? "b" : ""), 130, 160, 65, 140, [&](Canvas& c) {
            chibi(c, CAST[who], dir, frame >= 1 && frame <= 8 ? (frame - 1) * PI / 4 + .01f : 0, frame == 9, frame == 10); }, sc);
    }
    const Spr& glow() { return art("glow", 128, 128, 64, 64, [](Canvas& c) { c.fill(ell(0, 0, 62, 62), rad({0, 0}, 62, hex(0xffffff, .8f), hex(0xffffff, 0))); }); }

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
        return cat(HUSH, 0, f.st >= 2 && f.st < 9 ? 10 : 0, 1.25f);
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
    const Spr& face(int who, int mood) {
        return art("face" + std::to_string(who) + "," + std::to_string(mood), 560, 560, 280, 270, [&](Canvas& c) { portrait(c, CAST[who], mood, who == MOCHI && mood <= 1); }, .95f);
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
                props.push_back({p, px, py, h * 1000 - (int)(h * 1000) > .5f});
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
            else { float dx = G.x - (i * T + 32), dy = G.y - (j * T + 32); bool close = std::hypot(dx, dy) < 200; int d = close && std::fabs(dx) > std::fabs(dy) * 1.4f ? (dx > 0 ? 2 : 3) : close && dy < -30 ? 1 : 0; bool bl = d == 0 && std::fmod(clk + w * .7f, 3.4f) < .13f; const Spr& p = cat(w, d == 3 ? 2 : d, bl ? 9 : 0); s.spin(p, X, Y, 0, d == 3 ? -1.f : 1.f, 1 + .012f * std::sin(clk * 2.6f + w)); }
            break; }
        }
    }

    void world(Game& G) {
        if (G.roomDirty || bg.px.empty()) build(G);
        int area = G.room->area;
        float clk = (float)G.clock, sh = G.shake;
        int cx = (int)std::floor(G.camX + (sh > .5f ? sh * std::sin(clk * 71) : 0)), cy = (int)std::floor(G.camY + (sh > .5f ? sh * std::cos(clk * 83) : 0));
        cx = std::clamp(cx, 0, std::max(0, bg.w - SW)); cy = std::clamp(cy, 0, std::max(0, bg.h - SH));
        for (int y = 0; y < SH; y++) std::copy_n(&bg.px[(size_t)(y + cy) * bg.w + cx], SW, &s.px[(size_t)y * SW]);
        int i0 = cx / T, i1 = std::min(G.gw - 1, (cx + SW) / T), j0 = cy / T, j1 = std::min(G.gh - 1, (cy + SH) / T);

        // moving glints on water, painted plates
        const Spr& gl = art("glint", 60, 14, 30, 7, [](Canvas& c) { c.stroke(svg("M -26 1 Q 0 -5 26 1"), 0xffffff, 3.6f, 1); });
        for (int j = j0; j <= j1; j++) for (int i = i0; i <= i1; i++) if (G.at(i, j) == '~') {
            float h = hash2(i * 3, j * 7), p = clk * .7f + h * 6.28f, a = std::sin(p);
            if (a > 0 && h < .6f) s.blit(gl, i * T - cx + 32 + (hash2(i, j) - .5f) * 30 + std::cos(p) * 12, j * T - cy + 20 + h * 40, a * .65f);
        }
        for (auto& p : G.plates) { bool on = G.plateOn(p.first, p.second); s.blit(art(on ? "pl1" : "pl0", 64, 64, 32, 32, [&](Canvas& c) { plate(c, on); }), p.first * T + 32 - cx, p.second * T + 32 - cy); }

        for (auto& z : G.zones) {
            float k = z.t / z.dur, X = z.x - cx, Y = z.y - cy;
            uint32_t col = z.mine ? 0xffe07a : z.kind == 2 ? 0xb070ff : 0xff4f6a;
            if (z.mine && k < .55f) continue;
            s.disc(X, Y, z.r, col, .16f + .10f * std::sin(clk * 22), .72f); s.disc(X, Y, z.r * k, col, .28f, .72f); s.ring(X, Y, z.r, 3, 0xffffff, .8f, .72f);
        }
        for (auto& r : G.rings) if (r.max < 1500) { float f = 1 - r.r / r.max; s.ring(r.x - cx, r.y - cy, r.r, 13, area == 5 ? 0xb89cff : 0xfff0c0, .35f + f * .3f, .9f); s.ring(r.x - cx, r.y - cy, r.r, 5, 0xffffff, .5f + f * .5f, .9f); }

        // everything that stands on the floor, back to front
        std::vector<std::pair<float, std::function<void()>>> d;
        for (auto& p : props) {
            float X = p.x - cx, Y = p.y - cy;
            if (X < -180 || X > SW + 180 || Y < -10 || Y > SH + 300) continue;
            const Prop* q = &p;
            // fade scenery that hides the player
            bool hide = G.y < p.y && G.y > p.y - q->s->h * .75f && std::fabs(G.x - p.x) < q->s->w * .36f && q->s->h > 120;
            d.push_back({p.y, [=] { s.blit(*q->s, X, Y, hide ? .5f : 1, q->flip); }});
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
                if (f->k == 'H') for (int i = 0; i < 3; i++) s.spin(glow(), X, Y - 60 - f->z, 0, 1.7f + .2f * std::sin(clk * 3 + i * 2), 1.9f, .16f, 0xff7a4cff);
                s.spin(p, X, Y - f->z, lean, flip * (1 + f->sq) * k, (1 - f->sq) * k, f->alpha, f->flash > 0 ? 0xd0ffffff : f->st == 1 && std::strchr("cbpx", f->k) && std::sin(clk * 40) > 0 ? 0x70ff4060 : 0);
                if (!f->boss && f->hp < f->max) { int w = 40; s.rect((int)X - w / 2 - 2, (int)(Y - f->z) - (f->k == 'g' ? 142 : 88), w + 4, 8, 0x2a1838, .8f); s.rect((int)X - w / 2, (int)(Y - f->z) - (f->k == 'g' ? 140 : 86), (int)(w * f->hp / f->max), 4, 0xff7f9c, 1); }
            }});
        }
        for (auto& sh0 : G.shots) { const Shot* q = &sh0; d.push_back({q->y + 24, [=] { float a = std::atan2(q->vy, q->vx); s.disc(q->x - cx, q->y + 20 - cy, 9, 0x1a1030, .25f, .4f); s.spin(shotArt(q->kind), q->x - cx, q->y - cy, q->kind == SH_ICE || q->kind == SH_FEATHER || q->kind == SH_CRYSTAL ? a : 0, 1, 1); }}); }
        if (G.state != ST_FINALE || true) d.push_back({G.y, [&, cx, cy] { player(G, cx, cy); }});
        if (G.state == ST_FINALE) {
            static const struct { int who; float x, y; int dir; } C[] = {{HUSH, 21.0f, 8.2f, 1}, {PEACH, 14.2f, 8.9f, 2}, {YORU, 24.2f, 8.9f, 3}, {HAZEL, 15.3f, 10.3f, 2}, {YUKI, 23.0f, 10.4f, 3}, {KURO, 25.4f, 10.1f, 3}, {LUNA, 19.5f, 6.9f, 0}};
            for (auto& q : C) { float bob = G.finaleT > 0 ? std::fabs(std::sin(clk * 6 + q.who)) * 12 : 0; auto k = q; d.push_back({q.y * T, [=] { const Spr& p = cat(k.who, k.dir == 3 ? 2 : k.dir, 0); if (k.who == LUNA) s.spin(glow(), k.x * T - cx, k.y * T - 60 - cy, 0, 1.8f, 1.8f, .5f, 0xfffff0b0); s.blit(p, k.x * T - cx, k.y * T - bob - cy, k.who == LUNA ? .85f : 1, k.dir == 3); }}); }
        }
        std::stable_sort(d.begin(), d.end(), [](auto& a, auto& b) { return a.first < b.first; });
        for (auto& f : d) f.second();

        lights(G, cx, cy);
        for (auto& r : G.rings) if (r.max > 1500) { float f = 1 - r.r / r.max; s.ring(r.x - cx, r.y - cy, r.r, 26, 0xfff0b0, .30f * f); s.ring(r.x - cx, r.y - cy, r.r, 7, 0xffffff, .7f * f); }
        weather(G, cx, cy);
        for (auto& p : G.parts) {
            float k = p.life / p.max, X = p.x - cx, Y = p.y - cy;
            if (p.kind == 0) s.dot(X, Y, p.size * (1 + k), p.col, k * .9f, true), s.dot(X, Y, p.size * k * .6f, p.col, k);
            else if (p.kind == 1) s.dot(X, Y, p.size * k, p.col, 1);
            else s.spin(art("spark", 32, 32, 16, 16, [](Canvas& c) { star(c, 0, 0, 14, hex(0xffffff)); }), X, Y, p.life * 4, p.size * k / 9, p.size * k / 9, 1, 0xff000000 | p.col);
        }
        for (auto& p : G.pops) s.label(p.s, p.x - cx, p.y - cy - 34 * std::min(1.f, p.t * 2.5f), p.s.size() < 3 ? 21 : 22, p.col, std::min(1.f, (1.5f - p.t) * 2.5f));
        prompt(G, cx, cy);
    }

    void player(Game& G, int cx, int cy) {
        float X = G.x - cx, Y = G.y - cy, clk = (float)G.clock;
        int d = G.dir == 3 ? 2 : G.dir, fr = 0;
        bool flip = G.dir == 3;
        if (G.fallT > 0) { float k = G.fallT / .55f; s.spin(cat(MOCHI, d, 0), X, Y - 30 + (1 - k) * 40, (1 - k) * 7, k, k, k); return; }
        for (auto& q : G.ghosts) s.blit(cat(MOCHI, d, 2), q.first.x - cx, q.first.y - cy, q.second * 1.5f, flip, G.chimes >= 3 ? 0xc0ffe88a : 0xa0ff9dc8);
        if (G.happyT > 0 && G.dashT <= 0) { d = 0; flip = false; fr = 9; Y -= std::fabs(std::sin(clk * 9)) * 12; }
        else if (G.atkT > 0 || G.spinT > 0) fr = 10;
        else if (G.walk > 0) fr = 1 + (int)(G.walk * 1.35f) % 8;
        else if (d == 0 && std::fmod(clk, 3.1f) < .13f) fr = 9;
        if (G.spinT > 0) { static const int S[] = {0, 2, 1, 3}; int q = S[(int)(clk * 20) % 4]; d = q == 3 ? 2 : q; flip = q == 3; }
        float a = G.inv > 0 && G.spinT <= 0 && G.state == ST_PLAY && std::fmod(clk, .16f) < .08f && G.roomT > 1 ? .35f : 1;
        float sq = G.dashT > 0 ? .1f : G.walk > 0 || G.happyT > 0 ? 0 : .014f * std::sin(clk * 3);
        const Spr& p = cat(MOCHI, d, fr);
        const Spr& arc = art("arc", 160, 160, 60, 80, [](Canvas& c) { slashArc(c, 0xffa8cc); });
        const Spr& arcGold = art("arcG", 160, 160, 60, 80, [](Canvas& c) { slashArc(c, 0xffd860); });
        auto slash = [&] {
            float k = 1 - G.atkT / .24f, sweep = (G.swing == 1 ? 1.f : -1.f) * (1.1f - 2.2f * k);
            s.spin(G.swing == 2 ? arcGold : arc, X, Y - 28, G.face + sweep * .7f, G.swing == 2 ? 1.45f : 1.2f, (G.swing == 1 ? -1.f : 1.f) * (G.swing == 2 ? 1.45f : 1.2f), std::sin(PI * std::min(1.f, k * 1.05f)));
        };
        if (G.atkT > 0 && G.dir == 1) slash();
        s.spin(p, X, Y, G.state == ST_DEAD ? std::min(1.45f, G.finaleT * 4) : 0, flip ? -1 - sq : 1 + sq, 1 - sq, a, G.charge >= .7f ? (std::sin(clk * 24) > 0 ? 0x90fff0a0 : 0) : 0);
        if (G.atkT > 0 && G.dir != 1) slash();
        if (G.spinT > 0) for (int i = 0; i < 3; i++) s.spin(arcGold, X, Y - 26, (float)(G.spinT * 26 + i * 2.1f), 1.75f, 1.5f, std::min(1.f, G.spinT * 5));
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
        for (int y = 0; y < Screen::LH; y++) for (int x = 0; x < Screen::LW; x++) {  // vignette
            float u = x / (float)Screen::LW - .5f, v = y / (float)Screen::LH - .5f, k = 1 - std::max(0.f, (u * u * 1.1f + v * v * 1.3f) - .16f) * 1.1f;
            int i = y * Screen::LW + x; s.lr[i] *= k; s.lg[i] *= k; s.lb[i] *= k;
        }
        s.applyLight((G.room->area == 4 ? 1.03f : 1.16f) + G.flash * .8f);
    }
    void weather(Game& G, int cx, int cy) {
        int area = G.room->area;
        float t = (float)G.clock;
        int n = area == 4 ? 110 : area == 3 ? 40 : area == 2 ? 24 : 46;
        const Spr& petal = art("petal", 16, 12, 8, 6, [](Canvas& c) { c.fill(ell(0, 0, 6, 3.6f), 0xffd3e1); c.fill(ell(-1, -1, 3.5f, 1.8f), 0xffffff); });
        for (int i = 0; i < n; i++) {
            float a = hash2(i, 1), b = hash2(i, 2), c = hash2(i, 3), par = .6f + c * .7f;
            auto wrap = [](float v, float m) { v = std::fmod(v, m); return v < 0 ? v + m : v; };
            if (area < 2) s.spin(petal, wrap(a * 1400 - t * (30 + 40 * c) + 30 * std::sin(t + i) - cx * par, 1400) - 60, wrap(b * 800 + t * (35 + 30 * c) - cy * par, 800) - 40, t * (1 + c) + i, 1, .5f + .5f * std::sin(t * 2 + i), .85f);
            else if (area == 4) s.dot(wrap(a * 1400 - t * (20 + 60 * c) + 20 * std::sin(t * 1.3f + i) - cx * par, 1400) - 60, wrap(b * 800 + t * (60 + 70 * c) - cy * par, 800) - 40, 1.5f + c * 2.6f, 0xffffff, .85f);
            else { float al = .35f + .35f * std::sin(t * 1.6f + i * 2); uint32_t col = area == 2 ? 0xfff4c0 : area == 3 ? 0x8ff0ff : 0xc8a8ff; s.dot(wrap(a * 1400 + 40 * std::sin(t * .5f + i) - cx * par, 1400) - 60, wrap(b * 800 - t * (area == 5 ? 26 : 9) - cy * par, 800) - 40, 4 + c * 5, col, al, true); }
        }
    }
    void prompt(Game& G, int cx, int cy) {
        if (G.state != ST_PLAY || !G.talk.empty() || G.menu.open() || G.irisDir) return;
        int t = G.target();
        if (t < 0) return;
        char c = G.at(t % G.gw, t / G.gw);
        const char* w = c == 'N' ? (Game::whoIs(G.npcOf(t)) < 0 ? "Read" : "Talk") : c == 'C' ? "Open" : c == 'Z' ? "Listen" : c == 'H' ? "Rest" : "Unlock";
        float X = (t % G.gw) * T + 32.f - cx, Y = (t / G.gw) * T - (c == 'N' && Game::whoIs(G.npcOf(t)) >= 0 ? 76.f : 58.f) - cy + 3 * std::sin((float)G.clock * 5);
        std::string l = std::string("E  ") + w;
        float wd = s.width(l, 18, true) + 28;
        panel((int)(X - wd / 2), (int)Y, (int)wd, 34);
        s.center(l, X, Y + 9, 18, 0xa8487a, 1, true);
    }

    // ------------------------------------------------------------ interface
    void panel(int x, int y, int w, int h, float alpha = .96f) {
        const Spr& p = art("panel" + std::to_string(w) + "x" + std::to_string(h), (float)w + 16, (float)h + 20, 8, 6, [&](Canvas& c) {
            float r = std::min(28.f, h * .42f);
            c.fill(rrect(2, 5, (float)w, (float)h, r), hex(0x1c1030, .4f), 5);
            c.shape(rrect(0, 0, (float)w, (float)h, r), lin({0, 0}, {0, (float)h}, 0xfffaf5, 0xffe6ee), INK, 6);
            if (h > 60) c.outline(rrect(8, 8, w - 16.f, h - 16.f, r - 6), hex(0xffc8da), 3);
        });
        s.blit(p, (float)x, (float)y, alpha);
    }
    void hud(Game& G) {
        int hearts = G.hpMax / 2, per = 10, rows = (hearts + per - 1) / per, w = std::min(hearts, per) * 34 + 30;
        panel(20, 16, std::max(w, 200), 40 + rows * 32);
        for (int i = 0; i < hearts; i++) {
            int f = std::clamp(G.hp - i * 2, 0, 2);
            float k = G.hp <= 3 && f ? 1 + .1f * std::sin((float)G.clock * 10) : 1;
            s.spin(art("hh" + std::to_string(f), 44, 44, 22, 22, [&](Canvas& c) { heartIcon(c, 12.5f, f); }), 52.f + (i % per) * 34, 42.f + (i / per) * 32, 0, k, k);
        }
        int by = 34 + rows * 32, bw = std::max(w, 200) - 34;
        s.rect(36, by - 6, bw, 12, 0x43263f, 1);
        int fw = (int)((bw - 4) * G.mp / G.mpMax);
        s.rect(38, by - 4, fw, 8, 0x5ed0e8, 1); s.rect(38, by - 4, fw, 3, 0xd8f8ff, .8f);
        // coins, keys, kittens
        panel(SW - 172, 16, 152, 44);
        s.blit(art("lcoin", 34, 34, 17, 17, [](Canvas& c) { fishCoin(c); }), SW - 146, 38); s.text(std::to_string(G.coins), SW - 126, 29, 19, 0x8a4a78, 1, true);
        if (G.keys) { s.blit(art("key", 34, 40, 17, 20, [](Canvas& c) { keyIcon(c); }), SW - 62, 36); s.text(std::to_string(G.keys), SW - 46, 29, 19, 0x8a4a78, 1, true); }
        panel(SW - 172, 66, 152, 40, .8f);
        for (int i = 0; i < 5; i++) s.blit(art("ci" + std::to_string(i) + (G.chimes > i ? "1" : "0"), 60, 60, 30, 30, [&](Canvas& c) { chimeIcon(c, i, G.chimes > i); }), SW - 153.f + i * 28, 86);
        // powers
        static const char* K[] = {"K", "L", "I"}; static const char* N[] = {"Dash", "Bubble", "Bomb"};
        int cost[] = {0, 12, 25};
        for (int i = 0, X = 24; i < 1 + (G.chimes >= 1) + (G.chimes >= 2); i++, X += 74) {
            bool ok = G.mp >= cost[i] && !(i == 0 && G.dashCd > 0);
            panel(X, SH - 92, 64, 58, ok ? .92f : .45f);
            if (i == 0) s.spin(art("spark", 32, 32, 16, 16, [](Canvas& c) { star(c, 0, 0, 14, hex(0xffffff)); }), X + 32.f, SH - 68, 0, 1.2f, 1.2f, 1, 0xff000000 | (G.chimes >= 3 ? 0xffb020 : 0x7ac0f0));
            if (i == 1) s.spin(shotArt(SH_BUBBLE), X + 32.f, SH - 68, 0, .9f, .9f);
            if (i == 2) s.spin(art("bomb", 80, 90, 40, 74, [](Canvas& c) { bellBomb(c); }), X + 32.f, SH - 52, 0, .72f, .72f);
            s.label(K[i], X + 54.f, SH - 52.f, 15, 0xffffff); s.label(N[i], X + 32.f, SH - 24.f, 13, 0xffffff);
        }
        if (Foe* b = G.boss()) if (b->k && b->st != 99) {
            s.label(Game::bossName(b->k), SW / 2.f, SH - 84.f, 26, 0xffffff);
            s.rect(SW / 2 - 304, SH - 48, 608, 20, 0x2a1838, .9f);
            int fw2 = (int)(600 * std::max(0.f, b->hp / b->max));
            s.rect(SW / 2 - 300, SH - 44, fw2, 12, b->k == 'H' ? 0xa070ff : 0xff5c82, 1); s.rect(SW / 2 - 300, SH - 44, fw2, 4, 0xffffff, .4f);
            for (float q : {.33f, .66f}) s.rect(SW / 2 - 300 + (int)(600 * q), SH - 48, 3, 20, 0x2a1838, .9f);
        }
        if (!G.hasGate || G.solved) return;
        int need = 0;
        std::string t;
        if (!G.foes.empty() || G.wave < G.waves.size()) t = G.waves.empty() ? "Clear the room" : "Wave " + std::to_string(std::min(G.waves.size() + 1, G.wave + 1)) + " of " + std::to_string(G.waves.size() + 1);
        else { for (auto& p : G.plates) need += !G.plateOn(p.first, p.second); if (need) t = std::to_string(need) + (need > 1 ? " paw plates left" : " paw plate left"); else if (G.melodyAt < (int)std::strlen(G.room->melody)) t = "Play the stone's song"; else t = "Ring the silent chimes"; }
        if (!t.empty()) { float w2 = s.width(t, 18, true) + 40; panel((int)(SW / 2 - w2 / 2), 16, (int)w2 / 4 * 4, 38, .9f); s.center(t, SW / 2.f, 27, 18, 0xa8487a, 1, true); }
    }
    void dialogue(Game& G) {
        const Game::Line& l = G.talk[std::min(G.talkAt, G.talk.size() - 1)];
        if (l.who != lastWho) { portraitT = 0; lastWho = l.who; }
        portraitT = std::min(1.f, portraitT + .09f);
        float e = 1 - (1 - portraitT) * (1 - portraitT);
        for (int y = 0; y < SH; y++) { float a = .15f + .35f * y / SH; for (int x = 0; x < SW; x++) Screen::mixPx(s.px[(size_t)y * SW + x], 0x1c1236, a); }
        bool right = l.who == MOCHI || l.who == HUSH;
        size_t n = (size_t)(G.talkT * 45);
        if (l.who >= 0) {
            float bob = n < l.text.size() ? 3 * std::sin((float)G.clock * 16) : 0, X = right ? SW - 290 + (1 - e) * 200 : 290 - (1 - e) * 200;
            if (l.who == LUNA) s.spin(glow(), X, 250, 0, 5, 5, .5f, 0xfffff0b0);
            if (l.who == HUSH) s.spin(glow(), X, 250, 0, 5, 5, .4f, 0xff8050ff);
            s.blit(face(l.who, l.mood), X, 262 + bob, e);
        }
        panel(60, 520, 1160, 168);
        if (l.who >= 0) {
            float w = s.width(NAMES[l.who], 25, true) + 64, X = right ? SW - 100 - w : 100;
            s.blit(art("tag" + std::to_string((int)w), w + 12, 64, 6, 6, [&](Canvas& c) { c.shape(rrect(0, 0, w, 50, 25), lin({0, 0}, {0, 50}, 0xff8fb0, 0xe85c88), INK, 6); }), X, 494);
            s.center(NAMES[l.who], X + w / 2, 506, 25, 0xffffff, 1, true);
        }
        // word wrap
        float x = 108, y = 566;
        size_t shown = 0;
        std::stringstream ss(l.text);
        std::string w;
        while (ss >> w) {
            if (x + s.width(w, 26) > 1165) { x = 108; y += 42; }
            if (shown >= n) break;
            s.text(w.substr(0, n - shown), x, y, 26, 0x5a3355);
            x += s.width(w + " ", 26); shown += w.size() + 1;
        }
        if (n >= l.text.size()) s.spin(art("lheart2", 44, 44, 22, 22, [](Canvas& c) { heart(c, 0, 0, 12, 0xf0668c); }), 1184, 654 + 4 * std::sin((float)G.clock * 6), 0, 1, 1);
    }
    void menuBox(Game& G, int cx, int y, int w) {
        Menu& m = G.menu;
        bool shop = m.title == "Peach's Bakery";
        int h = (int)m.items.size() * 46 + (m.title.empty() ? 34 : 92);
        panel(cx - w / 2, y, w, h);
        int Y = y + 22;
        if (!m.title.empty()) { s.center(m.title, (float)cx, (float)Y + 4, 30, 0xe0588a, 1, true); Y += 58; }
        for (int i = 0; i < (int)m.items.size(); i++, Y += 46) {
            auto& it = m.items[i];
            if (i == m.sel) { s.rect(cx - w / 2 + 22, Y - 10, w - 44, 40, 0xffb0cc, .55f); s.blit(art("paw", 40, 40, 20, 20, [](Canvas& c) { c.fill(ell(0, 4, 8, 6.5f), 0xe0588a); for (int k = -1; k <= 1; k++) c.fill(ell(k * 8.f, -5.f + std::abs(k) * 3, 3.4f, 4), 0xe0588a); }), cx - w / 2 + 46.f, Y + 9.f); }
            s.text(it.label, cx - w / 2 + 70.f, (float)Y, 22, 0x5a3355, 1, i == m.sel);
            std::string v = it.value ? it.value() : shop && i < 4 ? (it.price < 0 ? "sold out" : std::to_string(it.price)) : "";
            if (!v.empty()) { float vw = s.width(v, 22, true); s.text(v, cx + w / 2 - 40 - vw, (float)Y, 22, shop && (it.price < 0 || it.price > G.coins) ? 0xb8a0b0 : 0xa8487a, 1, true); if (shop && it.price >= 0) s.blit(art("lcoin", 34, 34, 17, 17, [](Canvas& c) { fishCoin(c); }), cx + w / 2 - 58 - vw, Y + 9.f); }
        }
    }
    static void vista(Canvas& c, bool morning) {
        c.fill(rrect(0, 0, 1280, 720, 0), morning ? lin({0, 0}, {0, 560}, 0x6fb8f0, 0xffd8c0) : lin({0, 0}, {0, 620}, 0x2c2468, 0xf09ab8));
        float sx = morning ? 640 : 300, sy = morning ? 430 : 200;
        c.fill(ell(sx, sy, 240, 240), hex(0xfff0d0, .35f), 60);
        c.fill(ell(sx, sy, 105, 105), rad({sx - 30, sy - 30}, 140, hex(0xfffdf0), hex(morning ? 0xffd070 : 0xffe2b0)));
        if (!morning) { c.fill(svg("M 256 150 C 270 144 282 150 284 162 C 272 170 256 164 256 150 Z"), hex(0xe8c890, .7f)); c.fill(ell(345, 235, 20, 15), hex(0xe8c890, .6f)); c.fill(ell(290, 250, 10, 8), hex(0xe8c890, .6f)); for (int i = 0; i < 130; i++) star(c, rnd(0, 1280), rnd(0, 420), rnd(2, 8), hex(0xffffff, rnd(.3f, .95f))); }
        for (int i = 0; i < 7; i++) { float x = rnd(0, 1280), y = rnd(90, 330), k = rnd(.7f, 1.6f); Path p = join(join(ell(x, y, 60 * k, 16 * k), ell(x - 24 * k, y - 12 * k, 28 * k, 18 * k)), ell(x + 18 * k, y - 16 * k, 32 * k, 22 * k)); c.fill(p, hex(morning ? 0xffffff : 0xc8a0e0, morning ? .8f : .22f), 3); }
        for (int k = 0; k < 4; k++) {
            std::vector<V> q = {{-60, 800}};
            for (int i = 0; i <= 13; i++) q.push_back({i * 110.f - 60, 440 + k * 58 + (46 - k * 6) * std::sin(i * 1.3f + k * 2.1f)});
            q.push_back({1380, 800});
            c.fill(blob(q), morning ? lin({0, 420}, {0, 720}, mix(hex(0xb8e0a8), hex(0x5fae70), k / 3.f), mix(hex(0x8fcf90), hex(0x3f8f60), k / 3.f)) : lin({0, 420}, {0, 720}, mix(hex(0xb070b0), hex(0x3a2c70), k / 3.f), mix(hex(0x80559c), hex(0x1f1a48), k / 3.f)));
            if (k == 1) { c.push(); c.move(500, 520); c.scale(.62f, .62f); bellTower(c); c.move(0, -170); moonBell(c, morning); c.pop(); }
            if (k == 2) { cottage(c, 130, 610, .72f, 0xff8fa8, 0xd45f86); cottage(c, 330, 600, .6f, 0x86a4f0, 0x5668bb); if (morning) cottage(c, 1080, 605, .72f, 0x8fd8b0, 0x4a9a7c); tree(c, 640, 612, .8f, true); tree(c, 30, 640, .8f, true); tree(c, 1210, 620, .9f, true); }
        }
    }
    void petals(float t, int n = 60) {
        for (int i = 0; i < n; i++) { float a = hash2(i, 1), b = hash2(i, 2), c = hash2(i, 3); s.spin(art("petal", 16, 12, 8, 6, [](Canvas& c) { c.fill(ell(0, 0, 6, 3.6f), 0xffd3e1); c.fill(ell(-1, -1, 3.5f, 1.8f), 0xffffff); }), std::fmod(a * 1400 + 20000 - t * (30 + 40 * c) + 30 * std::sin(t + i), 1400.f) - 60, std::fmod(b * 800 + t * (35 + 30 * c), 800.f) - 40, t * (1 + c) + i, 1.3f, .6f + .6f * std::sin(t * 2 + i), .9f); }
    }
    void titleScreen(Game& G) {
        if (title.empty()) { Canvas c(SW, SH, {1, 1, 1, 1}); vista(c, false); for (auto& q : c.px) title.push_back(pack(q)); }
        s.px = title;
        float t = (float)G.clock;
        s.spin(glow(), 960, 320, 0, 6, 6, .35f, 0xffffe0f0);
        const Spr& p = art("hero", 560, 720, 280, 270, [](Canvas& c) { portrait(c, CAST[MOCHI], 1, true); }, 1.14f);
        s.blit(p, 965, 308 + 5 * std::sin(t * 1.4f));
        petals(t);
        float b = 4 * std::sin(t * 1.1f);
        s.label("Mochi", 372, 66 + b, 92, 0xffb3cf); s.label("and the Moon Bell", 372, 186 + b, 46, 0xfff0c0);
        if (G.menu.open()) menuBox(G, 372, 300, 420);
        s.label("Arrows or WASD to move, J or Enter to choose", 372, 676, 17, 0xffffff, .9f);
    }
    void credits(Game& G) {
        if (dawn.empty()) { Canvas c(SW, SH, {1, 1, 1, 1}); vista(c, true); for (auto& q : c.px) dawn.push_back(pack(q)); }
        s.px = dawn;
        float t = (float)G.clock, f = G.finaleT;
        for (int i = 0; i < CAST_N; i++) { float X = std::fmod(f * 62 - i * 118 + 4000 * 1.f, 1500.f) - 110; s.blit(cat(i, 2, 1 + (int)(t * 9 + i) % 8), X, 690 - std::fabs(std::sin(t * 5 + i)) * 4); }
        petals(t, 40);
        static const char* L[] = {"*Mochi and the Moon Bell", "", "Morning came back to Bellflower,", "a little softer than before.", "", "*The Bell Keepers", "Mochi, apprentice of the bell", "Luna, voice of the bell", "Hush, who can finally be heard", "", "*The Village", "Peach, baker of nine moon buns", "Yoru, keeper of careful spells", "Hazel, librarian to ten kittens", "Yuki, builder of bigger dojos", "Kuro, awake at least once", "",
                                  "*Also Starring", "The Grand Pudding", "Captain Clawdia", "Digby the Loud", "Madame Hoot", "", "*Made From Scratch", "Every picture is drawn by code.", "Every note is played by code.", "No engine, no libraries, no asset files.", "", "", "*Thank you for playing!"};
        float Y = SH + 20 - f * 40;
        int n = 0, N = (int)(sizeof L / sizeof *L);
        float last = SH + 20 + (N - 1) * 46 - 58 * 40.f;
        if (f > 40) Y = std::max(Y, 200.f - (N - 1) * 46);
        (void)last;
        for (auto l : L) { float y = Y + n++ * 46; if (y > -50 && y < 610 && *l) s.label(*l == '*' ? l + 1 : l, SW / 2.f, y, *l == '*' ? 34 : 24, *l == '*' ? 0xffb3cf : 0xffffff, std::clamp((610 - y) / 60, 0.f, 1.f)); }
        if (f > 48) {
            int m = (int)G.played / 60;
            s.label("Time " + std::to_string(m) + " min    Kittens " + std::to_string(G.kittens) + "/10    Naps " + std::to_string(G.naps), SW / 2.f, 300, 26, 0xfff0c0);
            if (f > 58) s.label("Press J", SW / 2.f, 380, 22, 0xffffff, .6f + .4f * std::sin(t * 4));
        }
    }
    void frame(Game& G) {
        if (G.state == ST_TITLE) titleScreen(G);
        else if (G.state == ST_CREDITS) credits(G);
        else {
            world(G);
            if (G.talk.empty()) lastWho = -2;
            if (G.state != ST_FINALE) {
                if (G.talk.empty()) hud(G);
                if (G.banner > 0 && G.talk.empty() && !G.menu.open()) {
                    float a = std::min({1.f, G.banner * 2, (3.4f - G.banner) * 3});
                    s.label(G.bannerText, SW / 2.f, 150, 50, 0xfff0c8, a); if (!G.bannerSub.empty()) s.label(G.bannerSub, SW / 2.f, 214, 23, 0xffffff, a);
                }
            }
            if (!G.talk.empty()) dialogue(G);
            if (G.menu.open()) { s.rect(0, 0, SW, SH, 0x1c1236, .5f); menuBox(G, SW / 2, G.menu.title == "Paused" ? 130 : 180, 620); if (G.menu.title == "Paused") { s.label(G.objective(), SW / 2.f, 60, 24, 0xfff0c0); s.label("Move WASD   Swing J   Dash K   Bubble L   Bomb I   Talk E", SW / 2.f, 640, 19, 0xffffff); } else { s.label("Fish coins: " + std::to_string(G.coins), SW / 2.f, 120, 24, 0xfff0c0); } }
            if (G.state == ST_DEAD) { s.rect(0, 0, SW, SH, 0x1c1236, std::min(.7f, std::fabs(G.finaleT))); if (G.finaleT > .6f) { s.label("Mochi needs a catnap", SW / 2.f, 270, 46, 0xffb3cf); s.label("Press J to try this room again", SW / 2.f, 350, 24, 0xffffff); } }
        }
        if (G.iris < 1) wipe(G);
    }
    // Cat-head shaped iris.
    void wipe(Game& G) {
        bool in = G.state == ST_PLAY || G.state == ST_DEAD;
        float X = in ? G.x - G.camX : SW / 2.f, Y = in ? G.y - 40 - G.camY : SH / 2.f, r = G.iris * G.iris * 1000;
        for (int y = 0; y < SH; y++) for (int x = 0; x < SW; x++) {
            float dx = std::fabs(x - X), dy = y - Y;
            bool ok = dx * dx + dy * dy < r * r;
            if (!ok && dy < 0) { float u = dx / std::max(1.f, r), v = -dy / std::max(1.f, r); ok = u > .22f && u < .95f && v < .2f + 1.25f * (u < .72f ? u * 1.45f : (0.95f - u) * 4.2f) && v > 0; }
            if (!ok) s.px[(size_t)y * SW + x] = 0x1c1236;
        }
    }
};
