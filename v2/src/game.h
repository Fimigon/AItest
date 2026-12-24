// Game state and rules. No drawing in here (see draw.h).
#pragma once
#include "audio.h"
#include "terrain.h"
#include "world.h"
#include <fstream>
#include <set>

const float DT = 1 / 60.f, PI = 3.14159265f;

struct Foe {
    char k;
    float x, y, hp, max;
    float vx = 0, vy = 0, kx = 0, ky = 0, z = 0, t = 0, cd = 0, flash = 0, face = 1, sq = 0, alpha = 1, a = 0, spawn = .5f;
    int st = 0, n = 0, phase = 0;
    bool boss = false, dead = false;
    int id = 0;
    float r() const { return boss ? (k == 'H' ? 30.f : 72.f) : k == 'g' ? 34.f : 24.f; }
};
struct Shot { float x, y, vx, vy, r, life; int dmg, kind; bool mine; float home; };
enum { SH_BUBBLE, SH_SPORE, SH_DROP, SH_ICE, SH_ORB, SH_FEATHER, SH_CRYSTAL };
struct Zone { float x, y, r, t, dur; int dmg, kind; bool mine; };  // a marked circle that goes off after dur
struct Wave { float x, y, r, speed, max; int dmg; bool hit; };     // an expanding ring
struct Loot { float x, y, vx, vy, z, vz, t; int kind; };           // 0 coin 1 heart
struct Part { float x, y, vx, vy, g, life, max, size; uint32_t col; int kind; };  // kind 0 glow 1 dot 2 star 3 petal
struct Pop { float x, y, t; std::string s; uint32_t col; };
struct Fx { int kind; float x, y, t, dur, ang, size; uint32_t col; };  // short drawn effects, see View::effect
enum { FX_STAR, FX_POOF, FX_RING, FX_SPLASH, FX_BLAST };
struct Tuft { float x, y, bend, v; int kind; bool cut; };
struct Pet { float x, y, tx, ty, t; int col; float love; };
struct Print { float x, y, t; };
struct Block { int x, y; float fx, fy; int dx, dy; bool moving; };

struct Menu {
    struct Item { std::string label; int price; std::function<void()> go; std::function<std::string()> value; };
    std::string title;
    std::vector<Item> items;
    int sel = 0;
    std::function<void()> back;
    bool open() const { return !items.empty(); }
};

enum State { ST_TITLE, ST_PLAY, ST_DEAD, ST_FINALE, ST_CREDITS, ST_INTRO };
enum { PG_NONE, PG_CONTROLS, PG_JOURNAL, PG_FISH };

inline float frand(float a, float b) { return rnd(a, b); }
inline float dist(float ax, float ay, float bx, float by) { return std::hypot(ax - bx, ay - by); }

struct Game {
    Input in;
    Audio audio;
    bool visual = true, quit = false, wantFull = false, noSave = false;
    State state = ST_TITLE;
    double clock = 0;      // seconds since launch
    double played = 0;     // seconds in this save
    double fightTime = 0;

    // ---- save data
    int chimes = 0, hpMax = 8, mpMax = 100, atk = 0, coins = 0, keys = 0, trial = 0, kittens = 0, kitGift = 0, falls = 0, naps = 0;
    int bought[4] = {};
    std::set<std::string> flags;
    std::map<std::string, int> tally;  // counters for requests: grass, kills, chain, signs, fish...
    int charms = 0, worn[2] = {-1, -1};
    std::string roomId = "village", cameFrom;
    bool finished = false;

    // ---- room
    const Room* room = &ROOMS[0];
    std::vector<std::string> g;
    int gw = 0, gh = 0;
    std::vector<Foe> foes, born;  // born joins foes at the start of a tick
    int foeId = 0;
    bool wipe = false;            // clear all danger once the current loops are done
    std::vector<Shot> shots;
    std::vector<Zone> zones;
    std::vector<Wave> rings;
    std::vector<Loot> loot;
    std::vector<Part> parts;
    std::vector<Pop> pops;
    std::vector<Block> blocks;
    std::vector<std::pair<int, int>> plates;
    std::set<int> rung;       // S tiles that are on
    std::map<int, int> index; // tile -> its number among tiles of the same letter
    std::vector<std::string> waves;
    size_t wave = 0;
    float waveT = 0;
    bool hasGate = false, solved = false;
    int melodyAt = 0;
    float hintT = -1;         // song stone playback
    int lastNote = -1;
    float noteT = 0, noteFlash[4] = {};
    float roomT = 0, banner = 0;
    std::string bannerText, bannerSub;
    float ambientBoost = 0, finaleT = 0;
    bool bossOn = false, dojo = false, roomDirty = false;

    // ---- player
    float x = 0, y = 0, z = 0, face = 0, vx = 0, vy = 0;
    int dir = 0;
    int hp = 8;
    float mp = 100, inv = 0, dashT = 0, dashCd = 0, dashX = 0, dashY = 0, atkT = 0, atkCd = 0, combo = 0, charge = 0, spinT = 0, walk = 0, fallT = 0, bubCd = 0, pushT = 0;
    int swing = 0, bossTries = 0;
    std::set<int> swingHit;
    float safeX = 0, safeY = 0, pitT = 0, happyT = 0;
    std::vector<std::pair<V, float>> ghosts;

    // ---- feel
    std::map<std::string, int> hits;  // what hurt Mochi, for tuning
    std::string hurtBy = "?";
    float shake = 0, stop = 0, flash = 0, kickX = 0, kickY = 0;
    std::vector<Fx> fx;
    std::vector<Tuft> tufts;
    std::vector<Pet> pets;
    std::vector<Print> prints;
    int chain = 0;            // hits in a row
    float chainT = 0, bossCard = 0, stepAt = 0, calm = 0;
    bool nineUsed = false;
    char guide = 0;           // the exit that leads on
    int page = PG_NONE;
    float introT = 0;
    int introAt = 0;
    int tipAt = -1, tipN = 0;
    float tipOk = 0;
    struct { int st = 0, kind = 0; float t = 0, x = 0, y = 0, pos = .5f, goal = .5f, vel = 0, zone = .3f, zv = 0, got = 0; } fish;
    float camX = 0, camY = 0;

    // ---- overlays
    struct Line { int who, mood; std::string text; };
    std::vector<Line> talk;
    size_t talkAt = 0;
    float talkT = 0;
    std::function<void()> talkEnd;
    Menu menu;
    float iris = 1;           // 1 open, 0 closed
    int irisDir = 0;
    std::function<void()> irisFn;
    int musicVol = 7, soundVol = 8;

    bool hintPlaying() const { return hintT >= 0; }
    void sfx(int id, float p = 1, float pan = 0) { if (visual) audio.sfx(id, p, pan); }
    float panOf(float X) const { return std::clamp((X - x) / 500, -.8f, .8f); }
    void effect(int kind, float X, float Y, float dur, float size, uint32_t col, float ang = 0) { if (visual) fx.push_back({kind, X, Y, 0, dur, ang, size, col}); }
    void kick(float ax, float ay, float n) { float l = std::max(1.f, std::hypot(ax, ay)); kickX = ax / l * n; kickY = ay / l * n; }
    bool wears(int c) const { return worn[0] == c || worn[1] == c; }

    // ------------------------------------------------------------- tiles
    char at(int i, int j) const { return i < 0 || j < 0 || i >= gw || j >= gh ? '#' : g[j][i]; }
    char under(float X, float Y) const { return at((int)std::floor(X / T), (int)std::floor(Y / T)); }
    static bool solidChar(char c) { return std::strchr("#f~aGLQDRISMZNHuCX", c) != nullptr; }
    int blockAt(int i, int j) const {
        for (size_t k = 0; k < blocks.size(); k++) if (blocks[k].x == i && blocks[k].y == j) return (int)k;
        return -1;
    }
    bool solid(int i, int j) const { return solidChar(at(i, j)) || blockAt(i, j) >= 0; }
    bool boxHits(float X, float Y, float hw, bool foe) const {
        for (float dx : {-hw, hw}) for (float dy : {-12.f, 6.f}) {
            int i = (int)std::floor((X + dx) / T), j = (int)std::floor((Y + dy) / T);
            if (solid(i, j)) return true;
            if (foe) { char c = at(i, j); if (c == 'o' || (c >= '1' && c <= '6')) return true; }
        }
        return false;
    }
    std::string key(char c, int i, int j) const { return roomId + ":" + c + std::to_string(i) + "," + std::to_string(j); }
    bool has(const std::string& f) const { return flags.count(f) != 0; }
    static V mid(int i, int j) { return {(i + .5f) * T, (j + .5f) * T}; }

