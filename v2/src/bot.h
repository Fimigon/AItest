// A player made of code. It only presses keys, so finishing the game with it
// proves that every room can be solved with the real controls.
#pragma once
#include "game.h"
#include <queue>

struct Bot {
    std::map<std::string, int> visits;
    std::string last;
    std::vector<std::pair<int, int>> plan;  // block pushes: block index, direction 0-3
    size_t step = 0;
    bool planned = false;
    double stuckAt = 0, talkedAt = 0;
    float px = 0, py = 0;
    int tapCd = 0, goalTile = -1, wiggle = 0, nag = 0;
    std::string log;
    std::map<std::string, double> firstSeen;
    uint32_t seed = 99;
    float chance() { seed = seed * 1664525 + 1013904223; return (seed >> 8 & 0xffff) / 65535.f; }

    static constexpr int DX[4] = {1, -1, 0, 0}, DY[4] = {0, 0, 1, -1};

    bool fighting = false;  // while fighting, do not back out through an exit
    void hold(Game& G, float dx, float dy, float dead = 5) {
        auto isExit = [&](float X, float Y) { char c = G.under(X, Y); return c >= '1' && c <= '6'; };
        if (fighting) { if (isExit(G.x + (dx > 0 ? 60 : -60), G.y)) dx = 0; if (isExit(G.x, G.y + (dy > 0 ? 60 : -60))) dy = 0; }
        G.in.set(K_RIGHT, dx > dead); G.in.set(K_LEFT, dx < -dead); G.in.set(K_DOWN, dy > dead); G.in.set(K_UP, dy < -dead);
    }
    bool tap(Game& G, int k, int gap = 6) {
        if (tapCd > 0) return false;
        G.in.hit[k] = true; tapCd = gap;
        return true;
    }
    // Shortest push plan over (player region, block spots).
    bool solve(const Game& G) {
        plan.clear(); step = 0; planned = true;
        struct S { std::vector<int> b; int p; int from; std::pair<int, int> mv; };
        std::vector<S> all;
        std::priority_queue<std::pair<int, int>> open;  // best guess first
        auto score = [&](const std::vector<int>& b) {
            int sum = 0;
            for (auto& p : G.plates) { int m = 99; for (int q : b) m = std::min(m, std::abs(q % G.gw - p.first) + std::abs(q / G.gw - p.second)); sum += m; }
            return -sum;
        };
        std::map<std::vector<int>, int> seen;
        auto wall = [&](int i, int j) { return Game::solidChar(G.at(i, j)) || G.at(i, j) == 'o' || (G.at(i, j) >= '1' && G.at(i, j) <= '6') || G.at(i, j) == 'K'; };
        auto region = [&](const std::vector<int>& b, int p) {
            std::vector<char> r((size_t)G.gw * G.gh, 0);
            for (int q : b) r[q] = 2;
            std::vector<int> q{p}; r[p] = 1;
            for (size_t h = 0; h < q.size(); h++) for (int d = 0; d < 4; d++) { int i = q[h] % G.gw + DX[d], j = q[h] / G.gw + DY[d]; if (wall(i, j) || r[(size_t)j * G.gw + i]) continue; r[(size_t)j * G.gw + i] = 1; q.push_back(j * G.gw + i); }
            return r;
        };
        auto norm = [](const std::vector<char>& r) { for (size_t i = 0; i < r.size(); i++) if (r[i] == 1) return (int)i; return -1; };
        S s;
        for (auto& b : G.blocks) s.b.push_back(b.y * G.gw + b.x);
        s.p = (int)(G.y / T) * G.gw + (int)(G.x / T); s.from = -1;
        all.push_back(s); open.push({score(s.b), 0});
        for (int n = 0; !open.empty() && n < 60000; n++) {
            int h = open.top().second; open.pop();
            S c = all[h];
            bool done = true;
            for (auto& p : G.plates) done &= std::count(c.b.begin(), c.b.end(), p.second * G.gw + p.first) > 0;
            if (done) { for (int k = h; all[k].from >= 0; k = all[k].from) plan.insert(plan.begin(), all[k].mv); return true; }
            auto r = region(c.b, c.p);
            for (size_t k = 0; k < c.b.size(); k++) for (int d = 0; d < 4; d++) {
                int i = c.b[k] % G.gw, j = c.b[k] / G.gw, back = (j - DY[d]) * G.gw + i - DX[d];
                if (back < 0 || back >= (int)r.size() || r[back] != 1) continue;
                int ni = i, nj = j;
                bool moved = false;
                for (;;) {
                    int ti = ni + DX[d], tj = nj + DY[d];
                    if (wall(ti, tj) || r[(size_t)tj * G.gw + ti] == 2) break;
                    ni = ti; nj = tj; moved = true;
                    if (G.at(ni, nj) != 'i') break;
                }
                if (!moved) continue;
                S n = c; n.b[k] = nj * G.gw + ni; n.p = c.b[k]; n.from = h; n.mv = {(int)k, d};
                // the player ends up behind where the block was
                n.p = back;
                auto key = n.b; std::sort(key.begin(), key.end()); key.push_back(norm(region(n.b, n.p)));
                if (seen.count(key)) continue;
                seen[key] = 1; all.push_back(n); open.push({score(n.b), (int)all.size() - 1});
            }
        }
        return false;
    }
    // Walks one step along the flood path to a tile. adjacent: stop beside it.
    bool walkTo(Game& G, int tile, bool adjacent) {
        int pi = (int)(G.x / T), pj = (int)(G.y / T), me = pj * G.gw + pi;
        auto prev = G.flood(pi, pj, true);
        int best = -1;
        if (!adjacent) best = prev[tile] >= 0 ? tile : -1;
        else {
            auto len = [&](int t) { int n = 0; while (prev[t] != t) { t = prev[t]; n++; } return n; };
            int bl = 9999;
            for (int d = 0; d < 4; d++) { int i = tile % G.gw + DX[d], j = tile / G.gw + DY[d]; if (i < 0 || j < 0 || i >= G.gw || j >= G.gh) continue; int t = j * G.gw + i; if (prev[t] >= 0 && len(t) < bl) { bl = len(t); best = t; } }
        }
        if (best < 0) return false;
        goalTile = best;
        int t = best;
        while (prev[t] != t && prev[t] != me) t = prev[t];
        V m = Game::mid(t % G.gw, t / G.gw), c = Game::mid(pi, pj);
        if (best == me) { hold(G, m.x - G.x, m.y - G.y, 7); return true; }
        int di = t % G.gw - pi, dj = t / G.gw - pj;
        if (std::abs(di) + std::abs(dj) > 1) {  // a dash over pits: line up, then go
            float offX = c.x - G.x, offY = c.y - G.y;
            if (di ? std::fabs(offY) > 8 : std::fabs(offX) > 8) { if (di) hold(G, 0, offY, 4); else hold(G, offX, 0, 4); }
            else { hold(G, (float)di, (float)dj, .5f); if (G.dashCd <= 0) tap(G, K_DASH, 2); }
            return true;
        }
        // keep to the tile's middle line so corners never catch
        float ex = m.x - G.x, ey = m.y - G.y;
        if (di && std::fabs(ey) > 13) hold(G, std::fabs(ey) > 24 ? 0 : ex, ey, 5);
        else if (dj && std::fabs(ex) > 13) hold(G, ex, std::fabs(ex) > 24 ? 0 : ey, 5);
        else hold(G, di ? ex : 0, dj ? ey : 0, 1);
        return true;
    }
    void strikeAt(Game& G, const Foe& f, float bd) {
        const Foe* t = &f;
        float dx = t->x - G.x, dy = t->y - G.y;
        bool faced = G.facing(t->x, t->y - 14, 200, .9f);
        if (!faced) { if (std::fabs(dx) > std::fabs(dy)) hold(G, dx, 0, 1); else hold(G, 0, dy, 1); }
        else { bool close = bd < (t->boss ? 48 + t->r() * .75f : 44 + t->r() * .6f); hold(G, close ? -dx : 0, close ? -dy : 0, 4); if (!close || chance() < .3f) tap(G, K_ATK, 5); }
    }
    int why = 0, detour = 0;
    bool fight(Game& G) {
        why = 0;
        const Foe* t = nullptr;
        float bd = 1e9;
        for (auto& f : G.foes) { if (f.spawn > .3f) continue; float d = dist(G.x, G.y, f.x, f.y) + (f.alpha < .5f ? 200 : 0); if (d < bd) { bd = d; t = &f; } }
        // dodge first
        float hx = 0, hy = 0;
        bool danger = false;
        for (auto& z : G.zones) danger |= dist(G.x, G.y, z.x, z.y) < z.r + 20 && (z.mine || z.dur - z.t < .45f);
        for (auto& w : G.rings) { float d = dist(G.x, G.y, w.x, w.y) - w.r; danger |= d > -20 && d < 50; }
        if (t && t->boss && !danger && t->z < 60 && t->alpha > .5f && bd < 76 + t->r() * .75f + 10) { strikeAt(G, *t, bd); return true; }
        for (auto& z : G.zones) { float d = dist(G.x, G.y, z.x, z.y); if (d < z.r + 26) { hx += (G.x - z.x + 1) / std::max(d, 8.f) * 3; hy += (G.y - z.y) / std::max(d, 8.f) * 3; if (!z.mine && z.dur - z.t < .22f && G.dashCd <= 0 && chance() < .5f) { hold(G, hx, hy, .3f); tap(G, K_DASH, 4); return true; } } }
        for (auto& s : G.shots) if (!s.mine) { float ux = G.x - s.x, uy = G.y - 22 - s.y, d = std::hypot(ux, uy); if (d < (t && t->boss ? 92 : 120) && ux * s.vx + uy * s.vy > 0) { if (d < 84 && s.kind != SH_FEATHER && G.atkCd <= 0 && G.atkT <= 0) { if (std::fabs(ux) > std::fabs(uy)) hold(G, -ux, 0, 1); else hold(G, 0, -uy, 1); if (G.facing(s.x, s.y + 20, 200, 1.f)) tap(G, K_ATK, 4); return true; } float v = std::hypot(s.vx, s.vy), side = ux * s.vy - uy * s.vx > 0 ? 1.f : -1.f; hx += side * s.vy / v * 1.6f; hy -= side * s.vx / v * 1.6f; if (d < 48 && G.dashCd <= 0 && chance() < .3f) { hold(G, hx, hy, .3f); tap(G, K_DASH, 4); return true; } } }
        for (auto& r : G.rings) { float d = dist(G.x, G.y, r.x, r.y) - r.r; if (d > 0 && d < 34 && G.dashCd <= 0) { hold(G, r.x - G.x, r.y - G.y, 20); tap(G, K_DASH, 4); return true; } }
        if (t && !t->boss && G.zones.empty()) { float d = std::max(1.f, bd); hx += (t->x - G.x) / d * .9f * (hx || hy); hy += (t->y - G.y) / d * .9f * (hx || hy); }
        if (hx || hy) { why = 1; hold(G, hx, hy, .35f); if (t && bd < 120) tap(G, K_ATK, 5); return true; }
        if (!t) return false;
        if (t->boss && G.chimes >= 2 && G.mp > 50 && bd < 160 && t->alpha > .5f && chance() < .02f) { tap(G, K_BOMB); }
        if (G.chimes >= 1 && G.mp > 30 && bd > 130 && bd < 420 && (std::fabs(t->x - G.x) < 26 || std::fabs(t->y - G.y) < 26)) { hold(G, t->x - G.x, t->y - G.y, 26); tap(G, K_BUB, 14); return true; }
        float reach = t->boss ? 76 + t->r() * .75f : 74 + t->r() * .55f;
        if (bd > reach) {
            // straight if possible, else by path
            int tile = (int)(t->y / T) * G.gw + (int)(t->x / T);
            bool pit = false;
            for (float k = 0; k <= 1; k += .06f) { float X = G.x + (t->x - G.x) * k, Y = G.y + (t->y - G.y) * k; char c = G.under(X, Y); if (c == 'o' || G.solid((int)(X / T), (int)(Y / T)) || (c >= '1' && c <= '6')) pit = true; }
            if (pit) detour = 45; else if (detour > 0) { detour--; pit = true; }  // finish going around before trying the straight line again
            why = pit ? 2 : 3;
            if (pit) { if (walkTo(G, tile, false) || walkTo(G, tile, true)) return true; if (chance() < .05f && G.chimes >= 1) { hold(G, t->x - G.x, t->y - G.y, 26); tap(G, K_BUB, 14); } return bd < 420 && t->k != 'c'; }
            hold(G, t->x - G.x, t->y - G.y, 10);
        } else {
            strikeAt(G, *t, bd);
        }
        return true;
    }
    int exitTile(const Game& G, char id) { for (int t = 0; t < G.gw * G.gh; t++) if (G.g[t / G.gw][t % G.gw] == id) return t; return -1; }

