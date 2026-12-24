// Synthesizer, sequencer, sound effects and reverb. Every sound is computed here.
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
    int lead;            // 0 music box, 1 flute, 2 harp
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
           SX_NO, SX_BELL, SX_PLATE, SX_PUSH, SX_ROAR, SX_WARN, SX_WIN, SX_FALL, SX_MEOW, SX_ICE, SX_SHOOT, SX_NOTE0, SX_NOTE1, SX_NOTE2, SX_NOTE3, SX_BIGBELL, SX_CHARGE,
           SX_HITBIG, SX_RUSTLE, SX_SPLASH, SX_BIGCRACK, SX_COUNT };

struct Audio {
    enum { SINE, TRI, PULSE, STRINGS, BELL, BOX, HARP, FLUTE, MARIMBA, BASS, NOISE, VOWEL };
    enum { B_SFX, B_MUSIC, B_FIGHT, B_AIR };  // buses
    struct Voice {
        int type; float f0, f1, dur, vol, pan, delay, att, q; int bus; float wet;
        float t = 0, ph = 0, ph2 = 0, a = 0, b = 0;  // clock, phases, filter memory
        std::vector<float> str;                      // the string of a HARP voice
        size_t at = 0;
    };
    // A small hall: four damped combs and two allpasses per side.
    struct Hall {
        std::vector<float> c[4], p[2];
        size_t ci[4] = {}, pi[2] = {};
        float lp[4] = {};
        explicit Hall(int off) {
            static const int C[] = {1557, 1617, 1491, 1422}, P[] = {556, 341};
            for (int i = 0; i < 4; i++) c[i].assign((size_t)(C[i] + off), 0);
            for (int i = 0; i < 2; i++) p[i].assign((size_t)(P[i] + off), 0);
        }
        float run(float x) {
            float o = 0;
            for (int i = 0; i < 4; i++) {
                float y = c[i][ci[i]];
                lp[i] = y * .68f + lp[i] * .32f + 1e-18f;
                c[i][ci[i]] = x + lp[i] * .85f;
                if (++ci[i] >= c[i].size()) ci[i] = 0;
                o += y;
            }
            for (int i = 0; i < 2; i++) {
                float y = p[i][pi[i]], in = o + y * .5f;
                p[i][pi[i]] = in; o = y - in * .5f;
                if (++pi[i] >= p[i].size()) pi[i] = 0;
            }
            return o * .22f;
        }
    };
    std::vector<Voice> v;
    std::mutex mu;
    float music = .7f, sound = .8f;
    int song = -1, want = -1, step = 0, pass = 0, area = -1, chimes = 0;
    double left = 0;
    float fade = 1, tension = 0, tenseWant = 0, duck = 0, gain = 1, airT = 0, air[4] = {};
    std::vector<int> tune, chord;
    std::vector<bool> minor;
    std::vector<float> dl, dr;
    size_t dp = 0;
    Hall hl{0}, hr{23};
    uint32_t seed = 7;
    Audio() : dl(RATE * 3 / 8), dr(RATE * 3 / 8) {}

    float white() { seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5; return (int32_t)seed / 2147483648.f; }
    float rnd01() { return white() * .5f + .5f; }
    static float hz(float midi) { return 440 * std::pow(2.f, (midi - 69) / 12); }
    static int noteOf(const std::string& s) {
        static const int base[] = {9, 11, 0, 2, 4, 5, 7};
        int n = base[s[0] - 'a'];
        if (s[1] == '#') n++;
        return n + 12 * (s.back() - '0' + 1);
    }
    void add(int type, float f0, float f1, float dur, float vol, float delay = 0, float pan = 0, float att = .002f, float q = .8f, int bus = B_SFX, float wet = .15f) {
        if (v.size() >= 110) return;
        Voice a{type, f0, f1, dur, vol, pan, delay, att, q, bus, wet, 0, 0, 0, 0, 0, {}, 0};
        if (type == HARP) {  // a plucked string: noise in a loop that slowly loses its edge
            a.str.resize((size_t)std::max(8.f, RATE / f0));
            float s = 0;
            for (auto& x : a.str) { s += (white() - s) * .55f; x = s * 1.6f; }
        }
        v.push_back(std::move(a));
    }
    void play(int s) { std::lock_guard<std::mutex> g(mu); want = s; }
    void volumes(float m, float s) { std::lock_guard<std::mutex> g(mu); music = m; sound = s; }
    void place(int a, int c) { std::lock_guard<std::mutex> g(mu); area = a; chimes = c; }
    void tense(bool on) { tenseWant = on ? 1.f : 0.f; }

