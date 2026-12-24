# Mochi and the Moon Bell

![Title screen](docs/title.png)

A small action adventure about cat girls, in C++17 with no libraries.

The Moon Bell of Bellflower Village has gone silent. Mochi, its apprentice bell keeper, has to bring back five
chimes from five lands, and find out why somebody wanted the world to be quiet.

There are 39 rooms, five bosses, ten lost kittens to find, a shop, a dojo with optional trials, an ending and credits.

| | |
|---|---|
| ![Talking to Luna](docs/talk.png) | ![Petal Woods boss](docs/woods.png) |
| ![Crystal cave](docs/hollow.png) | ![Snowy peak](docs/peak.png) |

## Build and run

You need `g++` and `make`. Nothing else has to be installed to build it.

**Windows** (MinGW-w64, for example [WinLibs](https://winlibs.com)):

```
mingw32-make run
```

**Linux**:

```
make run
```

`make test` checks every map and then lets a bot play the whole game.

## Controls

| Action | Keys |
|---|---|
| Move | WASD or arrow keys |
| Swing the bell | J or Z |
| Dash (also crosses gaps) | K, X or Space |
| Bubble (from the first chime on) | L or C |
| Bomb (from the second chime on) | I or V |
| Big spin (from the fourth chime on) | hold J |
| Talk, read, open | E or Enter |
| Start a room again | R |
| Pause | Esc or P |
| Fullscreen | F11 |

The game saves by itself when you change rooms. Losing all hearts means a nap and another try at the same room.

## How it is made

There are no image, sound or font files in this repository that the game uses, and it links to no third-party code.
Everything is built by the program when it starts:

- **Art**: a small vector renderer (`gfx.h`) fills curves with gradients, outlines and blur. The characters, trees,
  bosses and menus are drawn with it in `art.h`, `props.h` and `terrain.h`. The lettering is a stroke font made for the game.
- **Screen**: sprites, lamps and text are drawn in software to a 1280x720 image (`screen.h`, `draw.h`).
- **Music and sounds**: a synthesizer and nine songs written as notes (`audio.h`).
- **Game**: rules in `game.h`, maps and story text in `world.h`.
- **Window, keys and sound output**: `platform.h`.

"No libraries" needs one honest note. A program has to ask the operating system for a window. On Windows the game calls
the system's own `user32`, `gdi32` and `winmm`. On Linux it speaks the X11 protocol over a socket, so it does not
even need the X11 library. On a Wayland desktop it uses XWayland, which most distributions include.

For sound on Linux the game sends its samples to whichever standard player is present: `pacat`, `pw-cat` or `aplay`.
If there is none, the game runs without sound.

## The bot

`src/bot.h` plays the game by pressing the same keys a player has. It solves the block puzzles, fights the bosses
and reaches the credits, which shows that the game can be finished.

```
mochi --bot              play everything, print progress
mochi --bot --seed 3     same, with different luck
```

It needs about 40 minutes of game time (39.8 to 43.2 in the runs so far).