    void play(Game& G) {
        if (tapCd > 0) tapCd--;
        G.in.set(K_ATK, false); G.in.set(K_DASH, false); G.in.set(K_USE, false); G.in.set(K_BUB, false); G.in.set(K_BOMB, false);
        if (G.irisDir) { G.in.release(); return; }
        if (G.menu.open()) {
            G.in.release();
            if (tapCd > 0) return;
            Menu& m = G.menu;
            if (m.title == "Peach's Bakery") {
                int want = (int)m.items.size() - 1;
                if (m.items[4].price >= 0 && G.coins >= 150) want = 4;
                for (int i : {3, 1, 2}) if (m.items[i].price >= 0 && G.coins >= m.items[i].price) want = i;
                if (m.sel < want) tap(G, K_DOWN, 10); else if (m.sel > want) tap(G, K_UP, 10); else tap(G, K_USE, 20);
            } else tap(G, K_USE, 20);
            return;
        }
        if (!G.talk.empty()) { G.in.release(); if (G.talkT * 45 > G.talk[G.talkAt].text.size() + 45 * 1.0f) tap(G, K_USE, 10); return; }
        if (G.state == ST_DEAD) { G.in.release(); if (G.finaleT > 1.5f) tap(G, K_USE, 30); planned = false; return; }
        if (G.state != ST_PLAY) { G.in.release(); return; }
        if (last != G.roomId || G.roomT < DT * 1.5f) {
            if (last != G.roomId) { visits[G.roomId]++; if (!firstSeen.count(G.roomId)) firstSeen[G.roomId] = G.played; }
            last = G.roomId; planned = false; stuckAt = G.clock; nag = 0;
        }
        if (dist(px, py, G.x, G.y) > 40) { px = G.x; py = G.y; stuckAt = G.clock; }
        if (wiggle > 0) { wiggle--; return; }
        bool want = !G.foes.empty();
        if (G.clock - stuckAt > 6 && !want && !G.hintPlaying()) { stuckAt = G.clock; wiggle = 25; G.in.release(); int d = (int)(chance() * 3.99f); hold(G, (float)DX[d], (float)DY[d], .5f); if (++nag > 12) { nag = 0; planned = false; tap(G, K_RESET); } return; }
        bool threat = false;
        for (auto& f : G.foes) if (G.hasGate || G.bossArea() || dist(f.x, f.y, G.x, G.y) < 330) threat = true;
        fighting = threat;
        bool busy = threat && fight(G);
        fighting = false;
        if (busy) return;

        // things in reach
        int bestT = -1, bestD = 1 << 30; char bc = 0;
        auto prev = G.flood((int)(G.x / T), (int)(G.y / T), true);
        auto len = [&](int t) { int n = 0; while (prev[t] != t) { t = prev[t]; n++; } return n; };
        for (int t = 0; t < G.gw * G.gh; t++) {
            int i = t % G.gw, j = t / G.gw; char c = G.at(i, j);
            bool good = false;
            if (c == 'C') good = !G.has(G.key('C', i, j));
            else if (c == 'K') good = true;
            else if (c == 'S') good = !G.rung.count(t);
            else if (c == 'H') good = G.hp <= G.hpMax / 2;
            else if (c == 'u') good = !G.hasGate || G.solved;
            else if (c == 'R') good = G.chimes >= 2 && G.mp >= 25;
            else if (c == 'I') good = G.chimes >= 3;
            else if (c == 'L' || c == 'Q') good = G.keys > 0;
            else if (c == 'N') {
                std::string n = G.npcOf(t); good = !G.has("met:" + n.substr(0, 12) + std::to_string(G.chimes));
                if (n == "peach" && G.coins >= 60 && G.clock - talkedAt > 60) for (int q = 1; q < 4; q++) if (G.price(q) >= 0 && G.price(q) <= G.coins) good = true;
                static const int need[] = {1, 2, 4};
                if (n == "yuki" && G.trial < 3 && G.chimes >= need[G.trial]) good = true;
                if (n == "hazel" && ((G.kitGift < 1 && G.kittens >= 3) || (G.kitGift < 2 && G.kittens >= 6) || (G.kitGift < 3 && G.kittens >= 10))) good = true;
            }
            if (!good) continue;
            int d = 1 << 29;
            if (c == 'K') { if (prev[t] >= 0) d = len(t); }
            else for (int k = 0; k < 4; k++) { int a = i + DX[k], b = j + DY[k]; if (a < 0 || b < 0 || a >= G.gw || b >= G.gh) continue; if (prev[(size_t)b * G.gw + a] >= 0) d = std::min(d, len(b * G.gw + a)); }
            if (d == 1 << 29 && c == 'S' && G.chimes >= 1) d = 500;  // needs a bubble
            if (d < bestD) { bestD = d; bestT = t; bc = c; }
        }
        if (bestT >= 0 && bestD < 1 << 29) { act(G, bestT, bc, bestD, prev); return; }
        if (G.hasGate && !G.solved) {
            bool open = false;
            for (auto& p : G.plates) open |= !G.plateOn(p.first, p.second);
            if (open) { pushPlan(G); return; }
            if (G.melodyAt < (int)std::strlen(G.room->melody)) {
                if (nag == 0 && G.melodyAt == 0 && !listened(G)) return;
                int n = G.room->melody[G.melodyAt] - '0';
                for (int t = 0; t < G.gw * G.gh; t++) if (G.at(t % G.gw, t / G.gw) == 'M' && G.index[t] == n) { if (G.noteFlash[n] > .2f) { G.in.release(); return; } act(G, t, 'M', 0, prev); }
                return;
            }
        }
        if (G.hasGate && !G.solved && (want || G.wave < G.waves.size())) { G.in.release(); return; }  // more is coming, stay
        // leave by the least used road
        const Exit* go = nullptr; int gv = 1 << 30;
        for (auto& e : G.room->exits) {
            int t = exitTile(G, e.id);
            if (t < 0) continue;
            bool reach = false;
            for (int q = 0; q < G.gw * G.gh; q++) if (G.at(q % G.gw, q / G.gw) == e.id && prev[q] >= 0) { reach = true; t = q; break; }
            if (!reach) continue;
            int v = visits[e.to] * 10;
            const Room* r = Game::find(e.to);
            if (r->area && r->area < G.chimes + (G.chimes < 5)) v += 5000;             // finished places last
            if (r->id == std::string("village")) v += 60;
            if (std::string(e.to)[1] == '7') v = G.chimes >= r->area ? 9000 : -1;
            if (v < gv) { gv = v; go = &e; goalTile = t; }
        }
        if (go) walkTo(G, goalTile, false); else G.in.release();
    }
    bool heard = false; std::string heardIn;
    bool listened(Game& G) {
        if (heardIn == G.roomId) return !G.hintPlaying();
        auto prev = G.flood((int)(G.x / T), (int)(G.y / T), true);
        for (int t = 0; t < G.gw * G.gh; t++) if (G.at(t % G.gw, t / G.gw) == 'Z') { if (act(G, t, 'Z', 0, prev)) heardIn = G.roomId; }
        return false;
    }
    bool act(Game& G, int t, char c, int d, const std::vector<int>&) {
        V m = Game::mid(t % G.gw, t / G.gw);
        if (c == 'K') { walkTo(G, t, false); return true; }
        if (d == 500) {  // line up a bubble across the water
            int me = (int)(G.y / T) * G.gw + (int)(G.x / T), best = -1, bl = 1 << 30, bd = 0;
            auto prev = G.flood(me % G.gw, me / G.gw, true);
            for (int k = 0; k < 4; k++) for (int n = 1; n < 7; n++) {
                int i = t % G.gw - DX[k] * n, j = t / G.gw - DY[k] * n;
                if (i < 0 || j < 0 || i >= G.gw || j >= G.gh) break;
                int q = j * G.gw + i;
                if (prev[q] >= 0 && G.at(i, j) != 'o') { int l = 0, w = q; while (prev[w] != w) { w = prev[w]; l++; } if (l < bl) { bl = l; best = q; bd = k; } break; }
                if (G.at(i, j) != '~' && G.at(i, j) != 'o') break;
            }
            if (best < 0) return false;
            V s = Game::mid(best % G.gw, best / G.gw);
            if (best != me || std::fabs(DX[bd] ? s.y - G.y : s.x - G.x) > 10) { walkTo(G, best, false); return false; }
            hold(G, (float)DX[bd], (float)DY[bd], .5f);
            bool f = std::fabs(std::cos(G.face) - DX[bd]) < .2f && std::fabs(std::sin(G.face) - DY[bd]) < .2f;
            if (f) tap(G, K_BUB, 30);
            return f;
        }
        float X = m.x - G.x, Y = m.y - G.y + 6, dd = std::hypot(X, Y);
        bool inRow = std::fabs(X) < 26 || std::fabs(Y) < 26;
        int me = (int)(G.y / T) * G.gw + (int)(G.x / T);
        if (dd > (c == 'R' ? 90 : 80) || !inRow) { if (!walkTo(G, t, true)) return false; if (goalTile != me) return false; }
        if (std::strchr("CHNZLQ", c)) {
            hold(G, X, Y, 24);
            if (dd < 86 && G.target() == t) { if (tap(G, K_USE, 25)) { if (c == 'N') talkedAt = G.clock; return true; } }
            return false;
        }
        float ax = std::fabs(X) > std::fabs(Y) ? X : 0, ay = ax ? 0 : Y;
        bool f = std::fabs(std::atan2(ay, ax) - std::atan2(std::sin(G.face), std::cos(G.face))) < .3f || (ax < 0 && std::cos(G.face) < -.95f);
        hold(G, ax, ay, 1);
        if (!f) return false;
        if (c == 'R') { if (G.zones.empty()) tap(G, K_BOMB, 100); else { hold(G, -ax, -ay, 1); } }
        else if (c == 'I') tap(G, K_DASH, 20);
        else tap(G, K_ATK, 14);
        return true;
    }
    void pushPlan(Game& G) {
        for (auto& b : G.blocks) if (b.moving) { G.in.release(); return; }
        if (!planned) { if (!solve(G)) { log += "NO SOLUTION in " + G.roomId + "\n"; tap(G, K_RESET, 100); planned = false; return; } }
        if (step >= plan.size()) { planned = false; return; }
        auto [k, d] = plan[step];
        Block& b = G.blocks[k];
        int back = (b.y - DY[d]) * G.gw + b.x - DX[d], me = (int)(G.y / T) * G.gw + (int)(G.x / T);
        V m = Game::mid(b.x - DX[d], b.y - DY[d]);
        if (me != back || std::fabs(DX[d] ? m.y - G.y : m.x - G.x) > 9) {
            if (me != back) walkTo(G, back, false); else hold(G, DX[d] ? 0 : m.x - G.x, DX[d] ? m.y - G.y : 0, 5);
            return;
        }
        int bx = b.x, by = b.y;
        hold(G, (float)DX[d], (float)DY[d], .5f);
        watch = {bx, by}; watching = (int)step; (void)bx; (void)by;
    }
    std::pair<int, int> watch; int watching = -1;
    void after(Game& G) {  // did the push happen?
        if (watching < 0 || step >= plan.size() || watching != (int)step) return;
        Block& b = G.blocks[std::min((size_t)plan[step].first, G.blocks.size() - 1)];
        if (b.x != watch.first || b.y != watch.second) { step++; watching = -1; }
    }
};
