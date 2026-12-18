# Auto GCAS for the F-14 in X-Plane 12

A jet is diving at the ground and the pilot doesn't react. This program notices,
takes the stick, rolls the wings level, pulls up, and gives the jet back.

It is a small, simplified version of the Automatic Ground Collision Avoidance
System (Auto GCAS) used on the F-16, written in C and flown on X-Plane's F-14.

[![The F-14 dives at the ground, GCAS takes over and pulls it up](demo.webp)](demo.mp4)

In this demo ([video](demo.mp4)), a script plays the pilot and puts the jet into a
steep dive, GCAS takes over at 568 m, and the lowest point is 178 m.

## How it works

About 25 times per second, GCAS asks one question:

> If I recovered right now, how much height would I lose?

`height_lost()` in `gcas.c` answers it by simulating the recovery ahead of time:

1. **Roll** the wings level. The nose keeps dropping while the jet is tilted.
2. **Wait** half a second, because the pull doesn't work instantly.
3. **Pull up** until the jet is level. A slow jet can't pull as hard as a fast one.

If less than 100 m would be left, GCAS takes over. Once the jet climbs at 5°,
the pilot gets it back.

If the data makes no sense (impossible values or NaN), GCAS does nothing and
releases the stick.

## Results

**Simulator:** 500 random dives with the same speeds, angles and tilts, flown by
three versions. Each dive starts 150-1000 m above the height that version says it needs:

| Version | Saved |
|---|---|
| First version (guessed roll speed) | 191 / 500 |
| + measured roll speed, nose drop while tilted | 496 / 500 |
| + pull delay | **500 / 500**, lowest 96 m |

The simulated jet rolls and pulls differently from what GCAS assumes, but its
numbers are my estimates from X-Plane flight logs.

**X-Plane 12:** eight scripted dives, all saved:

| Dive | Speed at takeover | Lowest point |
|---|---|---|
| Slow, wings level | 158 m/s | 86 m |
| Slow, tilted 49° | 155 m/s | 147 m |
| Medium, wings level | 224 m/s | 186 m |
| Medium, tilted 60° | 221 m/s | 223 m |
| Medium, almost upside down | 219 m/s | 380 m |
| Fast, wings level | 339 m/s | 89 m |
| Fast, steep | 315 m/s | 207 m |
| Fast, almost upside down | 321 m/s | 403 m |

An earlier version crashed in the same fast, wings-level dive, because it guessed
the stick position from the speed. Now it measures the g and corrects the stick.

## A crash and what it taught me

In one test, GCAS took over at 381 m with the jet tilted 111°, and it still crashed.

The flight log showed why. GCAS assumed the jet rolls at 100° per second, but it
was much slower and needed 2 seconds to level its wings. Meanwhile the dive got
steeper, from 38° to 46°. GCAS had planned to lose 289 m, and 381 m wasn't enough.

I measured the real roll speed and added the nose drop to the prediction. For the
same dive, GCAS now plans for 448 m, so it acts much earlier.

## Known limits

- The ground is treated as flat: it can't see a mountain ahead.
- It can't reliably recover from a stall or a spin.
- It has no landing mode, so it takes over on every landing.
- It takes over earlier than needed when the jet is almost upside down.
- It aims for 5 g, but the pull can briefly reach almost 8 g.
- The numbers are tuned for X-Plane's F-14, not a real aircraft.

## Try it

Simulator only (Linux, gcc):

    gcc -Wall sim.c gcas.c -o sim -lm && ./sim

With X-Plane 12 running and the F-14 in the air:

    gcc -Wall fly.c gcas.c xplane.c -o fly -lm && ./fly

`fly` sets full throttle when it starts. Press Ctrl+C to stop it and get the stick back.

## Files

| File | What it does |
|---|---|
| `gcas.c` | The GCAS prediction and data checks |
| `fly.c` | Connects GCAS to X-Plane: when to take over and how to move the stick |
| `sim.c` | 500 automatic test dives |
| `xplane.c` | Network connection to X-Plane |

## AI usage

I used AI (Claude) to create the X-Plane connection (`xplane.c`) and to help
calculate values from the X-Plane flight logs for my simulator.
