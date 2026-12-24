// Synthesizer, sequencer and sound effects. Every sound is computed here.
#pragma once
#include "platform.h"
#include <algorithm>
#include <cmath>
#include <mutex>
#include <sstream>

// Melody tokens are eighth notes: note name + octave, "-" holds, "." rests.
struct Song {
    float bpm;
    int shift;           // transpose in semitones
    int lead;            // 0 bell, 1 flute, 2 pluck
    int beat;            // 0 none, 1 soft, 2 groove, 3 battle
    const char* chords;  // one per bar
    const char* tune;
};
const Song SONGS[] = {
    // 0 title and ending: the Moon Bell theme
    {84, 0, 0, 0, "F G Em Am F G C C F G E Am F G C C",
     "a5 - g5 - c5 - e5 - d5 - - - g5 - b5 - g5 - - - e5 - b4 - c5 - - - . - a4 c5 "
     "f5 - e5 - c5 - f5 - g5 - a5 - b5 - d6 - c6 - - - g5 - e5 - c5 - - - - - . - "
     "a5 - c6 - a5 - f5 - g5 - b5 - g5 - d5 - e5 - g#5 - b5 - e6 - d6 - c6 - - - a5 - "
     "f5 - a5 - c6 - a5 - b5 - g5 - d6 - b5 - c6 - - - - - - - . - . - . - . -"},
    // 1 village
    {104, 0, 2, 1, "C Am F G C Am F G F Em Dm C F G C C",
     "e5 . g5 . c6 - b5 a5 g5 - e5 - c5 - . . a4 . c5 . f5 - e5 d5 d5 - - - g4 - b4 - "
     "e5 . g5 . c6 - d6 c6 a5 - g5 - e5 - . . f5 . e5 . d5 - c5 d5 g5 - - - . . . . "
     "a5 - f5 a5 c6 - a5 - g5 - e5 g5 b5 - g5 - f5 - d5 f5 a5 - f5 - e5 - g5 - c5 - . . "
     "a5 - . a5 g5 - f5 - g5 - . g5 a5 - b5 - c6 - - - g5 - e5 - c5 - - - . . . ."},
    // 2 petal woods
    {112, 2, 1, 1, "Am F C G Am F G G F G Em Am Dm F E E",
     "a4 - c5 - e5 - d5 c5 c5 - a4 - f4 - . . g4 - c5 - e5 - g5 e5 d5 - - - b4 - . . "
     "a4 - c5 - e5 - a5 g5 f5 - e5 - c5 - . . d5 - e5 - d5 - b4 - g4 - b4 - d5 - . . "
     "f5 - - e5 f5 - a5 - g5 - - f5 g5 - b5 - e5 - - d5 e5 - g5 - a5 - - - e5 - . . "
     "d5 - f5 - a5 - d6 - c6 - a5 - f5 - . . e5 - - - g#5 - - - b5 - - - . . . ."},
    // 3 seashell shore
    {118, 5, 2, 2, "C G Am Em F C Dm G C G Am Em F G C C",
     "g5 . e5 . c5 . e5 g5 b5 - g5 . d5 . . . c6 . a5 . e5 . a5 c6 b5 - g5 . e5 . . . "
     "a5 . f5 . c5 . f5 a5 g5 - e5 . c5 . . . f5 . d5 . a4 . d5 f5 g5 - - - b5 - . . "
     "e6 - d6 c6 g5 - . . d6 - c6 b5 g5 - . . c6 - b5 a5 e5 - . . b5 - a5 g5 e5 - . . "
     "f5 - a5 - c6 - a5 - g5 - b5 - d6 - b5 - c6 . g5 . e5 . g5 . c6 - - - . . . ."},
    // 4 crystal hollow
    {80, -3, 0, 0, "Am Em F C Dm Am E E Am Em F C Dm E Am Am",
     "a5 - - - e5 - - - g5 - - - b4 - - - c5 - f5 - a5 - - - g5 - - - . - e5 - "
     "d5 - - - f5 - a5 - e5 - - - c5 - - - b4 - - - e5 - - - g#5 - - - - - . - "
     "a5 - b5 - c6 - - - b5 - - - g5 - e5 - f5 - g5 - a5 - c6 - g5 - - - e5 - . - "
     "f5 - - - d5 - - - e5 - - - g#5 - b5 - a5 - - - - - - - . - . - . - . -"},
    // 5 snowbell peak
    {92, 7, 0, 1, "F C Dm Am F C G G Am F C G Dm F G C",
     "c6 - a5 - f5 - a5 - g5 - - - e5 - . - f5 - a5 - d6 - c6 - a5 - - - e5 - . - "
     "f5 - g5 - a5 - c6 - g5 - e5 - c5 - . - d5 - e5 - g5 - b5 - d6 - - - . - . - "
     "e6 - d6 - c6 - a5 - c6 - a5 - f5 - . - g5 - c6 - e6 - c6 - d6 - - - b5 - . - "
     "f5 - a5 - d6 - a5 - c6 - a5 - f5 - . - g5 - b5 - d6 - g6 - e6 - - - c6 - . -"},
    // 6 silent shrine
    {76, -2, 1, 0, "Am F Dm E Am F E Am F C Dm Am F E Am Am",
     "e5 - - - c5 - a4 - a5 - - - g5 - f5 - f5 - - - d5 - a4 - g#4 - - - b4 - e5 - "
     "e5 - - - a5 - c6 - c6 - b5 - a5 - f5 - g#5 - - - b5 - e5 - a5 - - - - - . - "
     "c6 - - - a5 - f5 - g5 - - - e5 - c5 - f5 - a5 - d5 - f5 - e5 - - - c5 - . - "
     "d5 - c5 - a4 - f4 - g#4 - b4 - e5 - d5 - c5 - - - a4 - - - - - . - . - . -"},
    // 7 boss
    {150, 0, 2, 3, "Am Am F G Am Am F E Dm Am Dm E F G Am E",
     "a4 . a4 c5 e5 - d5 c5 a4 . a4 c5 e5 - g5 e5 f5 - e5 - c5 - a4 - g4 - b4 - d5 - g5 - "
     "a5 . a5 g5 e5 - d5 c5 a5 . a5 b5 c6 - b5 a5 f5 - a5 - c6 - a5 - g#5 - - - e5 - . . "
     "d5 . f5 . a5 - f5 d5 c5 . e5 . a5 - e5 c5 d5 . f5 . a5 - d6 - b5 - g#5 - e5 - . . "
     "f5 . a5 . c6 - a5 f5 g5 . b5 . d6 - b5 g5 a5 - c6 - e6 - c6 - b5 - g#5 - e5 - . ."},
    // 8 Hush: the Moon Bell theme in minor, at speed
    {140, 0, 0, 3, "F G Em Am F G Am Am Dm Em F G F E Am E",
     "a5 - g5 - c5 - e5 - d5 - - - g5 - b5 - g5 - - - e5 - b4 - c5 - - - e5 - a5 - "
     "f5 - e5 - c5 - f5 - g5 - a5 - b5 - d6 - c6 - b5 - a5 - e5 - a5 - - - - - . - "
     "d5 f5 a5 f5 d6 - a5 - e5 g5 b5 g5 e6 - b5 - f5 a5 c6 a5 f6 - c6 - g5 b5 d6 b5 g6 - d6 - "
     "c6 - a5 - f5 - a5 - b5 - g#5 - e5 - g#5 - a5 - c6 - e6 - a6 - g#6 - e6 - b5 - g#5 -"},
};