    // Tiles reachable on foot from a tile (4-neighbour). dash also crosses 1-2 pits.
    std::vector<int> flood(int si, int sj, bool dash) const {
        std::vector<int> prev((size_t)gw * gh, -1);
        if (si < 0 || sj < 0 || si >= gw || sj >= gh) return prev;
        std::vector<int> q{sj * gw + si};
        prev[q[0]] = q[0];
        static const int D[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
        for (size_t h = 0; h < q.size(); h++) {
            int i = q[h] % gw, j = q[h] / gw;
            if (at(i, j) >= '1' && at(i, j) <= '6') continue;
            for (auto& d : D) {
                int ni = i + d[0], nj = j + d[1];
                if (dash) for (int k = 0; k < 2 && at(ni, nj) == 'o'; k++) { ni += d[0]; nj += d[1]; }
                if (solid(ni, nj) || at(ni, nj) == 'o' || prev[(size_t)nj * gw + ni] >= 0) continue;
                prev[(size_t)nj * gw + ni] = q[h];
                q.push_back(nj * gw + ni);
            }
        }
        return prev;
    }

    // ------------------------------------------------------------- saving
    std::string saveFile;  // tests write somewhere else
    std::string savePath() const { return saveFile.empty() ? saveDir() + "/save.txt" : saveFile; }
    void save() {
        if (noSave) return;
        std::error_code e;
        if (saveFile.empty()) std::filesystem::create_directories(saveDir(), e);
        std::string tmp = savePath() + ".new";
        {
            std::ofstream f(tmp);
            f << "mochi2 " << chimes << ' ' << hpMax << ' ' << mpMax << ' ' << atk << ' ' << coins << ' ' << keys << ' ' << trial << ' ' << kittens << ' '
              << kitGift << ' ' << falls << ' ' << naps << ' ' << bought[0] << ' ' << bought[1] << ' ' << bought[2] << ' ' << bought[3] << ' ' << (long)played << ' '
              << finished << ' ' << musicVol << ' ' << soundVol << ' ' << roomId << ' ' << (cameFrom.empty() ? "-" : cameFrom) << '\n';
            f << "#charms=" << charms << "\n#worn0=" << worn[0] << "\n#worn1=" << worn[1] << '\n';
            for (auto& q : tally) f << '#' << q.first << '=' << q.second << '\n';
            for (auto& s : flags) f << s << '\n';
            if (!f) return;  // keep the old save if the disk is full
        }
        std::filesystem::rename(tmp, savePath(), e);
    }
    bool load(bool peek = false) {
        std::ifstream f(savePath());
        std::string tag, r, from;
        int v[15];
        long t;
        bool fin;
        int mv, sv;
        if (!(f >> tag) || tag != "mochi2") return false;
        for (int& i : v) if (!(f >> i)) return false;
        if (!(f >> t >> fin >> mv >> sv >> r >> from)) return false;
        if (!find(r)) return false;
        musicVol = std::clamp(mv, 0, 10); soundVol = std::clamp(sv, 0, 10); finished = fin;
        if (peek) return true;
        chimes = std::clamp(v[0], 0, 5); hpMax = std::clamp(v[1], 8, 40); mpMax = std::clamp(v[2], 100, 400); atk = std::clamp(v[3], 0, 9);
        coins = std::max(0, v[4]); keys = std::clamp(v[5], 0, 9); trial = std::clamp(v[6], 0, 3); kittens = std::clamp(v[7], 0, 10); kitGift = v[8]; falls = v[9]; naps = v[10];
        for (int i = 0; i < 4; i++) bought[i] = std::clamp(v[11 + i], 0, 9);
        played = (double)t;
        roomId = r; cameFrom = from == "-" ? "" : from;
        flags.clear(); tally.clear();
        while (std::getline(f, r)) {
            size_t e = r.find('=');
            if (r.empty()) continue;
            if (r[0] == '#' && e != std::string::npos) tally[r.substr(1, e - 1)] = std::atoi(r.c_str() + e + 1); else flags.insert(r);
        }
        charms = tally["charms"] & ((1 << CHARM_N) - 1);
        for (int i = 0; i < 2; i++) { int w = tally["worn" + std::to_string(i)]; worn[i] = w >= 0 && w < CHARM_N && charms >> w & 1 ? w : -1; }
        for (const char* k : {"charms", "worn0", "worn1"}) tally.erase(k);
        return true;
    }
    static const Room* find(const std::string& id) {
        for (auto& r : ROOMS) if (id == r.id) return &r;
        return nullptr;
    }

    // -------------------------------------------------------------- rooms
    int bossArea() const { return roomId.size() == 2 && roomId[1] == '7' ? room->area : 0; }
    void enter(std::string id, const std::string& from) {
        const Room* r = find(id);
        if (!r) return;
        // A beaten boss room leads home.
        if (id.size() == 2 && id[1] == '7' && chimes >= r->area) { r = find("village"); id = "village"; }
        int oldArea = room->area;
        std::string old = roomId;
        roomId = id; room = r; cameFrom = from;
        foes.clear(); born.clear(); wipe = false; shots.clear(); zones.clear(); rings.clear(); loot.clear(); parts.clear(); pops.clear(); blocks.clear(); plates.clear(); rung.clear(); fx.clear(); tufts.clear(); pets.clear(); prints.clear(); fish = {}; nineUsed = false; chain = 0; index.clear(); ghosts.clear();
        waves.clear(); wave = 0; waveT = 0; hasGate = false; melodyAt = 0; hintT = -1; roomT = 0; bossOn = false; dojo = false;
        g.assign(r->map.begin(), r->map.end());
        gw = 0;
        for (auto& s : g) gw = std::max(gw, (int)s.size());
        gw = std::max(gw, 20);
        for (auto& s : g) s.resize((size_t)gw, '#');
        while (g.size() < 12) g.push_back(std::string((size_t)gw, '#'));
        gh = (int)g.size();
        solved = has(id + ":solved");
        bool cleared = solved || has(id + ":clear");
        std::map<char, int> count;
        float px = -1, py = -1;
        int en = 0;
        V sum{0, 0};
        for (int j = 0; j < gh; j++) for (int i = 0; i < gw; i++) {
            char& c = g[j][i];
            char was = c;
            index[j * gw + i] = count[c]++;
            V m = mid(i, j);
            if (c == '@') { px = m.x; py = m.y; c = '.'; }
            else if (c == 'N' && index[j * gw + i] < (int)r->npcs.size() && !std::strcmp(r->npcs[index[j * gw + i]], "@")) { if (px < 0) { px = m.x; py = m.y; } c = '.'; }
            else if (c == 'G') { hasGate = true; if (solved) c = ','; }
            else if ((c == 'L' || c == 'Q') && has(id + ":" + c)) c = ',';
            else if (c == 'D') { if (chimes >= needNear(i, j)) c = ','; }
            else if ((c == 'R' || c == 'I') && has(key(c, i, j))) c = '.';
            else if (c == 'K' && has(key(c, i, j))) c = '.';
            else if (c == 'B') { c = '.'; blocks.push_back({i, j, m.x, m.y, 0, 0, false}); }
            else if (c == 'P') plates.push_back({i, j});
            else if (c == 'S' && solved) rung.insert(j * gw + i);
            else if (c == 'A' || c == 'T') { for (int b = -1; b <= 0; b++) for (int a = -1; a <= 1; a++) if (a || b) if (j + b >= 0 && i + a >= 0 && i + a < gw) g[j + b][i + a] = 'a'; }
            else if (c == 'X') { c = '.'; }
            else if (std::strchr("smcjbgwpxh", c)) { c = i && g[j][i - 1] == 'i' ? 'i' : '.'; if (!cleared) spawn(was, m.x, m.y); }
            if (was >= '1' && was <= '6') for (auto& e : r->exits) if (e.id == was && from == e.to) { sum = sum + m; en++; }
        }
        if (state == ST_FINALE) for (auto& s : g) for (char& c : s) { if (c == 'N') c = '.'; }  // everybody is at the tower
        else if (id == "village" && chimes >= 5) { g[8][21] = 'N'; index[8 * gw + 21] = 6; }  // Hush moves in
        for (int j = 0; j < gh; j++) for (int i = 0; i < gw; i++) if (r->map.size() > (size_t)j && i < (int)std::strlen(r->map[j]) && (r->map[j][i] == 'A' || r->map[j][i] == 'T')) g[j][i] = 'a';
        hatch();
        if (en) {
            px = sum.x / en; py = sum.y / en;
            // step inside from the edge
            for (int k = 0; k < 4 && (under(px, py) >= '1' && under(px, py) <= '6'); k++) {
                if (px < 2 * T) px += T; else if (px >= (gw - 2) * T) px -= T; else if (py < 2 * T) py += T; else py -= T;
            }
            if (boxHits(px, py, 14, false)) py += 20;
        } else if (id == "village" && !from.empty()) { px = 19.5f * T; py = 8.5f * T; }
        else if (px < 0) { px = gw * T / 2.f; py = (gh - 3.5f) * T; }
        x = safeX = px; y = safeY = py; vx = vy = 0; dashT = atkT = spinT = charge = fallT = pushT = 0; atkCd = .15f; inv = .8f;
        if (id == "village" && from.empty()) { dir = 0; face = PI / 2; }
        if (hasGate && !solved) for (auto w : r->waves) waves.push_back(w);
        camX = x - SW / 2.f; camY = y - SH / 2.f; clampCam();
        if (oldArea != r->area || banner <= 0) if (old != id && oldArea != r->area) { banner = 3.2f; bannerText = r->name; bannerSub = objective(); }
        if (old != id && oldArea == r->area && std::strcmp(find(old) ? find(old)->name : "", r->name)) { banner = 2.4f; bannerText = r->name; bannerSub = ""; }
        roomDirty = true;
        plant();
        findGuide();
        music();
        if (int a = bossArea()) { spawnBoss(a); say(("boss" + std::to_string(a)).c_str(), [this] { bossOn = true; bossCard = 2.6f; music(); sfx(SX_ROAR); shake = 10; }); }
        else save();
    }
    // Tall grass, and the kittens that already live in the village.
    void plant() {
        if (bossArea()) return;
        for (int j = 0; j < gh; j++) for (int i = 0; i < gw; i++) {
            if (at(i, j) != '.' || at(i, j + 1) == 'o') continue;
            bool lush = noise(i * .42f + room->area * 9, j * .42f + roomId[1]) > (room->area < 2 ? .56f : .68f);
            for (int k = 0; k < (lush ? 4 : 1); k++) {
                float h = hash2(i * 9 + k, j * 7 + 3);
                if (!lush && h > .13f) continue;
                tufts.push_back({(i + .16f + .68f * hash2(i * 5 + k, j)) * T, (j + .28f + (k + .3f) * (lush ? .24f : .3f)) * T, 0, 0, (int)(h * 97) % 3, false});
            }
        }
        if (roomId == "village") for (int k = 0; k < kittens; k++) { V m = mid(12 + k * 3 % 13, k % 2 ? 9 : 12); pets.push_back({m.x, m.y, m.x, m.y, frand(0, 3), k % 4, 0}); }
    }
    // First step of the shortest road to the next boss.
    void findGuide() {
        guide = 0;
        static const char* goal[] = {"w7", "s7", "c7", "p7", "t7"};
        if (chimes >= 5 || dojo) return;
        std::map<std::string, char> first;
        std::vector<const Room*> q;
        for (auto& e : room->exits) if (!first.count(e.to)) { first[e.to] = e.id; q.push_back(find(e.to)); }
        for (size_t h = 0; h < q.size(); h++) {
            if (!q[h]) continue;
            if (!std::strcmp(q[h]->id, goal[chimes])) { guide = first[q[h]->id]; return; }
            for (auto& e : q[h]->exits) if (e.to != roomId && !first.count(e.to)) { first[e.to] = first[q[h]->id]; q.push_back(find(e.to)); }
        }
    }
    int needNear(int i, int j) const {
        int best = 99, need = 0;
        for (int b = 0; b < gh; b++) for (int a = 0; a < gw; a++) {
            char c = at(a, b);
            if (c < '1' || c > '6') continue;
            int d = std::abs(a - i) + std::abs(b - j);
            if (d < best) { best = d; need = 0; for (auto& e : room->exits) if (e.id == c) need = e.need; }
        }
        return need;
    }
    void music() {
        if (!visual) return;
        int s = 0;
        if (state == ST_TITLE || state == ST_FINALE || state == ST_CREDITS) s = 0;
        else if (state == ST_INTRO) s = 6;
        else if (bossArea()) s = !bossOn ? 6 : bossArea() == 5 ? 8 : 7;
        else if (dojo) s = 7;
        else s = room->area + 1;
        audio.play(s); audio.place(state == ST_PLAY ? room->area : -1, chimes);
    }
    std::string objective() const {
        static const char* o[] = {"West: find the Chime of Laughter", "South: find the Chime of Courage", "East: find the Chime of Memory", "North: find the Chime of Warmth", "North-east: find Hush", "Morning, at last"};
        return o[std::min(chimes, 5)];
    }
    void go(std::function<void()> fn) { if (irisDir) return; irisDir = -1; irisFn = fn; }
    void travel(const std::string& id) { std::string f = roomId; go([=] { enter(id, f); }); }
    void retry() { std::string id = roomId, f = cameFrom; bool dj = dojo; go([=] { if (dj) startTrial(); else enter(id, f); hp = hpMax; mp = (float)mpMax; state = ST_PLAY; }); }
    void clampCam() {
        camX = std::clamp(camX, 0.f, (float)std::max(0, gw * T - SW)); camY = std::clamp(camY, 0.f, (float)std::max(0, gh * T - SH));
    }

    // ------------------------------------------------------------ dialogue
    void say(const char* id, std::function<void()> end = nullptr) {
        talk.clear(); talkAt = 0; talkT = 0; talkEnd = end;
        auto it = SCENES.find(id);
        if (it != SCENES.end()) for (auto l : it->second) talk.push_back({l[0] - '0', l[1] - '0', l + 2});
        if (talk.empty() && end) { talkEnd = nullptr; end(); }
    }
    void read(const std::string& s) { talk = {{-1, 0, s}}; talkAt = 0; talkT = 0; talkEnd = nullptr; }
    void tickTalk() {
        const Line& l = talk[talkAt];
        size_t before = (size_t)(talkT * 45);
        talkT += DT;
        size_t now_ = (size_t)(talkT * 45);
        if (now_ != before && now_ < l.text.size() && now_ % 3 == 0) { static const float P[] = {1.25f, 1.4f, .85f, 1.05f, 1.f, .7f, 1.1f, 1.6f}; sfx(SX_BLIP, l.who < 0 ? 1 : P[l.who]); }
        if (in.hit[K_ATK] || in.hit[K_USE]) {
            if (now_ < l.text.size()) talkT = 99;
            else {
                talkT = 0; sfx(SX_OK);
                if (++talkAt >= talk.size()) { talk.clear(); atkCd = .25f; auto f = talkEnd; talkEnd = nullptr; if (f) f(); }
            }
        }
    }

    // -------------------------------------------------------------- effects
    void burst(float X, float Y, int n, uint32_t col, float sp = 160, int kind = 0, float size = 5) {
        if (!visual) return;
        for (int i = 0; i < n && parts.size() < 700; i++) {
            float a = frand(0, 2 * PI), s = frand(.3f, 1) * sp, l = frand(.3f, .7f);
            parts.push_back({X, Y, s * std::cos(a), s * std::sin(a) - (kind == 1 ? 120 : 0), kind == 1 ? 700.f : 0, l, l, size * frand(.6f, 1.3f), col, kind});
        }
    }
    // Streaks thrown forward out of a hit.
    void spray(float X, float Y, int n, uint32_t col, float sp, float ang, float wide) {
        if (!visual) return;
        for (int i = 0; i < n && parts.size() < 700; i++) { float a = ang + frand(-wide, wide), s = frand(.4f, 1) * sp, l = frand(.12f, .26f); parts.push_back({X, Y, s * std::cos(a), s * std::sin(a), 0, l, l, 3, col, 5}); }
    }
    void puff(float X, float Y, int n = 1, uint32_t col = 0xf4d9b0, float size = 9) {
        if (!visual) return;
        for (int i = 0; i < n && parts.size() < 700; i++) { float l = frand(.25f, .5f); parts.push_back({X + frand(-8, 8), Y + frand(-4, 4), frand(-50, 50), frand(-50, -5), 0, l, l, size * frand(.7f, 1.2f), col, 3}); }
    }
    void pop(float X, float Y, const std::string& s, uint32_t col) { if (visual) pops.push_back({X, Y, 0, s, col}); }

    // ----------------------------------------------------------------- foes
    static float baseHp(char k) {
        switch (k) { case 's': return 6; case 'm': return 8; case 'c': return 11; case 'j': return 9; case 'b': return 7; case 'g': return 24; case 'w': return 13; case 'p': return 16; case 'x': return 20; case 'h': return 16; }
        return 10;
    }
    void spawn(char k, float X, float Y, float delay = .7f) {
        float h = baseHp(k) + room->area * (k == 's' || k == 'm' ? 2.f : 1.f);
        Foe f{k, X, Y, h, h};
        f.t = frand(.4f, 1.4f); f.cd = frand(1.f, 2.4f); f.a = frand(0, 6.28f);
        f.id = ++foeId; f.spawn = delay;
        born.push_back(f);
    }
    void hatch() { foes.insert(foes.end(), born.begin(), born.end()); born.clear(); }
    void spawnBoss(int a) {
        static const char K[] = {0, 'P', 'C', 'M', 'O', 'H'};
        static const float H[] = {0, 105, 280, 420, 560, 900};
        // Every nap in the same boss room makes the next try a little shorter.
        float h = H[a] * (1 - .1f * std::min(bossTries, 4));
        Foe f{K[a], gw * T / 2.f, 5.6f * T, h, h};
        f.boss = true; f.t = 1; f.spawn = 0; f.id = ++foeId;
        foes.push_back(f);
    }
    Foe* boss() { for (auto& f : foes) if (f.boss) return &f; return nullptr; }
    static const char* bossName(char k) { return k == 'P' ? "The Grand Pudding" : k == 'C' ? "Captain Clawdia" : k == 'M' ? "Digby the Loud" : k == 'O' ? "Madame Hoot" : "Hush"; }

    void hurtFoe(Foe& f, float d, float fx, float fy, float push = 260) {
        if (f.dead || f.spawn > 0 || (f.boss && !bossOn)) return;
        if (f.alpha < .5f || (f.boss && f.z > 70)) return;
        f.hp -= d; f.flash = .12f; f.sq = .25f;
        float l = std::max(1.f, dist(f.x, f.y, fx, fy));
        if (!f.boss && f.k != 'g') { f.kx = (f.x - fx) / l * push; f.ky = (f.y - fy) / l * push; }
        bool big = d >= 3 + atk;
        float ang = std::atan2(f.y - fy, f.x - fx);
        pop(f.x + frand(-14, 14), f.y - 60 - f.z, std::to_string((int)std::ceil(d)) + (big ? "!" : ""), big ? 0xffd766 : 0xffffff);
        effect(FX_STAR, f.x - (f.x - fx) / l * f.r() * .5f, f.y - 26 - f.z - (f.y - fy) / l * f.r() * .4f, big ? .20f : .15f, big ? 44.f : 30.f, 0xfff3b0, frand(0, 3));
        spray(f.x, f.y - 26 - f.z, big ? 9 : 5, 0xfff3b0, big ? 620.f : 460.f, ang, .7f);
        burst(f.x, f.y - 26 - f.z, big ? 7 : 4, 0xffffff, 240, 1, 5);
        sfx(big ? SX_HITBIG : SX_HIT, frand(.92f, 1.1f) * (f.boss ? .8f : 1), panOf(f.x)); stop = std::max(stop, big ? .085f : .05f);
        kick(f.x - fx, f.y - fy, big ? 9.f : 5.f);
        chain++; chainT = 2.6f; tally["chain"] = std::max(tally["chain"], chain);
        if (chain % 10 == 0) { for (int i = 0; i < 2; i++) drop(f.x, f.y, 0); pop(x, y - 116, std::to_string(chain) + " hits!", 0xffd766); sfx(SX_HEART, 1.3f); }
        if (f.hp <= 0) {
            f.dead = true;
            if (f.boss) { bossDown(f); return; }
            sfx(SX_KILL, frand(.9f, 1.2f), panOf(f.x)); tally["kills"]++;
            effect(FX_POOF, f.x, f.y - 22 - f.z, .5f, 44, 0xfff0dc); effect(FX_RING, f.x, f.y - 20, .3f, 70, 0xffffff);
            burst(f.x, f.y - 24, 9, 0xffd766, 330, 2, 9); burst(f.x, f.y - 24, 10, 0xffaeb5, 260, 1, 6); shake = std::max(shake, 5.f);
            int n = 1 + (int)frand(0, 2.6f) + (f.k == 'g' || f.k == 'x') + (wears(CH_COIN) ? 1 : 0);
            for (int i = 0; i < n; i++) drop(f.x, f.y, 0);
            if (frand(0, 1) < (hp <= 4 ? .3f : .13f)) drop(f.x, f.y, 1);
        }
    }
    void drop(float X, float Y, int kind) { loot.push_back({X, Y, frand(-90, 90), frand(-90, 90), 10, frand(160, 260), 0, kind}); }
    void bossDown(Foe& f) {
        wipe = true;
        shake = 18; flash = 1; stop = .35f; bossOn = false;
        sfx(SX_BOOM); sfx(SX_KILL);
        for (auto& o : foes) if (!o.boss && !o.dead) { o.dead = true; burst(o.x, o.y - 20, 12, 0xffd3e6); }
        burst(f.x, f.y - 60, 70, 0xffd766, 560, 2, 14); burst(f.x, f.y - 60, 30, 0xffffff, 460, 1, 8); for (int i = 0; i < 5; i++) effect(FX_POOF, f.x + frand(-70, 70), f.y - frand(10, 120), .6f + i * .12f, 70, 0xfff0dc); effect(FX_RING, f.x, f.y - 40, .7f, 420, 0xfff3b0);
        int a = room->area;
        if (visual) audio.play(0);
        if (a == 5) {
            f.dead = false; f.hp = 1; f.k = 'H'; f.st = 99; f.alpha = 1; f.z = 0;  // she stays, tired
            chimes = 5; finished = true; save();
            say("hushend", [this] { startFinale(); });
            return;
        }
        chimes = a; bossTries = 0; hp = hpMax; happyT = 3;
        sfx(SX_WIN);
        say(("chime" + std::to_string(a)).c_str(), [this] { mp = (float)mpMax; travel("village"); });
        save();
    }
    void shoot(float X, float Y, float ang, float sp, int kind, int dmg = 1, float r = 11, float life = 5, float home = 0) {
        shots.push_back({X, Y, sp * std::cos(ang), sp * std::sin(ang), r, life, dmg, kind, false, home});
    }
    void warn(float X, float Y, float r, float dur, int dmg, int kind = 0) { zones.push_back({X, Y, r, 0, dur, dmg, kind, false}); }
    float aim(const Foe& f) const { return std::atan2(y - f.y, x - f.x); }
    void moveFoe(Foe& f, float dx, float dy, bool fly) {
        float hw = 18;
        auto hit = [&](float X, float Y) {
            if (fly || f.boss) { float m = f.boss ? 2.4f * T : T * 1.2f; return X < m || Y < (f.boss ? 2.2f * T : m) || X > gw * T - m || Y > gh * T - (f.boss ? 1.6f * T : m) || (!f.boss && std::strchr("#aGLQDRI123456", at((int)(X / T), (int)(Y / T)))); }
            return boxHits(X, Y, hw, true);
        };
        if (!hit(f.x + dx, f.y)) f.x += dx; else { f.vx = -f.vx; f.n |= 256; }
        if (!hit(f.x, f.y + dy)) f.y += dy; else { f.vy = -f.vy; f.n |= 256; }
    }
    void tickFoe(Foe& f) {
        if (f.spawn > 0) { f.spawn -= DT; return; }
        f.flash = std::max(0.f, f.flash - DT); f.sq *= .86f;
        f.kx *= .86f; f.ky *= .86f;
        bool fly = std::strchr("jbwh", f.k) != nullptr;
        if (f.boss) { if (bossOn) tickBoss(f); return; }
        moveFoe(f, f.kx * DT, f.ky * DT, fly);
        float d = dist(x, y, f.x, f.y), a = aim(f);
        bool see = d < 520 || (hasGate && !solved);  // in a closed room nobody hides in a corner
        f.t -= DT; f.cd -= DT;
        if (std::fabs(x - f.x) > 6) f.face = x > f.x ? 1.f : -1.f;
        int touch = 0;
        switch (f.k) {
        case 's':
            if (f.st == 0) { f.z = 0; if (f.t < .18f) f.sq = .22f; if (f.t <= 0) { f.st = 1; f.t = .5f; float b = see ? a + frand(-.4f, .4f) : frand(0, 6.28f); f.vx = std::cos(b) * 190; f.vy = std::sin(b) * 190; } }
            else { f.z = 46 * std::sin(PI * (1 - f.t / .5f)); moveFoe(f, f.vx * DT, f.vy * DT, false); if (f.t <= 0) { f.st = 0; f.t = frand(.5f, 1.1f); f.sq = -.25f; } }
            touch = 1; break;
        case 'm':
            if (f.st == 0) {
                if (see && d < 190) moveFoe(f, -std::cos(a) * 80 * DT, -std::sin(a) * 80 * DT, false);
                if (see && f.cd <= 0) { f.st = 1; f.t = .5f; }
            } else { f.sq = .3f * std::sin(f.t * 30); if (f.t <= 0) { for (int i = -1; i <= 1; i++) shoot(f.x, f.y - 20, a + i * .35f, 175, SH_SPORE, 1, 11, 2.8f); sfx(SX_SHOOT, .7f); f.st = 0; f.cd = frand(1.8f, 2.8f); f.sq = -.3f; } }
            touch = 1; break;
        case 'c':
            if (f.st == 0) {
                f.a += DT; moveFoe(f, std::cos(f.a * 1.3f) * 95 * DT, (see ? (y > f.y ? 22 : -22) : 0) * DT, false);
                if (see && d < 400 && f.cd <= 0) { f.st = 1; f.t = .5f; sfx(SX_WARN); }
            } else if (f.st == 1) { if (f.t <= 0) { f.st = 2; f.t = .55f; f.vx = std::cos(a) * 430; f.vy = std::sin(a) * 430; } }
            else if (f.st == 2) { moveFoe(f, f.vx * DT, f.vy * DT, false); if (f.t <= 0) { f.st = 3; f.t = .9f; } }
            else if (f.t <= 0) { f.st = 0; f.cd = frand(1, 2); }
            touch = 1; break;
        case 'j':
            f.a += DT * 2; f.z = 10 + 6 * std::sin(f.a);
            if (see) moveFoe(f, std::cos(a) * 52 * DT, std::sin(a) * 52 * DT, true);
            if (see && f.cd <= 0) { f.sq = .3f; for (int i = 0; i < 6; i++) shoot(f.x, f.y - 24, i * PI / 3 + f.a, 140, SH_DROP, 1, 11, 2.8f); sfx(SX_SHOOT, 1.2f); f.cd = frand(2.6f, 3.6f); }
            touch = 1; break;
        case 'b':
            f.a += DT * 1.6f; f.z = 26 + 5 * std::sin(clock * 9);
            if (f.st == 0) { float tx = x + 190 * std::cos(f.a), ty = y + 150 * std::sin(f.a); if (see) { float q = std::atan2(ty - f.y, tx - f.x); moveFoe(f, std::cos(q) * 150 * DT, std::sin(q) * 150 * DT, true); } if (see && f.cd <= 0) { f.st = 1; f.t = .35f; sfx(SX_WARN); } }
            else if (f.st == 1) { if (f.t <= 0) { f.st = 2; f.t = .7f; f.vx = std::cos(a) * 390; f.vy = std::sin(a) * 390; } }
            else { f.z = 12; moveFoe(f, f.vx * DT, f.vy * DT, true); if (f.t <= 0) { f.st = 0; f.cd = frand(1.2f, 2.4f); } }
            touch = f.st == 2; break;
        case 'g':
            if (f.st == 0) { if (see) moveFoe(f, std::cos(a) * 58 * DT, std::sin(a) * 58 * DT, false); if (d < 135 && f.cd <= 0) { f.st = 1; f.t = .75f; warn(f.x, f.y, 135, .75f, 2); sfx(SX_WARN, .6f); } }
            else if (f.st == 1) { f.z = 34 * std::sin(PI * std::clamp(1 - f.t / .75f, 0.f, 1.f)); if (f.t <= 0) { f.z = 0; f.st = 2; f.t = 1.2f; f.sq = -.3f; shake = std::max(shake, 7.f); } }
            else if (f.t <= 0) { f.st = 0; f.cd = 1; }
            touch = 1; break;
        case 'w':
            f.a += DT * 2; f.z = 14 + 7 * std::sin(f.a);
            if (see) { float w = d > 300 ? 1.f : d < 210 ? -1.f : 0; moveFoe(f, (std::cos(a) * w * 95 - std::sin(a) * 50) * DT, (std::sin(a) * w * 95 + std::cos(a) * 50) * DT, true); }
            if (see && f.cd <= 0) { if (f.st < 3) { shoot(f.x, f.y - 28, a, 250, SH_ICE, 1, 10); sfx(SX_SHOOT, 1.5f); f.cd = .22f; f.st++; } else { f.st = 0; f.cd = frand(1.8f, 2.6f); } }
            touch = 1; break;
        case 'p':
            if (f.st == 0) { if (see) moveFoe(f, std::cos(a) * 38 * DT, std::sin(a) * 38 * DT, false); if (see && f.cd <= 0) { f.st = 1; f.t = .5f; sfx(SX_WARN); } }
            else if (f.st == 1) { f.sq = .3f; if (f.t <= 0) { f.st = 2; f.t = 1.f; f.n = 0; f.vx = std::cos(a) * 480; f.vy = std::sin(a) * 480; } }
            else if (f.st == 2) { moveFoe(f, f.vx * DT, f.vy * DT, false); if (f.n & 256) { f.n = 0; f.phase++; shake = std::max(shake, 3.f); } if (f.t <= 0) { f.st = 3; f.t = 1.1f; } }
            else if (f.t <= 0) { f.st = 0; f.cd = frand(1, 2); }
            touch = 1; break;
        case 'x':
            if (f.st == 0) { if (see) moveFoe(f, (std::cos(a) * 85 - std::sin(a) * 40) * DT, (std::sin(a) * 85 + std::cos(a) * 40) * DT, false); if (see && f.cd <= 0) { f.st = 1; f.t = .3f; } }
            else if (f.st == 1) {
                f.alpha = std::max(0.f, f.t / .3f);
                if (f.t <= 0) {
                    float b = std::atan2(-(dir == 1 ? -1.f : dir == 0 ? 1.f : 0.f), -(dir == 2 ? 1.f : dir == 3 ? -1.f : 0.f));
                    float nx = x + std::cos(b) * 130, ny = y + std::sin(b) * 130;
                    burst(f.x, f.y - 20, 10, 0x9a7cff);
                    if (!boxHits(nx, ny, 18, true)) { f.x = nx; f.y = ny; }
                    burst(f.x, f.y - 20, 10, 0x9a7cff); f.st = 2; f.t = .5f; f.alpha = 1; sfx(SX_WARN, 1.3f);
                }
            } else if (f.st == 2) { f.sq = .25f; if (f.t <= 0) { f.st = 3; f.t = .4f; f.vx = std::cos(a) * 520; f.vy = std::sin(a) * 520; } }
            else if (f.st == 3) { f.z = 30 * std::sin(PI * f.t / .4f); moveFoe(f, f.vx * DT, f.vy * DT, false); if (f.t <= 0) { f.z = 0; f.st = 4; f.t = .8f; } }
            else if (f.t <= 0) { f.st = 0; f.cd = frand(1.2f, 2.4f); }
            touch = f.st >= 2 && f.st < 4 ? 1 : 0; break;
        case 'h':
            f.a += DT; f.z = 12 + 6 * std::sin(f.a * 2.4f);
            if (f.st == 0) { f.alpha = std::max(.22f, f.alpha - DT * 2); if (see) moveFoe(f, std::cos(a) * 115 * DT, std::sin(a) * 115 * DT, true); if (d < 150 || f.t < -3) { f.st = 1; f.t = 2.4f; f.cd = .6f; } }
            else { f.alpha = std::min(1.f, f.alpha + DT * 3); moveFoe(f, std::cos(a) * 34 * DT, std::sin(a) * 34 * DT, true); if (f.cd <= 0) { shoot(f.x, f.y - 24, a, 150, SH_ORB, 1, 11, 3.2f, 1.2f); sfx(SX_SHOOT, .6f); f.cd = 1; } if (f.t <= 0) { f.st = 0; f.t = 1.2f; } }
            touch = f.st; break;
        }
        if (touch && f.z < 38 && d < f.r() + 14) {
            if (dashT > 0 && chimes >= 3) { if (!(f.n & 512)) { f.n |= 512; hurtFoe(f, 3 + atk, x, y, 420); } }
            else { hurtBy = std::string("touch ") + f.k; hurt(1, f.x, f.y); }
        } else if (dashT <= 0) f.n &= ~512;
    }
    void ringOf(float X, float Y, int n, float sp, int kind, float off = 0, int dmg = 1) { for (int i = 0; i < n; i++) shoot(X, Y, off + i * 2 * PI / n, sp, kind, dmg); }
    void tickBoss(Foe& f) {
        float a = aim(f), d = dist(x, y, f.x, f.y);
        f.t -= DT; f.a += DT;
        if (std::fabs(x - f.x) > 20) f.face = x > f.x ? 1.f : -1.f;
        int ph = f.hp < f.max * .33f ? 2 : f.hp < f.max * .66f ? 1 : 0;
        bool newPhase = ph > f.phase;
        if (newPhase) { f.phase = ph; sfx(SX_ROAR); shake = 12; burst(f.x, f.y - 60, 30, 0xffffff, 300); drop(f.x, f.y, 1); if (ph == 2) drop(f.x, f.y, 1); }
        float fast = 1 - .18f * ph;
        auto next = [&](int s, float t) { f.st = s; f.t = t; };
        int touch = 1;
        switch (f.k) {
        case 'P':  // hop, hop, hop, wobble
            if (newPhase) for (int i = 0; i < 2 + ph; i++) spawn('s', f.x + frand(-160, 160), f.y + frand(20, 120));
            if (f.st == 0) { f.z = 0; f.sq = .12f * std::sin(f.a * 9); if (f.t < .3f) f.sq = .2f; if (f.t <= 0) { f.n = (f.n & 255) + 1; f.vx = (x - f.x) / .85f; f.vy = (y - f.y) / .85f; warn(x, y, 100, .85f, 1); next(1, .85f); sfx(SX_DASH, .5f); } }
            else if (f.st == 1) { f.z = 190 * std::sin(PI * std::clamp(1 - f.t / .85f, 0.f, 1.f)); moveFoe(f, f.vx * DT, f.vy * DT, true); touch = 0;
                if (f.t <= 0) { f.z = 0; f.sq = -.35f; shake = 12; sfx(SX_BOOM); if (ph) rings.push_back({f.x, f.y, 70, 280, 380.f + ph * 80, 1, false}); next((f.n & 255) >= 3 ? 2 : 0, (f.n & 255) >= 3 ? 1.f : .55f * fast); } }
            else if (f.st == 2) { f.sq = .16f * std::sin(f.a * 34); if (f.t <= 0) { ringOf(f.x, f.y - 40, 9 + ph * 3, 190, SH_SPORE, f.a); sfx(SX_SHOOT, .5f); f.n = 0; next(0, 1.9f * fast); } }
            break;
        case 'C':
            if (newPhase) spawn('c', 5 * T, 5 * T), spawn('c', (gw - 5.f) * T, 5 * T);
            if (f.st == 0) { moveFoe(f, std::cos(f.a * 1.1f) * 170 * DT, (y - f.y) * .35f * DT, true); if (f.t <= 0) { f.n = ((f.n & 255) + 1) % 3; if (f.n == 0) { next(1, .7f * fast); sfx(SX_WARN); } else if (f.n == 1) next(4, .1f); else { next(6, 0); } } }
            else if (f.st == 1) { f.sq = .15f; f.vx = std::cos(a); f.vy = std::sin(a); if (f.t <= 0) { next(2, .8f); sfx(SX_ROAR, 1.4f); } }
            else if (f.st == 2) { moveFoe(f, f.vx * 620 * DT, f.vy * 620 * DT, true); if (visual) burst(f.x, f.y, 1, 0xfff0d0, 60); if (f.t <= 0) { if (ph && !(f.phase & 16)) { f.phase |= 16; next(1, .45f); } else { f.phase &= 15; next(3, 1.3f); } } }
            else if (f.st == 3) { f.sq = .06f * std::sin(f.a * 14); if (f.t <= 0) next(0, 1.6f * fast); }
            else if (f.st == 4) { if (f.t <= 0) { for (int i = -3 - ph; i <= 3 + ph; i++) shoot(f.x, f.y - 60, a + i * .24f, 210, SH_DROP, 1, 14); sfx(SX_BUBBLE, .6f); if (++f.vx > 2.5f + ph) { f.vx = 0; next(0, 1.8f * fast); } else f.t = .45f; } }
            else if (f.st == 6) { if (f.t <= 0) { warn(x + frand(-20, 20), y + frand(-20, 20), 88, .7f, 1); sfx(SX_WARN, .7f); f.t = .36f; if (++f.vy > 4.5f + ph * 1.5f) { f.vy = 0; next(0, 1.6f * fast); } } }
            break;
        case 'M':
            if (newPhase) for (int i = 0; i < 2; i++) spawn(ph == 2 ? 'g' : 'b', (5 + i * (gw - 10.f)) * T, 6 * T);
            if (f.st == 0) { if (f.t <= 0) { next(1, .5f); sfx(SX_PUSH); } }
            else if (f.st == 1) { f.alpha = std::max(0.f, f.t / .5f); if (f.t <= 0) next(2, frand(1.4f, 2.2f) * fast); }
            else if (f.st == 2) { f.alpha = 0; touch = 0; moveFoe(f, std::cos(a) * 250 * DT, std::sin(a) * 250 * DT, true); if (visual && frand(0, 1) < .6f) burst(f.x + frand(-20, 20), f.y, 1, 0xa88590, 90, 1, 7); if (f.t <= 0) { warn(f.x, f.y, 125, .6f, 2); next(3, .6f); sfx(SX_WARN, .5f); } }
            else if (f.st == 3) { touch = 0; if (f.t <= 0) { f.alpha = 1; f.sq = -.4f; shake = 13; sfx(SX_BOOM); ringOf(f.x, f.y - 30, 8 + ph * 3, 210, SH_CRYSTAL, a); if (ph == 2) rings.push_back({f.x, f.y, 70, 280, 480, 1, false}); next(4, 1.3f); } }
            else if (f.st == 4) { if (f.t <= 0) { f.n = ((f.n & 255) + 1) % 2; next(5 + f.n, 0); f.vx = 0; } }
            else if (f.st == 5) { if (f.t <= 0) { for (int i = -1 - ph; i <= 1 + ph; i++) shoot(f.x, f.y - 60, a + i * .22f, 290, SH_CRYSTAL, 1, 12); sfx(SX_SHOOT, .8f); f.t = .5f; if (++f.vx > 2.5f) next(0, 1.5f * fast); } }
            else { if (f.t <= 0) { shake = std::max(shake, 6.f); for (int i = 0; i < 2 + ph; i++) warn(x + frand(-190, 190), y + frand(-150, 150), 74, .85f, 1, 1); warn(x, y, 74, .85f, 1, 1); f.t = .55f; if (++f.vx > 3.5f + ph) next(0, 1.6f * fast); } }
            break;
        case 'O':
            if (newPhase) for (int i = 0; i < 2; i++) spawn(ph == 2 ? 'w' : 'p', (5 + i * (gw - 10.f)) * T, 7 * T);
            f.z = f.st == 3 ? 10 : 34 + 9 * std::sin(f.a * 3);
            if (f.st == 0) { float tx = gw * T / 2.f + std::cos(f.a * .8f) * 480, ty = 4.6f * T + std::sin(f.a * 1.6f) * 90; moveFoe(f, (tx - f.x) * 1.7f * DT, (ty - f.y) * 1.7f * DT, true); if (f.t <= 0) { f.n = ((f.n & 255) + 1) % 4; f.vx = f.vy = 0; if (f.n == 1) next(1, .4f); else if (f.n == 2) { next(2, .65f); sfx(SX_WARN); } else if (f.n == 3) { next(5, .3f); f.phase |= 16 * (frand(0, 1) < .5f); } else next(6, .2f); } }
            else if (f.st == 1) { if (f.t <= 0) { for (int i = -2 - ph; i <= 2 + ph; i++) shoot(f.x, f.y - 60, a + i * .19f, 270, SH_FEATHER, 1, 11); sfx(SX_DASH, 1.3f); f.t = .42f; if (++f.vx > 2.5f + ph) next(0, 1.5f * fast); } }
            else if (f.st == 2) { f.sq = .15f; if (f.t <= 0) { f.vx = std::cos(a) * 680; f.vy = std::sin(a) * 680; next(3, .75f); sfx(SX_ROAR, 1.6f); } }
            else if (f.st == 3) { moveFoe(f, f.vx * DT, f.vy * DT, true); if (f.t <= 0) next(4, 1.4f); }
            else if (f.st == 4) { f.z = 8; if (f.t <= 0) next(0, 1.3f * fast); }
            else if (f.st == 5) { if (f.t <= 0) { bool left = f.phase & 16; int gap = 3 + (int)frand(0, 6); for (int i = 0; i < gh - 3; i++) if (std::abs(i - gap) > 1) shoot(left ? 1.6f * T : (gw - 1.6f) * T, (i + 2.f) * T, left ? 0 : PI, 230, SH_FEATHER, 1, 11, 7); sfx(SX_DASH, .7f); f.t = 1.05f; if (++f.vx > 2.5f + ph) { f.phase &= 15; next(0, 2.f * fast); } } }
            else { if (f.t <= 0) { ringOf(f.x, f.y - 50, 12 + ph * 3, 180, SH_ICE, f.a * 3); sfx(SX_ICE); f.t = .55f; if (++f.vx > 1.5f + ph) next(0, 1.5f * fast); } }
            break;
        case 'H': {
            if (f.st == 99) return;
            if (f.hp < f.max * .5f && !has("hushmid")) { flags.insert("hushmid"); shots.clear(); zones.clear(); say("hushmid"); next(0, .8f); return; }
            if (newPhase) for (int i = 0; i < 2; i++) spawn(ph == 2 ? 'h' : 'x', (6 + i * (gw - 12.f)) * T, 6 * T);
            touch = f.st != 1;
            f.z = 8 + 4 * std::sin(f.a * 3);
            auto blink = [&](float X, float Y) { burst(f.x, f.y - 40, 22, 0xb79bff, 260); f.x = std::clamp(X, 4.f * T, (gw - 4.f) * T); f.y = std::clamp(Y, 3.5f * T, (gh - 3.f) * T); burst(f.x, f.y - 40, 22, 0xb79bff, 260); sfx(SX_DASH, 1.6f); };
            if (f.st == 0) { f.alpha = std::min(1.f, f.alpha + DT * 4); moveFoe(f, -std::sin(a) * 70 * DT, std::cos(a) * 70 * DT, true); if (f.t <= 0) next(1, .3f); }
            else if (f.st == 1) { f.alpha = std::max(0.f, f.t / .3f); if (f.t <= 0) { float b = frand(0, 6.28f); blink(x + std::cos(b) * 300, y + std::sin(b) * 220); f.alpha = 1; f.n = ((f.n & 255) + 1) % 5; f.vx = 0; next(2 + f.n, .45f); } }
            else if (f.st == 2) { if (f.t <= 0) { ringOf(f.x, f.y - 40, 3 + ph, 185, SH_ORB, f.vx * .27f); if ((int)f.vx % 3 == 0) sfx(SX_SHOOT, .7f); f.t = .13f; if (++f.vx > 16 + ph * 6) next(0, 1.5f * fast); } }
            else if (f.st == 3) { if (f.t <= 0) { rings.push_back({f.x, f.y, 30, 290, 720, 1, false}); sfx(SX_BELL, .5f); shake = std::max(shake, 6.f); f.t = .75f; if (++f.vx > 1.5f + ph) next(0, 1.6f * fast); } }
            else if (f.st == 4) { if (f.t <= 0) { for (int i = -1; i <= 1; i++) shoot(f.x, f.y - 40, a + i * .3f, 230, SH_ORB, 1, 13, 4, .9f); sfx(SX_SHOOT, .5f); f.t = .4f; if (++f.vx > 2.5f + ph) next(0, 1.5f * fast); } }
            else if (f.st == 5) { if (f.t <= 0) { for (int i = 0; i < 3 + ph; i++) warn(f.x + (x - f.x) * (i + 1) / 2.5f, f.y + (y - f.y) * (i + 1) / 2.5f, 78, .55f + i * .13f, 1, 2); sfx(SX_WARN, .6f); f.t = .8f; if (++f.vx > 2.5f) next(0, 1.4f * fast); } }
            else { if (f.t <= 0) { if ((int)f.vx % 2 == 0) { f.a = std::atan2(y - f.y, x - f.x); sfx(SX_WARN, 1.5f); f.t = .35f; } else { float X = x + (x - f.x) * .5f, Y = y + (y - f.y) * .5f; for (int i = 0; i < 6; i++) { float k = i / 5.f; warn(f.x + (X - f.x) * k, f.y + (Y - f.y) * k, 52, .28f, 1, 2); } blink(X, Y); f.t = .5f; } if (++f.vx > 5.5f) next(0, 1.6f * fast); } }
            break; }
        }
        if (f.k == 'P' || f.k == 'C') moveFoe(f, 0, 0, true);
        // Only a boss in motion hurts. A resting one just takes up room, so standing close and swinging is fair.
        touch = (f.k == 'C' && f.st == 2) || (f.k == 'O' && f.st == 3) || (dashT > 0 && f.alpha > .5f);
        if (!touch && f.z < 50 && f.alpha > .5f && f.k != 'H' && d < f.r() * .8f && d > 1) { float k = (f.r() * .8f - d) * .3f; movePlayer((x - f.x) / d * k, (y - f.y) / d * k); }
        if (touch && f.z < 50 && f.alpha > .5f && d < f.r() * .8f + 6) {
            if (dashT > 0 && chimes >= 3) { if (!(f.n & 512)) { f.n |= 512; hurtFoe(f, 3 + atk, x, y); } }
            else if (dashT <= 0) { hurtBy = std::string("touch ") + f.k; hurt(1, f.x, f.y); }
        } else if (dashT <= 0) f.n &= ~512;
    }

    // --------------------------------------------------------------- player
    void hurt(int d, float fx, float fy) {
        if (inv > 0 || dashT > 0 || state != ST_PLAY || irisDir || !talk.empty()) return;
        hp -= d; inv = 1.1f; hits[hurtBy]++; shake = 9; stop = .07f; flash = std::max(flash, .25f); charge = 0;
        float l = std::max(1.f, dist(x, y, fx, fy));
        vx = (x - fx) / l * 420; vy = (y - fy) / l * 420;
        sfx(SX_HURT); chain = 0; kick(x - fx, y - fy, 14); effect(FX_STAR, x, y - 34, .22f, 46, 0xff8a8a, frand(0, 3)); burst(x, y - 40, 10, 0xe5574a, 300, 1, 6);
        if (wears(CH_THORN)) for (auto& f : foes) if (!f.boss && dist(f.x, f.y, x, y) < 80) hurtFoe(f, 3 + (float)atk, x, y, 420);
        if (hp <= 0 && wears(CH_NINE) && !nineUsed) { nineUsed = true; hp = 2; inv = 2; pop(x, y - 110, "Ninth Life!", 0xffd766); sfx(SX_HEART); effect(FX_RING, x, y - 30, .6f, 240, 0xffd766); }
        if (hp <= 0) { hp = 0; naps++; if (bossArea()) bossTries++; state = ST_DEAD; finaleT = 0; sfx(SX_FALL); if (visual) audio.play(-1); }
    }
    bool facing(float X, float Y, float reach, float wide) const {
        float d = dist(x, y - 10, X, Y);
        if (d > reach) return false;
        if (d < 42) return true;
        float a = std::atan2(Y - y + 10, X - x) - face;
        while (a > PI) a -= 2 * PI;
        while (a < -PI) a += 2 * PI;
        return std::fabs(a) < wide;
    }
    void hitTile(int i, int j, int power) {  // 0 swing 1 bubble 2 bomb 3 star dash
        char c = at(i, j);
        V m = mid(i, j);
        if (c == 'u' && power != 3) {
            g[j][i] = '.'; sfx(SX_POP, .6f); burst(m.x, m.y - 14, 14, 0x8fb4e3, 230, 1, 7); puff(m.x, m.y - 6, 3); tally["pots"]++;
            if (frand(0, 1) < .22f) drop(m.x, m.y, 1); else for (int k = (int)frand(1, 3.9f); k > 0; k--) drop(m.x, m.y, 0);
        } else if (c == 'S' && !rung.count(j * gw + i)) { rung.insert(j * gw + i); sfx(SX_BELL); burst(m.x, m.y - 20, 20, 0xfff0a0, 220, 2, 8); }
        else if (c == 'M') strike(index[j * gw + i] % 4 + (index[j * gw + i] / 4) * 4, m);
        else if (c == 'R' && power == 2) { flags.insert(key('R', i, j)); g[j][i] = '.'; burst(m.x, m.y - 20, 26, 0xb8a4c0, 280, 1, 9); sfx(SX_OPEN); }
        else if (c == 'I' && power == 3) { flags.insert(key('I', i, j)); g[j][i] = '.'; burst(m.x, m.y - 30, 26, 0xdff6ff, 300, 2, 10); sfx(SX_ICE); shake = std::max(shake, 5.f); }
    }
    void strike(int n, V m) {
        if (noteFlash[n % 4] > .25f || hintT >= 0) return;
        noteFlash[n % 4] = .5f; sfx(SX_NOTE0 + n % 4); burst(m.x, m.y - 24, 12, 0xffffff, 180, 2, 8);
        std::string song = room->melody;
        if (solved || melodyAt >= (int)song.size()) return;
        if (song[melodyAt] - '0' == n) { if (++melodyAt == (int)song.size()) { sfx(SX_WIN); pop(x, y - 110, "Nya-ice!", 0xfff0a0); } else pop(m.x, m.y - 60, std::to_string(melodyAt) + "/" + std::to_string(song.size()), 0xffffff); }
        else { melodyAt = song[0] - '0' == n ? 1 : 0; sfx(SX_NO); pop(m.x, m.y - 60, "Oops!", 0xffa0b0); }
    }
    void openLock(int i, int j) {
        char c = at(i, j);
        keys--; flags.insert(roomId + ":" + c); sfx(SX_OPEN); shake = 5;
        for (auto& r : g) for (char& q : r) if (q == c) q = ',';
        V m = mid(i, j); burst(m.x, m.y - 20, 30, 0xffd98a, 260, 2, 9);
        save();
    }
    void openChest(int i, int j) {
        flags.insert(key('C', i, j));
        V m = mid(i, j);
        std::string what = room->chests.size() > (size_t)index[j * gw + i] ? room->chests[index[j * gw + i]] : "coins:20";
        sfx(SX_OPEN); happyT = 1; burst(m.x, m.y - 30, 26, 0xfff0a0, 240, 2, 10);
        if (what == "key") { keys++; pop(m.x, m.y - 80, "A golden key!", 0xffe07a); sfx(SX_KEY); }
        else if (what == "heart") { hpMax += 2; hp = hpMax; pop(m.x, m.y - 80, "A new heart!", 0xff9db4); sfx(SX_HEART); }
        else { int n = std::atoi(what.c_str() + 6); coins += n; pop(m.x, m.y - 80, "+" + std::to_string(n) + " fish coins", 0xffe07a); sfx(SX_COIN); }
        save();
    }
    // The thing E would act on, or -1.
    int target() const {
        int best = -1;
        float bd = 92;
        int ci = (int)(x / T), cj = (int)(y / T);
        for (int j = cj - 2; j <= cj + 2; j++) for (int i = ci - 2; i <= ci + 2; i++) {
            char c = at(i, j);
            if (!std::strchr("NCZHLQ", c) || c == 0 || (c == 'C' && has(key('C', i, j)))) continue;
            V m = mid(i, j);
            float d = dist(x, y - 6, m.x, m.y);
            if (d < bd) { bd = d; best = j * gw + i; }
        }
        if (best < 0 && foes.empty() && !bossArea()) {  // the water in front of Mochi
            int i = (int)std::floor((x + std::cos(face) * 44) / T), j = (int)std::floor((y + std::sin(face) * 44) / T);
            if (at(i, j) == '~') best = j * gw + i;
        }
        return best;
    }
    std::string npcOf(int tile) const { auto it = index.find(tile); int n = it == index.end() ? 0 : it->second; return n < (int)room->npcs.size() ? room->npcs[n] : ""; }
    static int whoIs(const std::string& s) { for (int i = 0; i < CAST_N; i++) { std::string n = NAMES[i]; n[0] = (char)(n[0] + 32); if (n == s) return i; } return -1; }
    void use(int tile) {
        int i = tile % gw, j = tile / gw;
        char c = at(i, j);
        V m = mid(i, j);
        face = std::atan2(m.y - y, m.x - x); setDir();
        if (c == '~') { fish = {}; fish.st = 1; banner = 0; fish.x = m.x + std::cos(face) * 40; fish.y = m.y + std::sin(face) * 34; vx = vy = 0; walk = 0; sfx(SX_SWING, .7f); return; }
        if (c == 'C') openChest(i, j);
        else if (c == 'H') { hp = hpMax; mp = (float)mpMax; sfx(SX_BELL); sfx(SX_HEART); burst(m.x, m.y - 40, 24, 0xfff0a0, 200, 2, 9); pop(m.x, m.y - 90, "Rested and saved", 0xffffff); save(); }
        else if (c == 'Z') { hintT = 0; lastNote = -1; melodyAt = 0; }
        else if (c == 'L' || c == 'Q') { if (keys > 0) openLock(i, j); else { sfx(SX_NO); pop(m.x, m.y - 80, "Needs a golden key", 0xffd98a); } }
        else if (c == 'N') {
            std::string n = npcOf(tile);
            flags.insert("met:" + n.substr(0, 12) + std::to_string(chimes));
            int w = whoIs(n);
            if (w < 0) { if (flags.insert(key('N', i, j)).second) tally["signs"]++; sfx(SX_OK); read(n); } else { did(T_TALK); talkTo(n); }
        }
    }
    void talkTo(const std::string& n) {
        sfx(SX_MEOW, n == "kuro" ? .7f : n == "peach" ? 1.3f : 1);
        int c = std::min(chimes, 5), who = whoIs(n);
        for (int i = 0; i < QUEST_N; i++) {
            const Quest& q = QUESTS[i];
            std::string id = "q" + std::to_string(i);
            if (q.who != who || has(id + "done")) continue;
            if (tally[q.count] < q.need) break;
            flags.insert(id + "done");
            talk = {{who, 1, q.thanks}}; talkAt = 0; talkT = 0; talkEnd = [this, i] { giveCharm(QUESTS[i].charm); };
            return;
        }
        chat(n, c);
        for (int i = 0; i < QUEST_N; i++) if (QUESTS[i].who == who && !has("q" + std::to_string(i) + "done")) {
            if (!talk.empty() && (chimes > 0 || who == PEACH || who == KURO) && flags.insert("q" + std::to_string(i)).second) { talk.push_back({who, 0, QUESTS[i].ask}); talk.push_back({-1, 0, std::string("New request: ") + QUESTS[i].name + ". See the journal in the pause menu."}); }
            break;
        }
    }
    void giveCharm(int c) {
        charms |= 1 << c; happyT = 1.6f; sfx(SX_WIN);
        if (worn[0] < 0) worn[0] = c; else if (worn[1] < 0) worn[1] = c;
        read(std::string("New charm: ") + CHARMS[c].name + ". " + CHARMS[c].text + (wears(c) ? " You put it on." : " Change charms in the pause menu."));
        save();
    }
    void chat(const std::string& n, int c) {
        if (n == "peach") say(("peach" + std::to_string(c)).c_str(), [this] { shop(); });
        else if (n == "hazel") {
            if (kitGift < 1 && kittens >= 3) { kitGift = 1; hpMax += 2; hp = hpMax; gift("Three kittens home! They made you this. It's a whole heart.", "Heart container!"); }
            else if (kitGift < 2 && kittens >= 6) { kitGift = 2; mpMax += 40; mp = (float)mpMax; gift("Six! They have formed a choir. It's awful. Here, some moon energy.", "More moon energy!"); }
            else if (kitGift < 3 && kittens >= 10) { kitGift = 3; atk += 2; hpMax += 2; hp = hpMax; gift("All ten! Mochi, you absolute star. Take their best treasure.", "Heart and strength up!"); }
            else if (!has("hazel")) { flags.insert("hazel"); say("hazel0"); }
            else say("hazelN", [this] { read("Kittens found: " + std::to_string(kittens) + " of 10."); });
        } else if (n == "yuki") {
            static const int need[] = {1, 2, 4};
            if (chimes == 0) say("yuki0");
            else if (trial >= 3) say("yukiN");
            else if (chimes < need[trial]) say("yukiW");
            else say("yuki1", [this] {
                menu = {}; menu.title = "Trial " + std::to_string(trial + 1) + " of 3";
                menu.items = {{"Begin the trial", 0, [this] { menu.items.clear(); go([this] { startTrial(); }); }, nullptr}, {"Not yet", 0, [this] { menu.items.clear(); }, nullptr}};
                menu.back = [this] { menu.items.clear(); };
            });
        } else if (n == "hush") say("hush5");
        else say((n + std::to_string(c)).c_str());
    }
    void gift(const char* line, const char* what) {
        talk = {{HAZEL, 1, line}}; talkAt = 0; talkT = 0;
        std::string w = what;
        talkEnd = [this, w] { pop(x, y - 110, w, 0xffe07a); sfx(SX_WIN); happyT = 1.5f; save(); };
    }
    void startTrial() {
        int hpKeep = hp;
        enter("dojo", "village");
        hp = hpKeep; dojo = true; hasGate = true; solved = false; waves.clear();
        for (auto w : TRIALS[std::min(trial, 2)]) waves.push_back(w);
        waveT = -1; music();
    }
    void shop() {
        menu = {}; menu.title = "Peach's Bakery";
        auto buy = [this](int slot, std::function<void()> fn) { return [this, slot, fn] {
            int p = price(slot);
            if (p < 0 || coins < p) { sfx(SX_NO); return; }
            coins -= p; bought[slot]++; fn(); sfx(SX_COIN); sfx(SX_HEART); shopPrices(); save();
        }; };
        menu.items = {{"Moon bun (heals you fully)", 0, buy(0, [this] { hp = hpMax; }), nullptr},
                      {"Heart cookie (one more heart)", 0, buy(1, [this] { hpMax += 2; hp = hpMax; }), nullptr},
                      {"Sour bell drops (stronger hits)", 0, buy(2, [this] { atk++; }), nullptr},
                      {"Star jam (more moon energy)", 0, buy(3, [this] { mpMax += 30; mp = (float)mpMax; }), nullptr},
                      {"Lucky Coin (a charm)", 0, [this] { if (charms >> CH_COIN & 1 || coins < 90) { sfx(SX_NO); return; } coins -= 90; menu.items.clear(); atkCd = .3f; giveCharm(CH_COIN); }, nullptr},
                      {"Thank you, bye!", 0, [this] { menu.items.clear(); atkCd = .3f; }, nullptr}};
        menu.back = [this] { menu.items.clear(); atkCd = .3f; };
        shopPrices();
    }
    int price(int s) const {
        static const int P[4][5] = {{8, 8, 8, 8, 8}, {60, 110, 170, -1, -1}, {50, 100, 160, 230, -1}, {40, 80, 130, -1, -1}};
        return s == 0 ? 8 : bought[s] < 5 ? P[s][bought[s]] : -1;
    }
    void shopPrices() { for (int i = 0; i < 4; i++) menu.items[i].price = price(i); menu.items[4].price = charms >> CH_COIN & 1 ? -1 : 90; }
    void setDir() { float c = std::cos(face), s = std::sin(face); dir = std::fabs(c) > std::fabs(s) * .9f ? (c > 0 ? 2 : 3) : s > 0 ? 0 : 1; }

    void movePlayer(float dx, float dy) {
        if (!boxHits(x + dx, y, 15, false)) x += dx;
        else if (std::fabs(dx) > .5f && std::fabs(dy) < .1f) for (float s : {-20.f, 20.f}) if (!boxHits(x + dx, y + s, 15, false) && !boxHits(x, y + (s > 0 ? 2 : -2), 15, false)) { y += s > 0 ? 2 : -2; break; }
        if (!boxHits(x, y + dy, 15, false)) y += dy;
        else if (std::fabs(dy) > .5f && std::fabs(dx) < .1f) for (float s : {-20.f, 20.f}) if (!boxHits(x + s, y + dy, 15, false) && !boxHits(x + (s > 0 ? 2 : -2), y, 15, false)) { x += s > 0 ? 2 : -2; break; }
    }
    void tickPlayer() {
        float mx = (float)in.down[K_RIGHT] - in.down[K_LEFT], my = (float)in.down[K_DOWN] - in.down[K_UP];
        if (mx && my) { mx *= .7071f; my *= .7071f; }
        inv = std::max(0.f, inv - DT); dashCd -= DT; atkCd -= DT; bubCd -= DT; happyT -= DT; combo = std::max(0.f, combo - DT);
        mp = std::min((float)mpMax, mp + (kitGift >= 3 ? 20 : 13) * DT);
        chainT -= DT; if (chainT <= 0) chain = 0;
        calm = foes.empty() ? calm + DT : 0;
        if (wears(CH_SCARF) && calm > 6 && hp < hpMax) { calm = 0; hp++; pop(x, y - 90, "+", 0xffaeb5); }
        if (fallT > 0) {
            fallT -= DT;
            if (fallT <= 0) { x = safeX; y = safeY; vx = vy = 0; int was = hp; inv = 0; hurtBy = "pit"; hurt(1, x, y + 1); vx = vy = 0; if (was > hp) falls++; inv = 1.4f; }
            return;
        }
        bool ice = under(x, y) == 'i';
        if ((mx || my) && atkT <= 0 && spinT <= 0 && dashT <= 0) { face = std::atan2(my, mx); setDir(); }
        // dash
        if (dashT <= 0 && dashCd <= 0 && in.hit[K_DASH]) {
            float a = mx || my ? std::atan2(my, mx) : face;
            dashX = std::cos(a); dashY = std::sin(a); dashT = .25f; dashCd = .5f; atkT = 0; face = a; setDir(); sfx(SX_DASH); did(T_DASH); if (chimes >= 3) did(T_STAR);
            puff(x - dashX * 14, y, 5); spray(x, y - 24, 5, 0xffffff, 300, a + PI, .5f);
        }
        if (dashT > 0) {
            dashT -= DT;
            if (visual) { ghosts.push_back({{x, y}, .28f}); if (chimes >= 3) burst(x, y - 30, 2, 0xfff0a0, 120, 2, 8); }
            if (chimes >= 3) for (int k = 0; k < 3; k++) { int i = (int)((x + dashX * 24 * k) / T), j = (int)((y - 4 + dashY * 24 * k) / T); if (at(i, j) == 'I') hitTile(i, j, 3); }
            for (int k = 0; k < 2; k++) movePlayer(dashX * 760 * DT / 2, dashY * 760 * DT / 2);
            vx = dashX * 200; vy = dashY * 200;
        } else {
            float sp = atkT > 0 ? 70.f : charge > .5f ? 130.f : wears(CH_SOCKS) ? 272.f : 235.f, grip = ice ? 2.2f : 14.f;
            vx += (mx * sp - vx) * std::min(1.f, grip * DT); vy += (my * sp - vy) * std::min(1.f, grip * DT);
            float ox = x, oy = y;
            movePlayer(vx * DT, vy * DT);
            if (mx || my) { walk += dist(x, y, ox, oy) * .052f + .02f; stepAt += dist(x, y, ox, oy); if (stepAt > 62) { stepAt = 0; footstep(); } } else { walk = 0; stepAt = 40; }
            push(mx, my);
        }
        // footing
        char c = under(x, y);
        if (c == 'o' && dashT <= 0) { pitT += DT; if (pitT > .07f) { fallT = .55f; pitT = 0; sfx(SX_FALL); charge = 0; return; } }
        else { pitT = 0; if (dashT <= 0 && c != 'o' && !solidChar(c) && under(x - 20, y) != 'o' && under(x + 20, y) != 'o' && under(x, y - 20) != 'o' && under(x, y + 20) != 'o' && !(c >= '1' && c <= '6')) { safeX = x; safeY = y; } }
        // talk and use
        int tg = target();
        bool usedAtk = false;
        if (tg >= 0 && (in.hit[K_USE] || (in.hit[K_ATK] && foes.empty() && !std::strchr("HZ~", at(tg % gw, tg / gw))))) { use(tg); usedAtk = true; if (!talk.empty() || menu.open() || fish.st) return; }
        else if (tg < 0 && in.hit[K_USE]) for (auto& p : pets) if (p.love <= 0 && dist(p.x, p.y, x, y) < 60) { p.love = 1.6f; p.tx = p.x; p.ty = p.y; sfx(SX_MEOW, 1.7f); happyT = .8f; tally["pets"]++; burst(p.x, p.y - 34, 5, 0xef7a92, 90, 6, 8); break; }
        // swing
        if (!usedAtk && in.hit[K_ATK] && atkCd <= 0 && dashT <= 0 && spinT <= 0) startSwing();
        if (atkT > 0) { atkT -= DT; if (atkT < .17f) resolveSwing(); }
        if (chimes >= 4 && in.down[K_ATK] && atkT <= 0 && spinT <= 0) {
            float was = charge; charge += DT;
            if (was < .15f && charge >= .15f) sfx(SX_CHARGE);
            if (was < .7f && charge >= .7f) { sfx(SX_BELL); burst(x, y - 40, 14, 0xfff0a0, 180, 2, 9); }
        } else if (charge > 0 && !in.down[K_ATK]) { if (charge >= .7f) { spinT = .45f; did(T_SPIN); effect(FX_RING, x, y - 10, .4f, 150, 0xffd766); swingHit.clear(); sfx(SX_SWING, .6f); sfx(SX_BELL, 1.2f); shake = std::max(shake, 4.f); } charge = 0; }
        if (spinT > 0) {
            spinT -= DT; inv = std::max(inv, .1f); mow(135, PI);
            for (size_t k = 0; k < foes.size(); k++) if (!swingHit.count(foes[k].id) && dist(x, y, foes[k].x, foes[k].y) < 135 + foes[k].r()) { swingHit.insert(foes[k].id); hurtFoe(foes[k], (3 + atk) * 2.2f, x, y, 480); }
            for (auto& s : shots) if (!s.mine && dist(x, y - 20, s.x, s.y) < 140) s.life = 0;
            tilesAround(130, PI);
        }
        // bubble and bomb
        if (chimes >= 1 && in.hit[K_BUB] && bubCd <= 0) {
            int cost = wears(CH_BERRY) ? 6 : 12;
            if (mp >= cost) { mp -= cost; did(T_BUB); bubCd = .28f; shots.push_back({x + std::cos(face) * 26, y - 22 + std::sin(face) * 20, std::cos(face) * 520, std::sin(face) * 520, 15, .95f, 2, SH_BUBBLE, true, 0}); sfx(SX_BUBBLE, frand(.9f, 1.2f)); }
            else sfx(SX_NO);
        }
        if (chimes >= 2 && in.hit[K_BOMB]) {
            if (mp >= 25 && std::count_if(zones.begin(), zones.end(), [](Zone& q) { return q.mine; }) < 2) { mp -= 25; zones.push_back({x + std::cos(face) * 30, y + std::sin(face) * 24, 125, 0, 1.1f, 8 + atk * 2, 3, true}); sfx(SX_BOMB); did(T_BOMB); }
            else sfx(SX_NO);
        }
        // kittens and exits
        int ti = (int)(x / T), tj = (int)(y / T);
        for (int j = tj - 1; j <= tj + 1; j++) for (int i = ti - 1; i <= ti + 1; i++) if (at(i, j) == 'K' && dist(x, y, mid(i, j).x, mid(i, j).y) < 62) {
            V m = mid(i, j);
            flags.insert(key('K', i, j)); g[j][i] = '.'; kittens++; happyT = 1.4f; sfx(SX_MEOW, 1.8f); sfx(SX_HEART);
            burst(m.x, m.y - 20, 26, 0xffc0d8, 220, 2, 9); pop(m.x, m.y - 70, "Kitten found! " + std::to_string(kittens) + "/10", 0xffe0ec); save();
        }
        c = under(x, y);
        if (c >= '1' && c <= '6' && !irisDir) for (auto& e : room->exits) if (e.id == c) travel(e.to);
    }
    void footstep() {
        did(T_MOVE);
        if (!visual) return;
        char c = under(x, y);
        int a = room->area;
        int k = c == '=' ? 3 : c == 'i' || a == 3 || a == 5 ? 2 : c == ',' ? (a < 2 ? 2 : 1) : a == 2 || a == 4 ? 1 : 0;  // grass, sand or snow, stone, wood
        audio.foot(k, frand(.88f, 1.14f));
        if ((a == 2 || a == 4) && c == '.') { prints.push_back({x + (prints.size() & 1 ? 5.f : -5.f), y, 6}); if (prints.size() > 60) prints.erase(prints.begin()); }
        if (c != 'i' && c != '=') puff(x, y, 1, a == 4 ? 0xf2f8ff : a == 3 || a == 5 ? 0x8f90a3 : c == ',' || a == 2 ? 0xf4d9b0 : 0xb9d567, 5);
    }
    void mow(float reach, float wide) {
        for (auto& t : tufts) if (!t.cut && facing(t.x, t.y - 10, reach, wide)) {
            t.cut = true; tally["grass"]++;
            static const uint32_t C[] = {0x7fb552, 0x7fb552, 0xb9d567, 0x86dcc0, 0xc3dcf5, 0xb994ec};
            burst(t.x, t.y - 12, 4, C[room->area], 210, 4, 6); sfx(SX_RUSTLE, frand(.85f, 1.2f), panOf(t.x));
            if (frand(0, 1) < .05f) drop(t.x, t.y, 0);
        }
    }
    // ---- fishing: cast, wait for the bite, then keep the fish inside the net zone
    void tickFish() {
        auto& f = fish;
        f.t += DT; vx = vy = 0; walk = 0;
        bool press = in.hit[K_USE] || in.hit[K_ATK];
        if (in.hit[K_ESC] || in.hit[K_DASH]) { f.st = 0; atkCd = .25f; return; }
        auto next = [&](int s) { f.st = s; f.t = 0; };
        if (f.st == 1) { if (f.t > .45f) { next(2); f.goal = frand(1.f, 3.2f); sfx(SX_SPLASH, 1.2f); effect(FX_SPLASH, f.x, f.y, .5f, 26, 0xc3dcf5); } }
        else if (f.st == 2) {
            if (press) { f.st = 0; atkCd = .25f; return; }
            if (f.t > f.goal) { next(3); sfx(SX_SPLASH); sfx(SX_WARN, 1.3f); effect(FX_SPLASH, f.x, f.y, .5f, 40, 0xc3dcf5); }
        } else if (f.st == 3) {
            if (press) {
                std::vector<int> can;
                for (int i = 0; i < FISH_N; i++) if (FISH[i].area == room->area) for (int k = 0; k < FISH[i].common; k++) can.push_back(i);
                f.kind = can.empty() ? 0 : can[(size_t)frand(0, can.size() - .01f)];
                next(4); f.pos = f.goal = .4f; f.zone = .3f; f.zv = 0; f.got = .35f; sfx(SX_OK);
            } else if (f.t > .9f) { next(2); f.goal = frand(1.f, 3.f); }
        } else if (f.st == 4) {
            const FishKind& k = FISH[f.kind];
            if (std::fabs(f.goal - f.pos) < .03f || frand(0, 1) < .012f * k.speed) f.goal = frand(0, 1);
            f.vel += ((f.goal - f.pos) * 3.f * k.speed - f.vel) * .06f; f.pos = std::clamp(f.pos + f.vel * DT, 0.f, 1.f);
            f.zv += ((in.down[K_ATK] || in.down[K_USE]) ? 2.6f : -2.3f) * DT; f.zone += f.zv * DT;
            if (f.zone < 0) { f.zone = 0; f.zv = std::fabs(f.zv) * .3f; }
            if (f.zone > .7f) { f.zone = .7f; f.zv = 0; }
            bool in_ = f.pos > f.zone - .02f && f.pos < f.zone + .32f;
            f.got = std::clamp(f.got + (in_ ? .34f : -.2f) * DT, 0.f, 1.f);
            if (std::fmod(f.t, .16f) < DT && in_) sfx(SX_BLIP, .8f + f.got);
            if (f.got <= 0) { next(0); f.st = 0; pop(x, y - 100, "It got away!", 0xffaeb5); sfx(SX_NO); atkCd = .3f; }
            if (f.got >= 1) {
                next(5); happyT = 1.6f; sfx(SX_WIN); sfx(SX_SPLASH); effect(FX_SPLASH, f.x, f.y, .5f, 50, 0xc3dcf5);
                tally["caught"]++; if (!tally["fish" + std::to_string(f.kind)]++) tally["kinds"]++;
                coins += k.worth;
            }
        } else if (f.st == 5 && f.t > .5f && press) {
            f.st = 0; atkCd = .3f;
            if (tally["caught"] >= 6 && !(charms >> CH_THORN & 1)) giveCharm(CH_THORN); else save();
        }
    }
    // ---- lessons: one card at a time, ticked off by doing the thing
    enum { T_MOVE, T_SWING, T_DASH, T_TALK, T_COMBO, T_BUB, T_BOMB, T_STAR, T_SPIN, T_N };
    struct Tip { const char* keys; const char* text; int times, need; };
    static const Tip& tip(int i) {
        static const Tip t[T_N] = {{"WASD", "Walk around", 8, 0}, {"J", "Swing your bell. Try it on the grass!", 3, 0}, {"K", "Dash. Nothing can hurt you while you dash", 2, 0}, {"E", "Talk to people and read signs", 1, 0},
                                   {"JJJ", "Three quick swings. The third hits hardest", 1, 0}, {"L", "Blow a bubble. It crosses water", 2, 1}, {"I", "Set a bell bomb, then step back", 1, 2}, {"K", "Star Dash into ice or monsters", 2, 3}, {"J", "Hold J until you glow, then let go", 1, 4}};
        return t[i];
    }
    void did(int i) {
        if (tipAt != i || tipOk > 0 || ++tipN < tip(i).times) return;
        flags.insert("tip" + std::to_string(i)); tipOk = 1.1f; sfx(SX_KEY, 1.2f);
    }
    void tickTip() {
        if (tipOk > 0) { tipOk -= DT; if (tipOk > 0) return; tipAt = -1; }
        if (tipAt >= 0) return;
        for (int i = 0; i < T_N; i++) if (chimes >= tip(i).need && !has("tip" + std::to_string(i))) { tipAt = i; tipN = 0; return; }
    }
    void startSwing() {
        swing = combo > 0 ? (swing + 1) % 3 : 0;
        atkT = .24f; atkCd = swing == 2 ? .38f : .26f; combo = .55f; swingHit.clear();
        vx += std::cos(face) * 170; vy += std::sin(face) * 170;
        sfx(SX_SWING, (swing == 2 ? .75f : 1 + swing * .15f) * frand(.95f, 1.06f)); did(T_SWING); if (swing == 2) did(T_COMBO);
        puff(x - std::cos(face) * 10, y, 1);
    }
    void resolveSwing() {
        float reach = (swing == 2 ? 112.f : 96.f) * (wears(CH_BELL) ? 1.25f : 1);
        mow(reach, 1.3f);
        for (size_t k = 0; k < foes.size(); k++) {
            Foe& f = foes[k];
            if (f.dead || swingHit.count(foes[k].id)) continue;
            if (facing(f.x, f.y - 14, reach + f.r() * .8f, 1.35f)) { swingHit.insert(foes[k].id); hurtFoe(f, (swing == 2 ? 3 : 2) + (float)atk, x, y, swing == 2 ? 420.f : 260.f); }
        }
        for (auto& s : shots) if (!s.mine && s.kind != SH_FEATHER && facing(s.x, s.y + 20, reach, 1.2f)) { s.life = 0; burst(s.x, s.y, 5, 0xffffff, 120); }
        tilesAround(reach, 1.3f);
    }
    void tilesAround(float reach, float wide) {
        int ti = (int)(x / T), tj = (int)(y / T);
        for (int j = tj - 2; j <= tj + 2; j++) for (int i = ti - 2; i <= ti + 2; i++) {
            char c = at(i, j);
            if ((c == 'u' || c == 'S' || c == 'M') && !swingHit.count(-1000 - j * gw - i) && facing(mid(i, j).x, mid(i, j).y, reach, wide)) { swingHit.insert(-1000 - j * gw - i); hitTile(i, j, 0); }
        }
    }
    void push(float mx, float my) {
        for (auto& b : blocks) if (b.moving) return;
        int dx = mx > .9f ? 1 : mx < -.9f ? -1 : 0, dy = dx ? 0 : my > .9f ? 1 : my < -.9f ? -1 : 0;
        int bi = dx || dy ? blockAt((int)std::floor((x + dx * 24) / T), (int)std::floor((y - 3 + dy * 20) / T)) : -1;
        if (bi < 0) { pushT = 0; return; }
        pushT += DT;
        if (pushT < .22f) return;
        pushT = 0;
        Block& b = blocks[bi];
        if (!canSlide(b.x + dx, b.y + dy)) return;
        b.dx = dx; b.dy = dy; b.x += dx; b.y += dy; b.moving = true; sfx(SX_PUSH);
    }
    bool canSlide(int i, int j) const { char c = at(i, j); return !solid(i, j) && c != 'o' && !(c >= '1' && c <= '6') && c != 'K'; }
    void tickBlocks() {
        for (auto& b : blocks) if (b.moving) {
            V m = mid(b.x, b.y);
            float sp = at(b.x, b.y) == 'i' ? 7 : 4;
            b.fx += b.dx * sp; b.fy += b.dy * sp;
            if ((m.x - b.fx) * b.dx + (m.y - b.fy) * b.dy <= 0) {
                b.fx = m.x; b.fy = m.y;
                if (at(b.x, b.y) == 'i' && canSlide(b.x + b.dx, b.y + b.dy)) { b.x += b.dx; b.y += b.dy; }
                else { b.moving = false; if (at(b.x, b.y) == 'P') { sfx(SX_PLATE); burst(m.x, m.y, 16, 0xfff0a0, 180, 2, 7); } }
            }
        }
    }
    bool plateOn(int i, int j) const { int b = blockAt(i, j); return solved || (b >= 0 && !blocks[b].moving); }

    // ---------------------------------------------------------------- world
    void tickWorld() {
        roomT += DT;
        if (wipe) { wipe = false; shots.clear(); zones.clear(); rings.clear(); }
        hatch();
        for (auto& f : foes) tickFoe(f);
        hatch();
        if (!foes.empty()) fightTime += DT;
        size_t before = foes.size();
        foes.erase(std::remove_if(foes.begin(), foes.end(), [](Foe& f) { return f.dead; }), foes.end());
        if (before && foes.empty() && !hasGate && !bossArea()) flags.insert(roomId + ":clear");
        for (auto& s : shots) {
            if (s.home > 0) { float a = std::atan2(y - 22 - s.y, x - s.x), v = std::hypot(s.vx, s.vy); s.vx += std::cos(a) * v * s.home * DT; s.vy += std::sin(a) * v * s.home * DT; float n = std::hypot(s.vx, s.vy); s.vx *= v / n; s.vy *= v / n; }
            s.x += s.vx * DT; s.y += s.vy * DT; s.life -= DT;
            int i = (int)std::floor(s.x / T), j = (int)std::floor((s.y + 20) / T);
            char c = at(i, j);
            if (s.mine) {
                for (auto& f : foes) if (s.life > 0 && !f.dead && f.alpha > .5f && dist(s.x, s.y, f.x, f.y - 26 - f.z) < s.r + f.r() + 6) { hurtFoe(f, s.dmg + atk * .6f, s.x - s.vx, s.y - s.vy, 160); s.life = 0; }
                if (s.life > 0 && (c == 'S' || c == 'M' || c == 'u')) { hitTile(i, j, 1); s.life = 0; }
                if (s.life > 0 && solid(i, j) && c != '~' && c != 'H') s.life = 0;
                if (s.life <= 0) { burst(s.x, s.y, 9, 0xc8f0ff, 150); sfx(SX_POP); }
            } else {
                if (dist(s.x, s.y, x, y - 22) < s.r + 15 && dashT <= 0) { hurtBy = "shot " + std::to_string(s.kind); hurt(s.dmg, s.x, s.y); s.life = 0; }
                if (!bossArea() && solid(i, j) && c != '~') s.life = 0;
                if (s.x < 0 || s.y < 0 || s.x > gw * T || s.y > gh * T) s.life = 0;
            }
        }
        shots.erase(std::remove_if(shots.begin(), shots.end(), [](Shot& s) { return s.life <= 0; }), shots.end());
        for (size_t q = 0; q < zones.size(); q++) {
            Zone& e = zones[q];
            e.t += DT;
            if (e.t < e.dur) continue;
            Zone k = e;
            if (k.mine) {
                sfx(SX_BOOM); shake = std::max(shake, 9.f); burst(k.x, k.y - 10, 34, 0xfff0a0, 380, 0, 9); burst(k.x, k.y - 10, 16, 0xffffff, 300, 2, 12);
                for (auto& f : foes) if (dist(k.x, k.y, f.x, f.y) < k.r + f.r()) hurtFoe(f, (float)k.dmg, k.x, k.y, 460);
                for (int j = 0; j < gh; j++) for (int i = 0; i < gw; i++) if (std::strchr("RSu", at(i, j)) && dist(mid(i, j).x, mid(i, j).y, k.x, k.y) < k.r) hitTile(i, j, 2);
            } else {
                burst(k.x, k.y - 8, 14, k.kind == 1 ? 0x9fe8ff : k.kind == 2 ? 0xb79bff : 0xffd0a0, 260);
                if (k.kind) sfx(SX_ICE, .6f);
                if (dist(x, y, k.x, k.y) < k.r) hurtBy = "zone", hurt(k.dmg, k.x, k.y);
            }
        }
        zones.erase(std::remove_if(zones.begin(), zones.end(), [](Zone& e) { return e.t >= e.dur; }), zones.end());
        for (auto& r : rings) {
            r.r += r.speed * DT;
            if (!r.hit && std::fabs(dist(x, y, r.x, r.y) - r.r) < 15) { if (dashT > 0 || spinT > 0) r.hit = true; else { r.hit = true; hurtBy = "ring"; hurt(r.dmg, r.x, r.y); } }
        }
        rings.erase(std::remove_if(rings.begin(), rings.end(), [](Wave& r) { return r.r >= r.max; }), rings.end());
        for (auto& l : loot) {
            l.t += DT; l.vz -= 700 * DT; l.z += l.vz * DT;
            if (l.z < 0) { l.z = 0; l.vz = std::fabs(l.vz) > 60 ? -l.vz * .5f : 0; l.vx *= .5f; l.vy *= .5f; }
            float d = dist(l.x, l.y, x, y);
            if (l.t > .45f && d < 170) { l.x += (x - l.x) / d * 420 * DT; l.y += (y - l.y) / d * 420 * DT; }
            else if (!boxHits(l.x + l.vx * DT, l.y + l.vy * DT, 8, false)) { l.x += l.vx * DT; l.y += l.vy * DT; }
            if (l.t > .45f && d < 34) { if (l.kind) { hp = std::min(hpMax, hp + 2); sfx(SX_HEART); } else { coins++; sfx(SX_COIN, frand(.95f, 1.1f)); } l.t = -1; }
        }
        loot.erase(std::remove_if(loot.begin(), loot.end(), [](Loot& l) { return l.t < 0 || l.t > 30; }), loot.end());
        tickBlocks();
        if (visual) for (auto& t : tufts) {
            float d = dist(t.x, t.y, x, y), want = d < 34 && (std::fabs(vx) + std::fabs(vy) > 30) ? (t.x > x ? 1.f : -1.f) * (1 - d / 34) * 5 : 0;
            t.v += ((want - t.bend) * 190 - t.v * 9) * DT; t.bend += t.v * DT;
        }
        for (auto& p : pets) {
            p.t -= DT; p.love = std::max(0.f, p.love - DT);
            float d = dist(p.x, p.y, p.tx, p.ty);
            if (p.love <= 0 && d > 4) { float nx = p.x + (p.tx - p.x) / d * 62 * DT, ny = p.y + (p.ty - p.y) / d * 62 * DT; if (boxHits(nx, ny, 10, true)) { p.tx = p.x; p.ty = p.y; } else { p.x = nx; p.y = ny; } }
            else if (p.t <= 0) { p.t = frand(1, 4); bool close = dist(p.x, p.y, x, y) < 260; p.tx = close ? x + frand(-90, 90) : p.x + frand(-130, 130); p.ty = close ? y + frand(-70, 70) : p.y + frand(-90, 90); }
        }
        for (float& f : noteFlash) f = std::max(0.f, f - DT);
        if (hintT >= 0) {
            std::string s = room->melody;
            int n = (int)(hintT / .62f);
            if (n >= (int)s.size()) hintT = -1;
            else { if (n != lastNote) { lastNote = n; noteFlash[s[n] - '0'] = .5f; sfx(SX_NOTE0 + s[n] - '0'); } hintT += DT; }
        }
        if (hasGate && !solved) {
            if (foes.empty() && wave < waves.size()) {
                waveT += DT;
                if (waveT > .7f) { waveT = 0; spawnWave(waves[wave++]); }
            } else if (foes.empty()) {
                bool ok = melodyAt >= (int)std::strlen(room->melody);
                for (auto& p : plates) ok &= plateOn(p.first, p.second);
                for (int j = 0; j < gh && ok; j++) for (int i = 0; i < gw; i++) if (at(i, j) == 'S' && !rung.count(j * gw + i)) ok = false;
                if (ok) solve();
            }
        }
    }
    void solve() {
        solved = true;
        if (dojo) { trial++; dojo = false; hpMax += 2; atk++; hp = hpMax; happyT = 2; sfx(SX_WIN); say("trialwin", [this] { travel("village"); }); return; }
        flags.insert(roomId + ":solved");
        sfx(SX_WIN); shake = 4;
        for (int j = 0; j < gh; j++) for (int i = 0; i < gw; i++) if (at(i, j) == 'G') { g[j][i] = ','; V m = mid(i, j); burst(m.x, m.y - 20, 26, 0xd8c8ff, 240, 2, 10); }
        save();
    }
    void spawnWave(const std::string& w) {
        auto r = flood((int)(x / T), (int)(y / T), false);
        std::vector<int> spots;
        for (int lim = 3; lim >= 1 && spots.empty(); lim--) for (size_t k = 0; k < r.size(); k++) {
            int i = (int)k % gw, j = (int)k / gw;
            float d = dist(mid(i, j).x, mid(i, j).y, x, y) / T;
            if (r[k] >= 0 && d > lim && d < 8 && !std::strchr("P,o", at(i, j)) && !(at(i, j) >= '1' && at(i, j) <= '6')) spots.push_back((int)k);
        }
        if (spots.empty()) spots.push_back((int)(y / T) * gw + (int)(x / T));
        sfx(SX_WARN, .8f);
        for (char c : w) { int k = spots[(size_t)frand(0, spots.size() - .01f)]; V m = mid(k % gw, k / gw); spawn(c, m.x, m.y, .8f); burst(m.x, m.y - 20, 16, 0xb79bff, 160); }
    }

    // ----------------------------------------------------------- whole frame
    void startFinale() {
        go([this] {
            state = ST_FINALE; enter("village", ""); state = ST_FINALE; finaleT = 0; x = 17.2f * T; y = 8.6f * T; dir = 1; banner = 0; music();
            say("finale", [this] { finaleT = .01f; });
        });
    }
    void introDone() { go([this] { newGame(); }); }
    void newGame() {
        chimes = 0; hpMax = hp = 8; mpMax = 100; mp = 100; atk = coins = keys = trial = kittens = kitGift = falls = naps = 0;
        for (int& b : bought) b = 0;
        flags.clear(); tally.clear(); charms = 0; worn[0] = worn[1] = -1; tipAt = -1; tipOk = 0; page = PG_NONE; played = 0; finished = false; cameFrom = "";
        room = &ROOMS[0]; roomId = "";
        state = ST_PLAY; enter("village", ""); y += 8;
        say("wake");
    }
    void toTitle() {
        state = ST_TITLE; talk.clear(); foes.clear(); shots.clear(); parts.clear(); music();
        menu = {};
        if (load(true)) menu.items.push_back({"Continue", 0, [this] { menu.items.clear(); go([this] { if (load()) { hp = hpMax; mp = (float)mpMax; if (chimes >= 5) chimes = 5; state = ST_PLAY; std::string r = roomId, f = cameFrom; roomId = ""; room = &ROOMS[0]; enter(r, f); banner = 3; bannerText = room->name; bannerSub = objective(); } }); }, nullptr});
        audio.volumes(musicVol / 10.f, soundVol / 10.f);
        menu.items.push_back({"New Game", 0, [this] { menu.items.clear(); go([this] { state = ST_INTRO; introT = 0; introAt = 0; music(); }); }, nullptr});
        menu.items.push_back({"Controls", 0, [this] { page = PG_CONTROLS; }, nullptr});
        menu.items.push_back({"Fullscreen (F11)", 0, [this] { wantFull = true; }, nullptr});
        menu.items.push_back({"Quit", 0, [this] { quit = true; }, nullptr});
    }
    void pause() {
        menu = {}; menu.title = "Paused";
        auto vol = [this](int& v) { return [this, &v] { v = (v + 1) % 11; audio.volumes(musicVol / 10.f, soundVol / 10.f); sfx(SX_OK); }; };
        menu.items = {{"Keep going", 0, [this] { menu.items.clear(); }, nullptr},
                      {"Journal", 0, [this] { page = PG_JOURNAL; }, nullptr},
                      {"Charms", 0, [this] { charmMenu(); }, nullptr},
                      {"Fish book", 0, [this] { page = PG_FISH; }, [this] { return std::to_string(tally["kinds"]) + "/" + std::to_string(FISH_N); }},
                      {"Controls", 0, [this] { page = PG_CONTROLS; }, nullptr},
                      {"Start this room again (R)", 0, [this] { menu.items.clear(); if (!bossArea()) retry(); }, nullptr},
                      {"Return to Bellflower", 0, [this] { menu.items.clear(); go([this] { enter("village", "x"); }); }, nullptr},
                      {"Music", 0, vol(musicVol), [this] { return std::to_string(musicVol); }},
                      {"Sounds", 0, vol(soundVol), [this] { return std::to_string(soundVol); }},
                      {"Fullscreen (F11)", 0, [this] { wantFull = true; }, nullptr},
                      {"Save and quit to title", 0, [this] { save(); menu.items.clear(); go([this] { toTitle(); }); }, nullptr}};
        menu.back = [this] { menu.items.clear(); };
        sfx(SX_OK);
    }
    void charmMenu() {
        menu = {}; menu.title = "Charms (wear two)";
        for (int i = 0; i < CHARM_N; i++) if (charms >> i & 1) menu.items.push_back({CHARMS[i].name, 0, [this, i] {
            if (worn[0] == i) worn[0] = -1; else if (worn[1] == i) worn[1] = -1; else if (worn[0] < 0) worn[0] = i; else if (worn[1] < 0) worn[1] = i; else { sfx(SX_NO); return; }
            sfx(SX_KEY); }, [this, i] { return std::string(wears(i) ? "worn" : "-"); }});
        if (menu.items.empty()) menu.items.push_back({"None yet. Villagers have requests!", 0, [] {}, nullptr});
        menu.items.push_back({"Back", 0, [this] { pause(); }, nullptr});
        menu.back = [this] { pause(); };
    }
    void tickMenu() {
        int n = (int)menu.items.size(), was = menu.sel;
        if (in.hit[K_DOWN]) menu.sel = (menu.sel + 1) % n;
        if (in.hit[K_UP]) menu.sel = (menu.sel + n - 1) % n;
        if (was != menu.sel) sfx(SX_BLIP, 1.4f);
        if (in.hit[K_ATK] || in.hit[K_USE]) { atkCd = .25f; sfx(SX_OK); auto f = menu.items[menu.sel].go; f(); }
        else if (in.hit[K_ESC] && menu.back) { auto f = menu.back; f(); }
    }
    void tick() {
        clock += DT;
        if (in.hit[K_FULL]) wantFull = true;
        shake = std::max(0.f, shake - 30 * DT); flash = std::max(0.f, flash - 2.4f * DT); banner = std::max(0.f, banner - DT);
        for (auto& p : parts) { p.life -= DT; p.x += p.vx * DT; p.y += p.vy * DT; p.vy += p.g * DT; p.vx *= .95f; p.vy *= .95f; }
        parts.erase(std::remove_if(parts.begin(), parts.end(), [](Part& p) { return p.life <= 0; }), parts.end());
        for (auto& e : fx) e.t += DT;
        fx.erase(std::remove_if(fx.begin(), fx.end(), [](Fx& e) { return e.t >= e.dur; }), fx.end());
        for (auto& p : prints) p.t -= DT;
        while (!prints.empty() && prints[0].t <= 0) prints.erase(prints.begin());
        kickX *= .8f; kickY *= .8f; bossCard = std::max(0.f, bossCard - DT);
        for (auto& p : pops) p.t += DT;
        pops.erase(std::remove_if(pops.begin(), pops.end(), [](Pop& p) { return p.t > 1.5f; }), pops.end());
        for (auto& q : ghosts) q.second -= DT;
        ghosts.erase(std::remove_if(ghosts.begin(), ghosts.end(), [](auto& q) { return q.second <= 0; }), ghosts.end());
        if (irisDir < 0) { iris -= DT * 3.2f; if (iris <= 0) { iris = 0; irisDir = 1; auto f = irisFn; irisFn = nullptr; if (f) f(); } }
        else if (irisDir > 0) { iris += DT * 2.6f; if (iris >= 1) { iris = 1; irisDir = 0; } }
        else if (page) { if (in.hit[K_ATK] || in.hit[K_USE] || in.hit[K_ESC]) { page = PG_NONE; sfx(SX_OK); } }
        else if (menu.open()) tickMenu();
        else if (!talk.empty()) tickTalk();
        else switch (state) {
            case ST_TITLE: break;
            case ST_INTRO: {
                float was = introT; introT += DT;
                static const float cue[] = {.6f, 2.4f, .5f, 1.2f, 2.2f};  // when each picture makes its sound
                static const int snd[] = {SX_BIGBELL, SX_HEART, SX_ROAR, SX_BIGCRACK, SX_BELL};
                if (was < cue[introAt] && introT >= cue[introAt]) { sfx(snd[introAt]); if (introAt == 3) { shake = 14; flash = 1; } }
                if (in.hit[K_ESC]) { introDone(); break; }
                if (introT > INTRO[introAt].secs || (introT > .5f && (in.hit[K_ATK] || in.hit[K_USE]))) { if (introAt + 1 < INTRO_N) { introAt++; introT = 0; sfx(SX_OK); } else introDone(); }
                break; }
            case ST_PLAY:
                played += DT;
                if (fish.st) { tickFish(); tickWorld(); break; }
                if (in.hit[K_ESC]) { pause(); break; }
                if (in.hit[K_RESET] && !bossArea()) { retry(); break; }
                if (stop > 0) { stop -= DT; break; }
                tickPlayer(); tickTip();
                if (state == ST_PLAY && talk.empty()) tickWorld();
                if (visual) { bool fightOn = false; for (auto& f : foes) fightOn |= dist(f.x, f.y, x, y) < 560; audio.tense(fightOn); }
                break;
            case ST_DEAD: finaleT += DT; if (finaleT > 1 && (in.hit[K_ATK] || in.hit[K_USE])) { retry(); finaleT = -9; } break;
            case ST_FINALE:
                if (finaleT > 0) {
                    float was = finaleT; finaleT += DT;
                    for (float b : {.6f, 2.8f, 5.f}) if (was < b && finaleT >= b) { sfx(SX_BIGBELL); shake = 7; rings.push_back({19.5f * T, 3.f * T, 20, 520, 1700, 0, true}); burst(19.5f * T, 3.4f * T, 40, 0xfff0a0, 420, 2, 14); }
                    for (auto& r : rings) r.r += r.speed * DT;
                    ambientBoost = std::clamp((finaleT - 2) / 5, 0.f, 1.f);
                    if (finaleT > 10 && !irisDir) go([this] { state = ST_CREDITS; finaleT = 0; ambientBoost = 0; rings.clear(); });
                }
                break;
            case ST_CREDITS: finaleT += DT * (in.down[K_ATK] ? 4 : 1); if (finaleT > 58 && (in.hit[K_USE] || in.hit[K_ATK])) go([this] { toTitle(); }); break;
        }
        float tx = x - SW / 2.f + std::cos(face) * 30, ty = y - 40 - SH / 2.f + std::sin(face) * 20;
        if (state == ST_FINALE) { tx = 19.5f * T - SW / 2.f; ty = 0; }
        float ox = camX, oy = camY;
        camX = tx; camY = ty; clampCam();
        camX = ox + (camX - ox) * .1f; camY = oy + (camY - oy) * .1f;
        in.endTick();
    }
};