    void foot(int k, float p) {
        std::lock_guard<std::mutex> g(mu);
        float w = .8f + .4f * rnd01();
        if (k == 0) { add(NOISE, 3200 * p, 1900, .07f, .10f * w, 0, 0, .012f, .7f); add(NOISE, 5200 * p, 4200, .04f, .05f * w, .03f, 0, .008f); }
        else if (k == 1) { add(NOISE, 1500 * p, 700, .09f, .15f * w, 0, 0, .014f, .6f); }
        else if (k == 2) { add(SINE, 210 * p, 110, .05f, .14f * w); add(NOISE, 2600 * p, 1800, .025f, .09f * w); }
        else { add(TRI, 260 * p, 150, .07f, .20f * w); add(NOISE, 900 * p, 600, .03f, .10f * w); }
    }
    // Most effects are three layers: a click to start, a body with weight, and a tail.
    void sfx(int id, float pitch = 1, float pan = 0) {
        std::lock_guard<std::mutex> g(mu);
        const float p = pitch * (1 + white() * .025f), w = 1 + white() * .1f;
        auto noise = [&](float a, float b, float d, float vol, float dl = 0, float att = .002f, float q = .8f, float wet = .12f) { add(NOISE, a * p, b * p, d, vol * w, dl, pan, att, q, B_SFX, wet); };
        auto tone = [&](int ty, float a, float b, float d, float vol, float dl = 0, float att = .002f, float wet = .12f) { add(ty, a * p, b * p, d, vol * w, dl, pan, att, .8f, B_SFX, wet); };
        auto note = [&](int ty, float midi, float d, float vol, float dl = 0, float wet = .35f) { add(ty, hz(midi) * p, hz(midi) * p, d, vol, dl, pan, .002f, .8f, B_SFX, wet); };
        static const int PENTA[] = {84, 86, 88, 91, 93, 96};
        switch (id) {
        case SX_SWING: noise(700, 2900, .17f, .55f, 0, .05f, 1.3f); noise(2400, 5200, .11f, .16f, .02f, .04f); note(BOX, 91 + 2 * (int)(rnd01() * 3), .35f, .045f, .04f); break;
        case SX_HIT: noise(5200, 2600, .018f, .5f); tone(TRI, 270, 78, .12f, .75f); noise(1500, 380, .08f, .55f); note(BOX, (float)PENTA[(int)(rnd01() * 5.9f)], .4f, .10f, .01f); break;
        case SX_HITBIG: noise(6000, 2200, .025f, .6f); tone(SINE, 210, 44, .26f, 1.0f); tone(TRI, 330, 90, .1f, .5f); noise(2600, 260, .2f, .7f); note(BOX, 88, .7f, .14f, .01f); note(BOX, 95, .7f, .10f, .03f); break;
        case SX_KILL: noise(1300, 190, .28f, .75f, 0, .008f, .7f, .3f); tone(SINE, 280, 1100, .08f, .35f); for (int i = 0; i < 4; i++) note(BOX, 84.f + i * 4 + (i == 3), .5f, .12f, .06f + i * .045f); break;
        case SX_HURT: tone(TRI, 520, 130, .22f, .65f); noise(1900, 300, .14f, .6f); tone(SINE, 130, 48, .2f, .8f); add(VOWEL, 900 * p, 560 * p, .18f, .20f, .02f, pan); break;
        case SX_DASH: noise(500, 3600, .13f, .6f, 0, .03f, 1.1f); noise(3400, 900, .2f, .35f, .09f, .02f); tone(SINE, 170, 330, .13f, .3f); break;
        case SX_BUBBLE: tone(SINE, 340, 1050, .10f, .5f, 0, .006f, .3f); tone(SINE, 520, 1700, .07f, .2f, .05f, .004f, .3f); noise(1200, 2600, .05f, .10f); break;
        case SX_POP: tone(SINE, 1500, 420, .045f, .5f); noise(4200, 5200, .015f, .3f); tone(SINE, 900, 1900, .05f, .12f, .03f, .002f, .4f); break;
        case SX_BOMB: tone(TRI, 190, 120, .09f, .6f); noise(1800, 900, .03f, .35f); for (int i = 0; i < 3; i++) note(BOX, 79, .12f, .10f, .1f + i * .22f); break;
        case SX_BOOM: noise(5000, 900, .05f, .8f); tone(SINE, 150, 27, .75f, 1.3f); noise(900, 70, .9f, 1.3f, 0, .004f, .6f, .5f); noise(2600, 240, .4f, .6f, .02f, .01f, .7f, .5f); note(BELL, 57, 1.4f, .16f, .02f, .6f); break;
        case SX_COIN: note(BOX, 88, .12f, .22f); note(BOX, 93, .5f, .26f, .065f); noise(7000, 8000, .02f, .08f); break;
        case SX_HEART: for (int i = 0; i < 4; i++) note(MARIMBA, 72.f + std::initializer_list<int>{0, 4, 7, 12}.begin()[i], .5f, .30f, i * .065f); note(BOX, 96, .8f, .10f, .26f); break;
        case SX_OPEN: tone(TRI, 140, 210, .16f, .4f, 0, .03f); noise(600, 1500, .22f, .35f, 0, .05f, 1.6f); for (int i = 0; i < 5; i++) note(HARP, 72.f + std::initializer_list<int>{0, 4, 7, 11, 14}.begin()[i], 1.1f, .34f, .12f + i * .07f, .5f); break;
        case SX_KEY: note(BOX, 84, .4f, .22f); note(BOX, 91, .9f, .24f, .09f); noise(6500, 7500, .03f, .12f, .09f); break;
        case SX_BLIP: tone(TRI, 520, 470, .03f, .17f, 0, .003f, .02f); break;
        case SX_OK: tone(TRI, 420, 640, .04f, .28f); note(BOX, 91, .22f, .10f, .02f); break;
        case SX_NO: tone(PULSE, 175, 160, .08f, .20f); tone(PULSE, 140, 124, .12f, .20f, .1f); break;
        case SX_BELL: note(BELL, 81, 1.9f, .34f, 0, .5f); note(BELL, 88, 1.5f, .16f, .01f, .5f); noise(5200, 6200, .012f, .3f); break;
        case SX_PLATE: tone(SINE, 150, 62, .14f, .9f); noise(1300, 500, .05f, .5f); note(BOX, 79, .6f, .20f, .06f); note(BOX, 86, .7f, .16f, .13f); break;
        case SX_PUSH: noise(260, 190, .28f, 1.1f, 0, .04f, 1.4f); noise(900, 640, .22f, .22f, .02f, .05f, 2.f); break;
        case SX_ROAR: add(VOWEL, 150 * p, 74 * p, .8f, .75f, 0, pan, .05f, .8f, B_SFX, .5f); tone(PULSE, 92, 46, .8f, .32f, 0, .05f, .5f); noise(700, 180, .8f, .8f, 0, .06f, .7f, .5f); tone(SINE, 70, 34, .7f, .8f); break;
        case SX_WARN: tone(PULSE, 740, 760, .05f, .13f); tone(PULSE, 988, 1000, .08f, .13f, .075f); break;
        case SX_WIN: { static const int a[] = {72, 76, 79, 84, 79, 84, 88}; for (int i = 0; i < 7; i++) { note(HARP, (float)a[i], i == 6 ? 2.f : .6f, .42f, i * .11f, .5f); note(BOX, a[i] + 12.f, i == 6 ? 1.8f : .4f, .12f, i * .11f, .5f); } for (int i : {60, 64, 67}) note(STRINGS, (float)i, 1.6f, .10f, .66f, .5f); break; }
        case SX_FALL: tone(SINE, 980, 110, .5f, .35f, 0, .01f, .4f); tone(TRI, 490, 60, .5f, .2f, 0, .01f, .4f); break;
        case SX_MEOW: add(VOWEL, 560 * p, 860 * p, .13f, .34f, 0, pan, .03f); add(VOWEL, 860 * p, 500 * p, .26f, .34f, .12f, pan, .01f); break;
        case SX_ICE: noise(6500, 2200, .06f, .7f); for (int i = 0; i < 6; i++) note(BOX, 92 + rnd01() * 14, .3f, .13f, i * .03f + rnd01() * .02f, .5f); noise(3800, 5200, .3f, .16f, .03f, .01f, 2.f, .5f); break;
        case SX_SHOOT: tone(TRI, 760, 300, .11f, .30f); noise(1700, 700, .07f, .22f); break;
        case SX_NOTE0: case SX_NOTE1: case SX_NOTE2: case SX_NOTE3: { static const int a[] = {72, 76, 79, 84}; float m = (float)a[id - SX_NOTE0]; note(BELL, m, 2.2f, .42f, 0, .6f); note(MARIMBA, m - 12, .6f, .24f); break; }
        case SX_BIGBELL: for (int i : {45, 57, 64, 69, 76}) note(BELL, (float)i, 6, i == 45 ? .42f : .24f, 0, .9f); noise(2400, 900, .05f, .6f); tone(SINE, 90, 55, .5f, .7f); break;
        case SX_CHARGE: tone(SINE, 260, 980, .55f, .16f, 0, .15f, .4f); noise(1200, 4200, .55f, .14f, 0, .3f, 2.4f, .4f); break;
        case SX_RUSTLE: noise(3400, 5200, .07f, .30f, 0, .012f, .7f); noise(2200, 3600, .09f, .18f, .03f, .02f, .9f); break;
        case SX_SPLASH: noise(1500, 500, .22f, .5f, 0, .01f, .7f, .3f); for (int i = 0; i < 4; i++) tone(SINE, 500 + 700 * rnd01(), 1100 + 900 * rnd01(), .05f, .16f, .04f + i * .045f, .004f, .4f); break;
        case SX_BIGCRACK: noise(7000, 1500, .09f, 1.f, 0, .001f, .7f, .6f); tone(SINE, 130, 30, .8f, 1.1f); for (int i = 0; i < 9; i++) note(BELL, 70 + rnd01() * 30, 1.8f, .12f, i * .035f, .9f); for (int i = 0; i < 5; i++) tone(SINE, 900.f + i * 260, 3200.f + i * 300, .7f, .05f, .3f + i * .07f, .1f, .7f); break;
        }
    }

