// Mochi and the Moon Bell. A complete game in plain C++17: no engine, no
// third-party libraries and no asset files.
#include "bot.h"
#include "draw.h"

static bool dump(const Screen& s, const std::string& name) {
    Canvas c(SW, SH);
    for (int y = 0; y < SH; y++) for (int x = 0; x < SW; x++) c.px[(size_t)y * SW + x] = hex(s.px[(size_t)(y / 2) * PW + x / 2] & 0xffffff);
    return c.png(name.c_str());
}

// --bot            finish the game without a window and report the time it took
//   --from ROOM --chimes N   start later in the story
//   --shots DIR --every S    save a picture every S seconds of play
//   --trace S                print the situation every S seconds
//   --limit MIN              give up after MIN minutes of play
//   --bossrush               stop after the next chime
static int runBot(int n, char** v) {
    auto G = std::make_unique<Game>();
    Bot b;
    std::string from, dir;
    int chimes = 0, limit = 240;
    double every = 20, trace = 0;
    bool one = false;
    for (int i = 1; i < n; i++) {
        std::string a = v[i], q = i + 1 < n ? v[i + 1] : "";
        if (a == "--from") from = q;
        if (a == "--chimes") chimes = std::atoi(q.c_str());
        if (a == "--shots") dir = q;
        if (a == "--every") every = std::atof(q.c_str());
        if (a == "--trace") trace = std::atof(q.c_str());
        if (a == "--limit") limit = std::atoi(q.c_str());
        if (a == "--seed") for (int k = std::atoi(q.c_str()); k > 0; k--) rnd(0, 1);
        if (a == "--bossrush") one = true;
    }
    G->noSave = true; G->visual = false;
    std::unique_ptr<View> view;
    if (!dir.empty()) view = std::make_unique<View>();
    G->newGame();
    if (!from.empty()) {
        G->talk.clear(); G->chimes = chimes; G->atk = chimes / 2; G->hpMax = G->hp = 8 + chimes * 2;
        const Room* r = Game::find(from);
        G->enter(from, r && !r->exits.empty() ? r->exits[0].to : "");
    }
    double nextShot = 0, real = 0;
    int shot = 0;
    bool ended = false;
    std::string was;
    double since = 0;
    while (real < limit * 60) {
        b.play(*G);
        G->tick();
        b.after(*G);
        real += DT;
        if (G->roomId != was) { was = G->roomId; since = real; std::printf("%6.1f  %-8s chimes %d hearts %d/%d coins %d keys %d kittens %d atk %d naps %d\n", real / 60, was.c_str(), G->chimes, G->hp, G->hpMax, G->coins, G->keys, G->kittens, G->atk, G->naps); std::fflush(stdout); }
        if (trace > 0 && std::fmod(real, trace) < DT) {
            std::printf("   %.1fs %s at %.1f,%.1f hp %d state %d talk %d solved %d in %d%d%d%d", real, G->roomId.c_str(), G->x / T, G->y / T, G->hp, G->state, (int)G->talk.size(), G->solved, G->in.down[0], G->in.down[1], G->in.down[2], G->in.down[3]);
            for (auto& f : G->foes) std::printf(" [%c %.1f,%.1f hp %.0f st %d]", f.k, f.x / T, f.y / T, f.hp, f.st);
            std::printf(" why %d shots %d\n", b.why, (int)G->shots.size());
        }
        if (view && real >= nextShot) { nextShot = real + every; G->visual = true; view->frame(*G); char f[64]; std::snprintf(f, sizeof f, "/%04d_%s.png", shot++, G->roomId.c_str()); dump(view->s, dir + f); }
        if (real - since > 6 * 60) { std::printf("stuck in %s at %.1f,%.1f\n", was.c_str(), G->x / T, G->y / T); break; }
        if (G->state == ST_CREDITS) { ended = true; break; }
        if (one && G->chimes > chimes && G->talk.empty() && G->roomId == "village") { ended = true; break; }
    }
    std::printf("%s", b.log.c_str());
    std::printf("hurt by:"); for (auto& h : G->hits) std::printf(" %s x%d,", h.first.c_str(), h.second);
    std::printf("\n%s after %.1f min (%.1f with foes on screen), %d naps, %d falls, %d kittens, %d trials\n", ended ? "FINISHED" : "NOT FINISHED", real / 60, G->fightTime / 60, G->naps, G->falls, G->kittens, G->trial);
    return ended ? 0 : 1;
}

