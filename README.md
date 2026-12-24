# Mochi and the Moon Bell

![Playing](v2/docs/play.gif)

A small action adventure about cat girls, in C++17 with no libraries.

The Moon Bell of Bellflower Village has gone silent. Mochi, its apprentice bell keeper, has to bring back five
chimes from five lands, and find out why somebody wanted the world to be quiet.

This repository holds two versions:

- **[`v2/`](v2)** is the current game, with a new look, new sound and more to do. The rest of this page is about it.
- **[`v1/`](v1)** is the first version, kept as it was. It has [its own page](v1/README.md).

| | |
|---|---|
| ![Title](v2/docs/title.png) | ![Opening](v2/docs/opening.png) |
| ![Talking to Luna](v2/docs/talk.png) | ![Fishing](v2/docs/fishing.png) |
| ![Crystal Hollow](v2/docs/hollow.png) | ![Silent Shrine](v2/docs/shrine.png) |

## Build and run

You need `g++` and `make`. Nothing else has to be installed to build it.

| | Windows (MinGW-w64, for example [WinLibs](https://winlibs.com)) | Linux |
|---|---|---|
| Play V2 | `mingw32-make run` | `make run` |
| Build V1 | `mingw32-make v1` | `make v1` |
| Test V2 | `mingw32-make test` | `make test` |

Each version keeps its own save file.

## Controls

The game teaches these one at a time, and lists them under **Controls** in the title and pause menus.

| Action | Keys |
|---|---|
| Move | WASD or arrow keys |
| Swing the bell (three in a row for a strong hit) | J or Z |
| Dash (nothing hurts you, crosses gaps) | K, X or Space |
| Talk, read, open, fish, pet kittens | E or Enter |
| Bubble (from the first chime on) | L or C |
| Bell Bomb (from the second chime on) | I or V |
| Star Dash (from the third chime on) | dash into ice or monsters |
| Moon Spin (from the fourth chime on) | hold J, then let go |
| Start a room again | R |
| Pause: journal, charms, fish book, volume | Esc or P |
| Fullscreen | F11 |

## What is new in V2

**Look.** V1 used smooth gradients, soft glows and round pastel panels. V2 is pixel art: 640x360 real pixels, one palette
of 53 colours whose shadows lean blue and lights lean yellow, hard edges, dark outlines and light in steps.
Trees and grass sway, water moves, clouds pass over the ground, and every area has its own ground texture.

**Animation.** Characters breathe, blink and lean into a run. Hair and tail follow with a delay. A swing has a wind-up,
a strike and a follow-through. Portraits blink and move their mouths while they talk.

**Hits.** Swings leave a crescent, hits throw sparks and streaks, the game stops for a few frames and the camera is
pushed in the direction of the blow. Monsters leave in a puff of smoke.

**Sound.** The synthesizer is new: plucked strings, music box, flute, bells, marimba and strings, with reverb and a limiter.
Effects have layers and vary a little each time. Steps sound different on grass, sand, stone and wood, and every area has its
own background sound. Drums fade in when monsters are near, and each chime adds an instrument to the village song.

**More to do.**

- An opening in five moving pictures
- Lessons that are ticked off by doing them, and an arrow that shows the way
- Requests from the villagers, tracked in a journal
- Eight charms to earn, two to wear at a time
- Fishing, with twelve kinds of fish to find
- Tall grass to cut, hit streaks that pay out, and rescued kittens that move into the village

The 39 rooms, the bosses and the story are the same as in V1.

## How it is made

There are no image, sound or font files that the game uses, and it links to no third-party code.

| File in `v2/src` | What it does |
|---|---|
| `gfx.h` | Fills and strokes curves |
| `screen.h` | Turns drawings into pixel sprites with the palette; light, text and effects |
| `font.h` | The letters, drawn as text |
| `art.h`, `props.h`, `scenery.h` | Characters, monsters, objects, large pictures |
| `terrain.h` | Paints the ground of a room from its map |
| `draw.h` | Puts a frame together: world, menus, opening, credits |
| `game.h`, `world.h` | Rules; maps, story, requests, fish |
| `audio.h` | Synthesizer, nine songs, sound effects |
| `platform.h` | Window, keys and sound output |
| `bot.h` | A bot that plays the game |

"No libraries" needs one honest note. A program has to ask the operating system for a window. On Windows the game calls
the system's own `user32`, `gdi32` and `winmm`. On Linux it speaks the X11 protocol over a socket, so it does not even need
the X11 library. On a Wayland desktop it uses XWayland. For sound on Linux it sends samples to `pacat`, `pw-cat` or `aplay`,
whichever is there; without one, it runs silently.

## Tests

`make test` checks the maps, catches every kind of fish, hands in every request, saves and loads, and then lets the bot play
from start to ending by pressing the same keys a player has.

## Stats

| | V1 | V2 |
|---|---|---|
| Time to build | 46 min 22 s | about 33 min |
| Lines of C++ | 5,044 | 6,030 |
| Full playthrough by the bot | about 40 min of game time | 34 to 38 min, without the side activities |
| Libraries beyond C++ and the operating system | 0 | 0 |
| Downloaded assets | 0 | 0 |

Both were written by Claude Opus 5.6 in Claude Code, from a short list of rules and feedback on V1.

## Problems along the way

- **Colours turned to mud under light.** Snapping lit colours back to the palette made paths pink and grey. Now the sprites
  use the palette and the light only tints them, in steps.
- **A loud hiss that no error reported.** Measuring the songs showed that the hi-hat filter was unstable and drowned
  out the music. It now runs twice per sample.
- **Monsters hiding in corners.** In closed rooms one could stay out of sight for minutes. Now they come to you.
- **What has not been checked.** The sound was measured but not judged by ear. Fullscreen on Linux has not been confirmed.
  Problems from the first version are listed on [its page](v1/README.md).