enum Sfx { SX_SWING, SX_HIT, SX_KILL, SX_HURT, SX_DASH, SX_BUBBLE, SX_POP, SX_BOMB, SX_BOOM, SX_COIN, SX_HEART, SX_OPEN, SX_KEY, SX_BLIP, SX_OK,
           SX_NO, SX_BELL, SX_PLATE, SX_PUSH, SX_ROAR, SX_WARN, SX_WIN, SX_FALL, SX_MEOW, SX_ICE, SX_SHOOT, SX_NOTE0, SX_NOTE1, SX_NOTE2, SX_NOTE3, SX_BIGBELL, SX_CHARGE };

struct Audio {
    enum { BELL, FLUTE, PLUCK, BASS, PAD, NOISE, SQUARE, SINE };
    struct Voice { int type; float f0, f1, dur, vol, pan, delay, t, ph, lp; bool sfx; };
    std::vector<Voice> v;
    std::mutex mu;
    float music = .7f, sound = .8f;
    int song = -1, want = -1, step = 0;
    double left = 0;
    float fade = 1;
    std::vector<int> tune, chord;
    std::vector<bool> minor;
    std::vector<float> dl, dr;
    size_t dp = 0;
    uint32_t seed = 7;
    Audio() : dl(RATE * 3 / 8), dr(RATE * 3 / 8) {}