// Checks the maps: exits must link both ways and lists must match the tiles.
static int runCheck() {
    int bad = 0;
    auto fail = [&](const Room& r, const std::string& s) { std::printf("%s: %s\n", r.id, s.c_str()); bad++; };
    for (auto& r : ROOMS) {
        std::map<char, int> n;
        for (auto l : r.map) { if (std::strlen(l) != std::strlen(r.map[0])) fail(r, std::string("uneven row ") + l); for (const char* c = l; *c; c++) n[*c]++; }
        if (n['C'] != (int)r.chests.size()) fail(r, "chest list does not match the map");
        if (n['N'] > (int)r.npcs.size()) fail(r, "people list does not match the map");
        if (n['P'] > n['B']) fail(r, "more plates than blocks");
        for (auto& e : r.exits) {
            const Room* t = Game::find(e.to);
            if (!n[e.id]) fail(r, std::string("no tile for exit ") + e.id);
            if (!t) { fail(r, "exit to nowhere"); continue; }
            bool back = t->exits.empty();
            for (auto& q : t->exits) back |= !std::strcmp(q.to, r.id);
            if (!back) fail(r, std::string("no way back from ") + e.to);
        }
        for (const char* m = r.melody; *m; m++) if (*m - '0' >= n['M']) fail(r, "melody uses a missing chime");
    }
    int kit = 0;
    for (auto& r : ROOMS) for (auto l : r.map) for (const char* c = l; *c; c++) kit += *c == 'K';
    if (kit != 10) { std::printf("%d kittens, expected 10\n", kit); bad++; }
    for (auto& s : SONGS) {
        std::stringstream a(s.tune), b(s.chords); std::string t; int x = 0, y = 0;
        while (a >> t) x++;
        while (b >> t) y++;
        if (x != y * 8) { std::printf("song %d has %d notes for %d bars\n", (int)(&s - SONGS), x, y); bad++; }
    }
    // Fish in every place that has water, with a simple hand on the line.
    auto G = std::make_unique<Game>();
    G->visual = false; G->saveFile = "check-save.tmp";
    G->newGame(); G->talk.clear();
    for (const char* id : {"village", "w3", "s1", "c1", "p6", "t2"}) {
        int got = 0;
        G->enter(id, ""); G->foes.clear(); G->irisDir = 0; G->iris = 1;
        for (int n = 0; n < 60; n++) {
            G->fish = {}; G->fish.st = 1; G->happyT = 0; G->hp = G->hpMax;
            for (int i = 0; i < 60 * 60 && G->fish.st; i++) {
                auto& f = G->fish;
                bool up = f.st == 4 && f.zone + .16f + f.zv * .25f < f.pos;
                if (f.st == 3 || f.st == 5) G->in.hit[K_USE] = true;
                G->in.set(K_ATK, up);
                G->tickFish(); G->in.endTick();
                if (f.st == 5 && f.t < DT * 1.5f) got++;
            }
            G->talk.clear();
        }
        if (got < 25) { std::printf("fishing in %s: only %d of 60 caught\n", id, got); bad++; }
    }
    if (G->tally["kinds"] != FISH_N) { std::printf("only %d kinds of fish can be caught\n", G->tally["kinds"]); bad++; }
    // Every request must pay out, and a save must come back the same.
    for (auto& q : QUESTS) { G->tally[q.count] = q.need; G->talk.clear(); G->talkTo(q.who == PEACH ? "peach" : q.who == KURO ? "kuro" : q.who == YORU ? "yoru" : q.who == YUKI ? "yuki" : "hazel"); if (G->talkEnd) { auto f = G->talkEnd; f(); } if (!(G->charms >> q.charm & 1)) { std::printf("%s gives nothing\n", q.name); bad++; } }
    G->save();
    auto H = std::make_unique<Game>();
    H->visual = false; H->saveFile = G->saveFile;
    if (!H->load() || H->charms != G->charms || H->worn[1] != G->worn[1] || H->flags != G->flags || H->tally != G->tally || H->coins != G->coins) { std::printf("the save does not come back the same\n"); bad++; }
    std::remove(G->saveFile.c_str());
    std::printf("%s: %d rooms, %d problems\n", bad ? "BAD" : "ok", (int)ROOMS.size(), bad);
    return bad != 0;
}

// Writes sound to a WAV file: a song (0-8), or with song = -1 every effect in turn, half a second apart.
static int runWav(int song, const char* name, int secs, bool fight) {
    Audio a;
    a.play(song);
    if (song < 0) secs = SX_COUNT / 2 + 1;
    if (fight) { a.tense(true); a.tension = 1; }
    std::vector<int16_t> d((size_t)RATE * 2 * secs);
    if (song >= 0) a.render(d.data(), RATE * secs);
    else for (int i = 0; i < SX_COUNT; i++) { a.v.clear(); a.sfx(i); a.render(d.data() + (size_t)i * RATE, RATE / 2); }
    FILE* f = std::fopen(name, "wb");
    if (!f) return 1;
    uint32_t bytes = (uint32_t)d.size() * 2, h[] = {0x46464952, 36 + bytes, 0x45564157, 0x20746d66, 16, 0x00020001, (uint32_t)RATE, (uint32_t)RATE * 4, 0x00100004, 0x61746164, bytes};
    std::fwrite(h, 1, sizeof h, f); std::fwrite(d.data(), 2, d.size(), f); std::fclose(f);
    return 0;
}