    void load(int s) {
        song = s; step = 0; pass = 0; left = 0; tune.clear(); chord.clear(); minor.clear();
        if (s < 0) return;
        std::stringstream a(SONGS[s].tune), b(SONGS[s].chords);
        std::string t;
        while (a >> t) tune.push_back(t == "-" ? -1 : t == "." ? -2 : noteOf(t));
        while (b >> t) {
            chord.push_back(noteOf(std::string(1, (char)(t[0] + 32)) + "3"));
            minor.push_back(t.back() == 'm');
        }
    }
    void kick(float vol, float dl = 0, int bus = B_MUSIC) { add(SINE, 165, 44, .2f, vol, dl, 0, .001f, .8f, bus, .03f); add(NOISE, 3400, 1800, .012f, vol * .3f, dl, 0, .001f, .8f, bus, 0); }
    void snare(float vol, float dl = 0, int bus = B_MUSIC) { add(NOISE, 2300, 1700, .15f, vol, dl, .1f, .001f, .6f, bus, .2f); add(TRI, 235, 170, .08f, vol * .6f, dl, 0, .001f, .8f, bus, .05f); }
    void hat(float vol, float dl = 0, int bus = B_MUSIC, float d = .035f) { add(NOISE, 9200, 9800, d, vol, dl, -.35f, .001f, .6f, bus, .05f); }
    void drum(float vol, float f, float dl = 0, int bus = B_FIGHT) { add(SINE, f * 1.7f, f, .32f, vol, dl, 0, .001f, .8f, bus, .3f); add(NOISE, 900, 300, .06f, vol * .35f, dl, 0, .001f, .7f, bus, .2f); }
    // One step is a sixteenth note.
    void tick() {
        const Song& s = SONGS[song];
        int bars = (int)chord.size(), bar = step / 16 % bars, in = step % 16;
        float st = 60 / s.bpm / 4, late = song == 1 && in % 4 == 2 ? st * .28f : 0;  // the village swings
        int root = chord[bar] + s.shift, third = minor[bar] ? 3 : 4;
        int tones[] = {0, third, 7, 12, 12 + third, 19};
        // In the village every chime that comes home adds a player to the band.
        int band = song == 1 ? chimes : pass ? 5 : bar < 4 && s.beat < 3 ? 2 : 4;
        bool second = pass & 1;  // every other time round, the tune changes hands
        auto play_ = [&](int ty, float midi, float d, float vol, float pan, float wet, float att = .002f) { float f = hz(midi); add(ty, f, f, d, vol * (.9f + .2f * rnd01()), late + rnd01() * .008f, pan, att, .8f, B_MUSIC, wet); };
        if (in % 2 == 0) {
            size_t i = (size_t)(step / 2) % tune.size();
            int n = tune[i];
            if (n >= 0) {
                int hold = 1;
                while (i + hold < tune.size() && tune[i + hold] == -1) hold++;
                float d = hold * 2 * st, m = (float)n + s.shift;
                int lead = second ? (s.lead + 1) % 3 : s.lead;
                if (lead == 1) play_(FLUTE, m, d * .96f, .20f, .1f, .4f, .035f);
                else if (lead == 0) play_(BOX, m, std::max(d * 1.5f, .9f), .23f, .1f, .45f);
                else play_(HARP, m, std::max(d * 1.6f, 1.2f), .50f, .1f, .35f);
                if (s.beat == 3) play_(PULSE, m - 12, d * .8f, .055f, -.2f, .2f, .01f);
                // a soft second voice below, on the longer notes
                if (hold > 1 && (second || band >= 4) && (song != 1 || band >= 2)) { int pc = ((int)m - root) % 12; if (pc < 0) pc += 12; play_(second ? HARP : FLUTE, m - (pc == 7 ? 7 - third : pc == 0 ? 5 : pc == third ? third : 12), d * .9f, second ? .22f : .075f, -.35f, .4f, .04f); }
            }
            static const int arp[4][8] = {{0, 2, 3, 4, 3, 2, 4, 2}, {0, 3, 2, 4, 5, 4, 3, 2}, {0, 2, 4, 2, 5, 4, 2, 3}, {3, 2, 0, 2, 4, 3, 2, 4}};
            if (song != 1 || band >= 1 || in % 4 == 0) play_(s.beat == 3 ? MARIMBA : HARP, root + 12.f + tones[arp[(bar + pass) & 3][in / 2]], .9f, in % 4 ? .13f : .17f, in % 4 ? -.5f : .5f, .3f);
        }
        if (in == 0 && band >= (song == 1 ? 3 : 1)) for (int i = 0; i < 3; i++) play_(STRINGS, root + (i ? 0.f : 12.f) + tones[i], 16 * st + .35f, .055f, (i - 1) * .6f, .5f, .35f);
        bool b = s.beat == 3 ? in % 2 == 0 : s.beat == 2 ? in == 0 || in == 6 || in == 10 : in == 0 || (in == 8 && s.beat) || (in == 14 && s.beat && bar & 1);
        if (b) play_(BASS, root - 12.f + (s.beat == 3 && in % 4 == 2 ? 12 : in == 10 || in == 8 ? 7 : in == 14 ? 5 : 0), s.beat == 3 ? .2f : s.beat ? .5f : 1.8f, .34f, 0, .05f);
        if (s.beat && band >= 1) {
            bool fill = bar % 8 == 7 && in >= 12;
            if (in == 0 || (s.beat > 1 && in == 8) || (s.beat == 3 && in % 4 == 0) || (s.beat == 1 && in == 10 && bar & 1)) kick(s.beat == 1 ? .36f : .6f, late);
            if ((s.beat > 1 && in % 8 == 4) || (fill && s.beat > 1)) snare(fill ? .14f + (in - 12) * .03f : .24f);
            else if (s.beat == 1 && in % 8 == 4) add(NOISE, 1700, 1500, .05f, .15f, late, .2f, .001f, 1.4f, B_MUSIC, .15f);
            if (s.beat == 3 || in % 2 == 0) hat((in % 4 == 2 ? .085f : .04f) * (.8f + .4f * rnd01()), late, B_MUSIC, in == 14 && bar & 1 ? .12f : .03f);
        }
        // the fighting layer: drums and a driving bass that fade in with monsters near
        if (tension > .02f && s.beat < 3 && song > 0) {
            if (in == 0 || in == 6 || in == 8 || in == 11) drum(in % 8 ? .4f : .62f, in == 6 || in == 11 ? 92 : 68);
            if (in % 8 == 4) snare(.26f, 0, B_FIGHT);
            hat(in % 4 == 2 ? .10f : .05f, 0, B_FIGHT);
            if (in % 2 == 0) { float f = hz(root - 12.f + (in % 8 == 6 ? 12 : 0)); add(BASS, f, f, .16f, .26f, 0, 0, .002f, .8f, B_FIGHT, .05f); }
            if (in % 4 == 0) { float f = hz(root + 12.f + tones[in / 4 % 3]); add(STRINGS, f, f, .16f, .08f, 0, .3f, .01f, .8f, B_FIGHT, .3f); }
        }
        if (++step % (16 * bars) == 0) pass++;
    }
    static float tri(float p) { p -= std::floor(p); return 4 * std::fabs(p - .5f) - 1; }
    static float saw(float p, float d) {  // smoothed at the jump, so high notes do not buzz
        p -= std::floor(p);
        float s = 2 * p - 1;
        if (p < d) { float x = p / d; s -= x + x - x * x - 1; } else if (p > 1 - d) { float x = (p - 1) / d; s -= x * x + x + x + 1; }
        return s;
    }
    float wave(Voice& a) {
        const float tau = 6.2831853f;
        float k = a.t / a.dur, f = a.f0 == a.f1 ? a.f0 : a.f0 * std::pow(a.f1 / a.f0, a.type == NOISE || a.type == VOWEL ? k : std::min(1.f, k * 1.6f)), dp_ = f / RATE, w = a.ph * tau, s = 0;
        a.ph += dp_;
        if (a.ph > 4096) a.ph -= 4096;
        float att = std::min(1.f, a.t / a.att), rel = std::min(1.f, (a.dur - a.t) * 90), fall = (1 - k) * (1 - k);
        switch (a.type) {
        case SINE: return std::sin(w) * fall * att;
        case TRI: return tri(a.ph) * fall * att;
        case PULSE: { a.a += ((std::sin(w) > .3f ? 1.f : -.7f) - a.a) * std::min(.6f, dp_ * 26); return a.a * (1 - k) * att * rel; }
        case STRINGS: { s = saw(a.ph, dp_) + saw(a.ph * 1.006f + .3f, dp_) + saw(a.ph * .9945f + .7f, dp_); float c = std::min(.5f, dp_ * 13); a.a += (s - a.a) * c; a.b += (a.a - a.b) * c; return a.b * .6f * att * std::min(1.f, (a.dur - a.t) * 4); }
        case BELL: { float e = std::exp(-a.t * 2.6f / std::max(.5f, a.dur * .6f)); s = std::sin(w + 1.6f * e * e * std::sin(w * 3.53f)) + .45f * std::sin(w * 2.01f) * e + .25f * std::sin(w * 2.76f) * e * e + .35f * std::sin(w * .5f) * e; return s * e * att * rel * .62f; }
        case BOX: { float e = std::exp(-a.t * 3.4f / std::max(.4f, a.dur)); s = std::sin(w) + .32f * std::sin(w * 3.01f) * std::exp(-a.t * 9) + .22f * std::sin(w * 6.27f) * std::exp(-a.t * 26); return s * e * att * rel; }
        case HARP: { size_t n = a.str.size(), j = a.at + 1 == n ? 0 : a.at + 1; s = a.str[a.at]; a.str[a.at] = (s + a.str[j]) * .4985f; a.at = j; return s * std::min(1.f, a.t * 700) * std::min(1.f, (a.dur - a.t) * 9); }
        case FLUTE: { float vib = std::sin(a.t * 32) * std::min(1.f, a.t * 2.2f) * .10f; a.a += (white() - a.a) * std::min(.5f, dp_ * 9); s = std::sin(w + vib) + .16f * std::sin(w * 2 + vib * 2) + .10f * std::sin(w * 3) + a.a * .16f; return s * att * std::min(1.f, (a.dur - a.t) * 16) * (.85f + .15f * std::sin(a.t * 32)); }
        case MARIMBA: { float e = std::exp(-a.t * 7); s = std::sin(w) + .4f * std::sin(w * 3.93f) * std::exp(-a.t * 30) + .1f * std::sin(w * 9.2f) * std::exp(-a.t * 70); return s * e * att * rel; }
        case BASS: { float e = std::exp(-a.t * 2.6f); a.a += (saw(a.ph, dp_) - a.a) * std::min(.4f, dp_ * (7 + 22 * std::exp(-a.t * 16))); return (std::sin(w) * .75f + a.a * .55f) * e * att * std::min(1.f, (a.dur - a.t) * 30); }
        case VOWEL: { s = saw(a.ph + .012f * std::sin(a.t * 40), dp_); float c = std::min(1.2f, tau * (700 + 900 * std::sin(k * 3.14159f)) / RATE); a.a += c * a.b; a.b += c * (s - a.a - .55f * a.b); return (a.a * .5f + a.b * .7f) * att * std::min(1.f, (1 - k) * 5); }
        default: {  // filtered noise, run twice per sample to stay stable near the top
            float c = 2 * std::sin(1.5708f * std::min(f, 11000.f) / RATE), r = 1 / a.q, x = white(), hi = 0;
            for (int i = 0; i < 2; i++) { a.a += c * a.b; hi = x - a.a - r * a.b; a.b += c * hi; }
            return (f > 7000 ? hi * .5f : a.b * r * 1.25f) * fall * att; }
        }
    }
    // The place itself: crickets, surf, drips, wind.
    float ambience(float& side) {
        airT += 1.f / RATE;
        if (airT > 600) airT -= 600;
        float n = white(), o = 0;
        side = 0;
        if (area < 0) return 0;
        float slow = std::sin(airT * .63f) * .5f + .5f, slow2 = std::sin(airT * .27f + 1) * .5f + .5f;
        switch (area) {
        case 0: case 1: {
            air[0] += (n - air[0]) * (.012f + .02f * slow); o = air[0] * (.10f + .10f * slow2);
            float ph = std::fmod(airT, 2.9f), c = ph < .7f ? std::max(0.f, std::sin(ph * 90)) : 0, ph2 = std::fmod(airT + 1.3f, 4.3f), c2 = ph2 < .5f ? std::max(0.f, std::sin(ph2 * 78)) : 0;
            side = std::sin(airT * 27000) * c * .010f - std::sin(airT * 24100) * c2 * .008f; break; }
        case 2: { float wv = std::pow(std::sin(airT * .42f) * .5f + .5f, 2.f); air[0] += (n - air[0]) * (.03f + .16f * wv); o = air[0] * (.05f + .24f * wv); side = o * std::sin(airT * .3f) * .4f; break; }
        case 3: air[0] += (n - air[0]) * .006f; o = air[0] * .5f; break;
        case 4: { float c = .05f + .06f * slow + .03f * slow2; air[0] += c * air[1]; air[1] += c * (n - air[0] - .35f * air[1]); o = air[1] * (.035f + .05f * slow); side = o * (slow2 - .5f); break; }
        default: air[0] += (n - air[0]) * .02f; o = air[0] * .12f * slow + .022f * std::sin(airT * 345.6f) + .016f * std::sin(airT * 518.f + std::sin(airT * .5f));
        }
        if (seed % 90000 == 0) {  // now and then, something small
            float pn = white() * .8f;
            if (area == 3) { float f = 900 + 900 * rnd01(); add(SINE, f, f * 1.7f, .06f, .16f, 0, pn, .002f, .8f, B_AIR, 1.f); }
            else if (area < 2) { float f = 1900 + 900 * rnd01(); for (int i = 0; i < 3; i++) add(SINE, f, f * 1.25f, .07f, .035f, i * .11f, pn, .02f, .8f, B_AIR, .8f); }
            else if (area == 5) add(BELL, hz(81 + 5 * (int)(rnd01() * 3)), hz(81), 3, .03f, 0, pn, .01f, .8f, B_AIR, 1.f);
        }
        return o;
    }
    void render(int16_t* o, int n) {
        std::lock_guard<std::mutex> g(mu);
        for (int i = 0; i < n; i++) {
            if (want != song) {
                fade -= 1.f / (RATE * .5f);
                if (fade <= 0 || song < 0) { load(want); fade = 1; v.erase(std::remove_if(v.begin(), v.end(), [](Voice& a) { return a.bus == B_MUSIC || a.bus == B_FIGHT; }), v.end()); }
            }
            if (song >= 0 && (left -= 1) <= 0) { left += RATE * 60.0 / SONGS[song].bpm / 4; tick(); }
            tension += (tenseWant - tension) * (tenseWant > tension ? 1.2f : .5f) / RATE;
            float bl[4] = {}, br[4] = {}, wl = 0, wr = 0;
            const float mv = music * fade * (1 - duck * .4f), lv[4] = {sound, mv, mv * tension, sound};
            for (size_t k = 0; k < v.size();) {
                Voice& a = v[k];
                if (a.delay > 0) { a.delay -= 1.f / RATE; k++; continue; }
                float s = wave(a) * a.vol, l = s * (1 - a.pan * .6f), r = s * (1 + a.pan * .6f);
                bl[a.bus] += l; br[a.bus] += r; wl += l * a.wet * lv[a.bus]; wr += r * a.wet * lv[a.bus];
                a.t += 1.f / RATE;
                if (a.t >= a.dur) { if (k + 1 < v.size()) a = std::move(v.back()); v.pop_back(); } else k++;
            }
            float side, am = ambience(side), l = (am + side) * sound, r = (am - side) * sound;
            for (int b = 0; b < 4; b++) { l += bl[b] * lv[b]; r += br[b] * lv[b]; }
            duck += (std::min(1.f, std::fabs(bl[0]) + std::fabs(br[0])) - duck) * (std::fabs(bl[0]) > duck ? .004f : .00006f);
            // echo for the music, hall for everything
            float el = dl[dp], er = dr[dp];
            dl[dp] = bl[1] * mv * .16f + er * .36f; dr[dp] = br[1] * mv * .16f + el * .36f;
            dp = (dp + 1) % dl.size();
            wl += el * .4f; wr += er * .4f;
            float roomy = area == 3 ? 1.5f : area == 5 ? 1.7f : 1.f;
            l += el + hl.run(wl) * roomy; r += er + hr.run(wr) * roomy;
            // gentle limiter: quick to pull down, slow to let go
            float top = std::max(std::fabs(l), std::fabs(r)) * gain;
            gain += top > .8f ? (.8f / top - 1) * gain * .02f : (1.15f - gain) * .00002f;
            o[i * 2] = (int16_t)(std::tanh(l * gain) * 31000);
            o[i * 2 + 1] = (int16_t)(std::tanh(r * gain) * 31000);
        }
    }
};