    static float hz(float midi) { return 440 * std::pow(2.f, (midi - 69) / 12); }
    static int noteOf(const std::string& s) {
        static const int base[] = {9, 11, 0, 2, 4, 5, 7};
        int n = base[s[0] - 'a'];
        if (s[1] == '#') n++;
        return n + 12 * (s.back() - '0' + 1);
    }
    void add(int type, float f0, float f1, float dur, float vol, float pan = 0, float delay = 0, bool sfx = true) {
        if (v.size() < 90) v.push_back({type, f0, f1, dur, vol, pan, delay, 0, 0, 0, sfx});
    }
    void play(int s) { std::lock_guard<std::mutex> g(mu); want = s; }
    void volumes(float m, float s) { std::lock_guard<std::mutex> g(mu); music = m; sound = s; }

    void sfx(int id, float pitch = 1) {
        std::lock_guard<std::mutex> g(mu);
        float p = pitch;
        auto n = [&](int midi) { return hz((float)midi) * p; };
        switch (id) {
        case SX_SWING: add(NOISE, 5200 * p, 1200, .11f, .22f); add(SINE, 700 * p, 260, .09f, .10f); break;
        case SX_HIT: add(NOISE, 2600, 500, .08f, .40f); add(SQUARE, 330 * p, 120, .09f, .16f); break;
        case SX_KILL: add(SQUARE, 520 * p, 1300, .10f, .12f); add(BELL, 1046 * p, 1046, .4f, .25f, 0, .05f); add(NOISE, 3000, 300, .2f, .25f); break;
        case SX_HURT: add(SQUARE, 420, 130, .25f, .25f); add(NOISE, 1500, 300, .15f, .3f); break;
        case SX_DASH: add(NOISE, 900, 5200, .18f, .28f); add(SINE, 380, 900, .15f, .12f); break;
        case SX_BUBBLE: add(SINE, 380 * p, 1250, .12f, .35f); break;
        case SX_POP: add(SINE, 1200 * p, 400, .06f, .35f); add(NOISE, 5000, 3000, .04f, .15f); break;
        case SX_BOMB: add(SINE, 260, 180, .12f, .4f); break;
        case SX_BOOM: add(NOISE, 1400, 60, .6f, .9f); add(SINE, 120, 34, .5f, .9f); break;
        case SX_COIN: add(BELL, n(88), n(88), .15f, .2f); add(BELL, n(93), n(93), .35f, .22f, 0, .06f); break;
        case SX_HEART: for (int i = 0; i < 3; i++) add(BELL, n(76 + i * 4), n(76 + i * 4), .4f, .25f, 0, i * .07f); break;
        case SX_OPEN: add(NOISE, 500, 1600, .3f, .3f); for (int i = 0; i < 4; i++) add(BELL, n(72 + i * 5), n(72 + i * 5), .5f, .25f, 0, .1f + i * .08f); break;
        case SX_KEY: add(BELL, n(84), n(84), .4f, .3f); add(BELL, n(91), n(91), .6f, .3f, 0, .1f); break;
        case SX_BLIP: add(SINE, 620 * p, 560 * p, .035f, .13f); break;
        case SX_OK: add(BELL, n(79), n(79), .2f, .22f); break;
        case SX_NO: add(SQUARE, 200, 150, .16f, .16f); break;
        case SX_BELL: add(BELL, n(81), n(81), 1.2f, .4f); add(BELL, n(88), n(88), 1, .2f); break;
        case SX_PLATE: add(SINE, 180, 90, .12f, .5f); add(BELL, n(74), n(74), .4f, .25f, 0, .05f); break;
        case SX_PUSH: add(NOISE, 420, 260, .2f, .5f); break;
        case SX_ROAR: add(SQUARE, 110, 55, .7f, .35f); add(NOISE, 800, 200, .7f, .5f); break;
        case SX_WARN: add(SQUARE, 700, 700, .07f, .10f); add(SQUARE, 700, 700, .07f, .10f, 0, .12f); break;
        case SX_WIN: { int a[] = {72, 76, 79, 84, 79, 84, 88}; for (int i = 0; i < 7; i++) add(BELL, n(a[i]), n(a[i]), i == 6 ? 1.6f : .4f, .35f, 0, i * .12f); break; }
        case SX_FALL: add(SINE, 900, 120, .45f, .3f); break;
        case SX_MEOW: add(FLUTE, 620 * p, 980 * p, .16f, .35f); add(FLUTE, 980 * p, 560 * p, .28f, .35f, 0, .15f); break;
        case SX_ICE: add(NOISE, 7000, 2500, .25f, .4f); add(BELL, n(96), n(96), .4f, .25f); add(BELL, n(101), n(101), .4f, .2f, 0, .05f); break;
        case SX_SHOOT: add(SINE, 900 * p, 400, .12f, .2f); break;
        case SX_NOTE0: case SX_NOTE1: case SX_NOTE2: case SX_NOTE3: { int a[] = {72, 76, 79, 84}; add(BELL, n(a[id - SX_NOTE0]), n(a[id - SX_NOTE0]), 1.4f, .45f); break; }
        case SX_BIGBELL: for (int i : {45, 57, 64, 69, 76}) add(BELL, n(i), n(i), 5, .32f); break;
        case SX_CHARGE: add(SINE, 300, 1100, .4f, .14f); break;
        }
    }