// Draws one screen to a file: title, credits, shop, pause, finale, talk or a room id.
static int runPose(const std::string& what, const char* name, int chimes, float secs) {
    auto G = std::make_unique<Game>();
    auto V = std::make_unique<View>();
    G->noSave = true;
    G->newGame(); G->talk.clear();
    G->chimes = chimes; G->coins = 140; G->hp = 7; G->hpMax = 12; G->bought[1] = 1;
    if (what == "title") G->toTitle();
    else if (what == "credits") { G->state = ST_CREDITS; }
    else if (what == "shop") { G->enter("village", ""); G->shop(); }
    else if (what == "pause") { G->enter("village", ""); G->pause(); }
    else if (what == "finale") { G->startFinale(); }
    else if (what.rfind("intro", 0) == 0) { G->state = ST_INTRO; G->introAt = what[5] - '0'; }
    else if (what == "controls") { G->page = PG_CONTROLS; }
    else if (what == "journal") { G->page = PG_JOURNAL; G->flags = {"q0", "q1", "q2", "q0done"}; G->tally["kills"] = 23; G->tally["kinds"] = 2; }
    else if (what == "fishing" || what == "caught") { G->kittens = 6; G->enter("village", ""); G->x = 7.5f * T; G->y = 12.6f * T; G->face = PI / 2; G->fish.st = what == "caught" ? 5 : 4; G->fish.kind = 1; G->fish.got = .6f; G->fish.x = G->x; G->fish.y = G->y + 90; G->tally["fish1"] = 1; }
    else if (what == "fish") { G->page = PG_FISH; for (int i = 0; i < 9; i++) G->tally["fish" + std::to_string(i)] = i + 1; }
    else if (what == "charms") { G->charms = 0xb7; G->worn[0] = 0; G->charmMenu(); }
    else if (SCENES.count(what)) { G->enter("village", ""); G->say(what.c_str()); }
    else if (Game::find(what)) G->enter(what, Game::find(what)->exits.empty() ? "" : Game::find(what)->exits[0].to);
    if (Game::find(what)) G->talk.clear(), G->bossOn = true;
    for (int i = 0; i < secs * 60; i++) { if (what == "finale" && !G->talk.empty() && i > 60) { G->talk.clear(); G->finaleT = .01f; } G->tick(); if (i % 6 == 0) V->portraitT = 1; }
    // MOCHI_KEYS plays keys, one per frame ('.' waits, '>' walks right), to look at single moments of a move
    if (const char* k = std::getenv("MOCHI_KEYS")) for (; *k; k++) { G->in.hit[*k == 'j' ? K_ATK : *k == 'k' ? K_DASH : *k == 'e' ? K_USE : K_FULL] = *k != '.'; G->wantFull = false; if (*k == '>') G->in.set(K_RIGHT, true); G->tick(); }
    for (int i = 0; i < 12; i++) V->frame(*G);
    return !dump(V->s, name);
}

int main(int n, char** v) {
    std::string mode = n > 1 ? v[1] : "";
    if (mode == "--bot") return runBot(n, v);
    if (mode == "--check") return runCheck();
    if (mode == "--wav" && n > 3) return runWav(std::clamp(std::atoi(v[2]), -1, 8), v[3], n > 4 ? std::clamp(std::atoi(v[4]), 1, 600) : 30, n > 5);
    if (mode == "--pose" && n > 3) return runPose(v[2], v[3], n > 4 ? std::atoi(v[4]) : 0, n > 5 ? (float)std::atof(v[5]) : 2);
    double exitAfter = mode == "--smoke" && n > 2 ? std::atof(v[2]) : 0;  // run a real window briefly, for tests

    auto G = std::make_unique<Game>();
    auto view = std::make_unique<View>();
    Platform win;
    if (!win.open("Mochi and the Moon Bell", G->in)) return 1;
    if (exitAfter > 0) G->noSave = true;
    win.startAudio([&](int16_t* p, int f) { G->audio.render(p, f); });
    G->toTitle();
    double t = now(), start = t, frames = 0;
    while (!win.quit && !G->quit) {
        win.poll();
        double q = now();
        if (q - t > .25) t = q - DT;  // after a hitch, do not fast-forward
        bool ticked = false;
        while (t <= q) { G->tick(); t += DT; ticked = true; }
        if (G->wantFull) { G->wantFull = false; win.fullscreen(); }
        if (ticked) { view->frame(*G); win.present(view->s.px.data(), PW, PH); frames++; }
        double wait = t - now();
        if (wait > .001) std::this_thread::sleep_for(std::chrono::duration<double>(wait - .0005));
        if (exitAfter > 0 && q - start > exitAfter / 2 && G->state == ST_TITLE && !G->irisDir) { G->menu.items.clear(); G->go([&] { G->newGame(); }); }
        if (exitAfter > 0 && q - start > exitAfter) { std::printf("smoke ok: %.1f frames per second\n", frames / (q - start)); if (n > 3) dump(view->s, v[3]); break; }
    }
    if (G->state == ST_PLAY && !G->bossArea()) G->save();
    win.close();
    return 0;
}