    void load(int s) {
        song = s; step = 0; left = 0; tune.clear(); chord.clear(); minor.clear();
        if (s < 0) return;
        std::stringstream a(SONGS[s].tune), b(SONGS[s].chords);
        std::string t;
        while (a >> t) tune.push_back(t == "-" ? -1 : t == "." ? -2 : noteOf(t));
        while (b >> t) {
            chord.push_back(noteOf(std::string(1, (char)(t[0] + 32)) + "3"));
            minor.push_back(t.back() == 'm');
        }
    }
    // One step is a sixteenth note.
    void tick() {
        const Song& s = SONGS[song];
        int bars = (int)chord.size(), bar = step / 16 % bars, in = step % 16;
        float st = 60 / s.bpm / 4;
        int root = chord[bar] + s.shift, third = minor[bar] ? 3 : 4;
        int tones[] = {0, third, 7, 12, 12 + third, 19};
        if (in % 2 == 0) {
            size_t i = (size_t)(step / 2) % tune.size();
            int n = tune[i];
            if (n >= 0) {
                int hold = 1;
                while (i + hold < tune.size() && tune[i + hold] == -1) hold++;
                float f = hz((float)n + s.shift), d = hold * 2 * st;
                if (s.lead == 1) add(FLUTE, f, f, d, .17f, .1f, 0, false);
                else add(s.lead ? PLUCK : BELL, f, f, std::max(d * 1.4f, .5f), .20f, .1f, 0, false);
            }
            static const int arp[] = {0, 2, 3, 4, 3, 2, 4, 2};
            float f = hz((float)root + 12 + tones[arp[in / 2]]);
            add(s.beat == 3 ? PLUCK : BELL, f, f, .45f, .06f, in % 4 ? -.5f : .5f, 0, false);
        }
        if (in == 0) for (int i = 0; i < 3; i++) add(PAD, hz((float)root + 12 + tones[i]), hz((float)root + 12 + tones[i]), 16 * st + .3f, .045f, (i - 1) * .6f, 0, false);
        bool b = s.beat == 3 ? in % 2 == 0 : s.beat == 2 ? in == 0 || in == 6 || in == 10 : in == 0 || (in == 8 && s.beat);
        if (b) { float f = hz((float)root - 12 + (s.beat == 3 && in % 4 == 2 ? 12 : in == 10 ? 7 : 0)); add(BASS, f, f, s.beat == 3 ? .2f : s.beat ? .5f : 1.6f, .22f, 0, 0, false); }
        if (s.beat) {
            if (in == 0 || (s.beat > 1 && in == 8) || (s.beat == 3 && in % 4 == 0)) add(SINE, 150, 42, .16f, s.beat == 1 ? .3f : .45f, 0, 0, false);
            if (s.beat > 1 && in % 8 == 4) { add(NOISE, 3200, 1400, .13f, .16f, 0, 0, false); add(SINE, 260, 160, .08f, .14f, 0, 0, false); }
            if (in % (s.beat == 3 ? 2 : 4) == (s.beat == 3 ? 0 : 2)) add(NOISE, 9500, 9000, .035f, .055f, .3f, 0, false);
        }
        step++;
    }
    float wave(Voice& a) {
        float k = a.t / a.dur, f = a.f0 + (a.f1 - a.f0) * k, e, s, w = a.ph * 6.2831853f;
        a.ph += f / RATE;
        if (a.ph > 64) a.ph -= 64;
        float att = std::min(1.f, a.t * 400), rel = std::min(1.f, (a.dur - a.t) * 60);
        switch (a.type) {
        case BELL: e = std::exp(-a.t * 3.2f / std::max(.4f, a.dur)); s = std::sin(w) + .35f * std::sin(w * 2) * e + .28f * std::sin(w * 3.98f) * e * e * e + .1f * std::sin(w * 6.8f) * std::exp(-a.t * 22); return s * e * att * rel * .8f;
        case FLUTE: s = std::sin(w + .12f * std::sin(a.t * 33) * std::min(1.f, a.t * 3)) + .22f * std::sin(w * 2) + .06f * std::sin(w * 3); return s * std::min(1.f, a.t * 28) * std::min(1.f, (a.dur - a.t) * 18) * .8f;
        case PLUCK: e = std::exp(-a.t * 5); s = std::sin(w) + .5f * e * std::sin(w * 2) + .3f * e * e * std::sin(w * 3) + .15f * e * e * std::sin(w * 5); return s * e * att * rel;
        case BASS: e = std::exp(-a.t * 3); s = std::sin(w) + .35f * std::sin(w * 2) + .12f * std::sin(w * 3); return s * e * att * rel;
        case PAD: s = std::sin(w) + .5f * std::sin(w * 1.004f) + .3f * std::sin(w * 2.003f); return s * std::min(1.f, a.t * 2.5f) * std::min(1.f, (a.dur - a.t) * 3);
        case NOISE: { seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5; float n = (int32_t)seed / 2147483648.f; a.lp += (n - a.lp) * std::min(.95f, f / 7000); return a.lp * (1 - k) * (1 - k) * att; }
        case SQUARE: s = std::tanh(3 * std::sin(w)); return s * (1 - k) * att;
        default: return std::sin(w) * (1 - k) * att;
        }
    }
    void render(int16_t* o, int n) {
        std::lock_guard<std::mutex> g(mu);
        for (int i = 0; i < n; i++) {
            if (want != song) {
                fade -= 1.f / (RATE * .5f);
                if (fade <= 0 || song < 0) { load(want); fade = 1; v.erase(std::remove_if(v.begin(), v.end(), [](Voice& a) { return !a.sfx; }), v.end()); }
            }
            if (song >= 0 && (left -= 1) <= 0) { left += RATE * 60.0 / SONGS[song].bpm / 4; tick(); }
            float l = 0, r = 0, sl = 0, sr = 0;
            for (size_t k = 0; k < v.size();) {
                Voice& a = v[k];
                if (a.delay > 0) { a.delay -= 1.f / RATE; k++; continue; }
                float s = wave(a) * a.vol;
                (a.sfx ? sl : l) += s * (1 - a.pan * .5f);
                (a.sfx ? sr : r) += s * (1 + a.pan * .5f);
                a.t += 1.f / RATE;
                if (a.t >= a.dur) { a = v.back(); v.pop_back(); } else k++;
            }
            l = l * music * fade + sl * sound; r = r * music * fade + sr * sound;
            float el = dl[dp], er = dr[dp];
            dl[dp] = l * .22f + er * .42f; dr[dp] = r * .22f + el * .42f;
            dp = (dp + 1) % dl.size();
            o[i * 2] = (int16_t)(std::tanh((l + el) * .8f) * 30000);
            o[i * 2 + 1] = (int16_t)(std::tanh((r + er) * .8f) * 30000);
        }
    }
};
