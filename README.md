<p align="center">
  <a href="https://github.com/xLillium/wicked-botw-survivors/releases/latest"><img src="docs/media/cover.jpg" width="100%" alt="WILDSONG: Echoes of the Ruins — Aelion above the meadow at sunset"></a>
</p>

<p align="center">
  <strong>Four and a half minutes until the Ancient Warden arrives. What will you build?</strong>
</p>

<p align="center">
  <a href="https://github.com/xLillium/wicked-botw-survivors/releases/latest/download/Wildsong-Windows-x64.zip"><img src="docs/media/download.svg" width="289" height="62" alt="Download WILDSONG for Windows x64, portable ZIP"></a>
  &nbsp;
  <a href="https://github.com/xLillium/wicked-botw-survivors/releases/latest/download/Wildsong-Highlights.mp4"><img src="docs/media/film.svg" width="237" height="62" alt="Download the 60-second gameplay film, 1080p60 MP4"></a>
</p>

<p align="center">
  <a href="docs/PLAY.md">Player guide</a> &nbsp;·&nbsp;
  <a href="docs/GALLERY.md">Visual tour</a> &nbsp;·&nbsp;
  <a href="https://github.com/xLillium/wicked-botw-survivors/releases/latest">Release notes</a> &nbsp;·&nbsp;
  <a href="docs/BUILD.md">Build from source</a> &nbsp;·&nbsp;
  <a href="docs/QA.md">Benchmarks</a>
</p>

**WILDSONG: Echoes of the Ruins** is a single-player survival roguelite built in C++17 with [Wicked Engine](https://github.com/turanszkij/WickedEngine) and DirectX 12. Aelion attacks automatically. You decide when to cut through the crowd, when to stand your ground at a shrine, and which Relics to carry into the crimson dusk.

<p align="center">
  <a href="https://github.com/xLillium/wicked-botw-survivors/releases/latest/download/Wildsong-Highlights.mp4">
    <picture>
      <source media="(prefers-reduced-motion: reduce)" srcset="docs/media/shrine.jpg">
      <img width="100%" src="docs/media/journey.webp" alt="Four gameplay clips from the native build. A meadow fight, the Stalker's laser crossing a shrine, six evolved Relics and the Warden's fire ring.">
    </picture>
  </a>
  <br>
  <sub>Captured in DirectX 12 &nbsp;·&nbsp; <a href="https://github.com/xLillium/wicked-botw-survivors/releases/latest/download/Wildsong-Highlights.mp4">Full film with game audio</a> (261 MiB) &nbsp;·&nbsp; <a href="docs/screenshots">Full-resolution stills</a></sub>
</p>

## Your first journey

[Download the portable game](https://github.com/xLillium/wicked-botw-survivors/releases/latest/download/Wildsong-Windows-x64.zip) (18.6 MiB), extract the whole **Wildsong** folder, and open **Wildsong.exe**. Press **Space** to begin. The game runs offline on 64-bit Windows 10 or 11 with a DirectX 12 GPU. The [release page](https://github.com/xLillium/wicked-botw-survivors/releases/latest) includes checksums for the unsigned build.

| Move | Wind-Dash | Choose a card | Pause | Fullscreen | Save a photo |
| :---: | :---: | :---: | :---: | :---: | :---: |
| WASD · ZQSD · arrows | Space · Shift | 1 · 2 · 3 | Esc | F11 | F10 |

**Follow the turquoise diamond.** Collect Spirit Shards to level up on the way. Hold the shrine for 3.5 seconds to earn another choice. When the Stalker draws a red line across the circle, dash across the beam. A broken clay pot can leave a heart or a magnet.

**Build around a favorite move.** At level five, Gale Blade turns your dash into a cutting attack. Take Hylian Whetstone and look for **Tempest Sever** in a later draft. Now every swing covers a full circle, and every third swing sends four crescents back through the crowd.

<details>
<summary><strong>All six evolution recipes</strong> · Requires a level-five Relic and its paired blessing</summary>

| Relic | Blessing | Evolution | What changes |
| --- | --- | --- | --- |
| Gale Blade | Hylian Whetstone | Tempest Sever | Spin on every swing and leave gusts on critical hits. |
| Rune Boomerang | Swiftleaf Feather | Astral Chakram | Dash to recall twin spiraling blades through the pack. |
| Spirit Orbs | Echo Prism | Sanctuary Ring | Five spirits turn intercepted shots into seeking beams. |
| Ember Bombs | Chrono Amber | Calamity Meteor | Freeze a cluster, then shatter it with a meteor. |
| Skyfall Arrows | Magnet Stone | Divine Barrage | Pull enemies into a rune before twelve arrows fall. |
| Gale Pulse | Hearty Truffle | Zephyr Dominion | Gain a shield with every pulse. More health strengthens the pulse. |

[Explore every milestone in the source](src/sim/Progress.cpp)

</details>

**Survive the Warden.** At **4:30**, leave yourself room to dodge the slam. Win and you can keep your build in **Endless Wilds**. Between journeys, spend rupees on six permanent upgrades at the Shrine of Blessings. You can refund every rank.

[Controller and touch controls, accessibility options and save locations →](docs/PLAY.md)

## From the meadow to the ruins

| [Meadow Awakening](docs/screenshots/meadow-awakening.png) | [The Ancient Warden](docs/screenshots/ancient-warden.png) |
| :---: | :---: |
| [![Aelion's first wind crescent sweeping across the meadow](docs/media/meadow.jpg)](docs/screenshots/meadow-awakening.png) | [![The Warden's ring of fire closing around the plaza](docs/media/warden.jpg)](docs/screenshots/ancient-warden.png) |
| [**A choice of three**](docs/screenshots/relic-choice.png) | [**Aelion Hero Studio**](docs/screenshots/hero-studio.png) |
| [![Spirit Orbs, Rune Boomerang and Gale Pulse offered in a draft](docs/media/draft.jpg)](docs/screenshots/relic-choice.png) | [![Aelion against the mountains with the Studio camera controls open](docs/media/studio.jpg)](docs/screenshots/hero-studio.png) |

Open **Hero Studio** from the title screen to explore seven lenses and thirteen motions. Drag to orbit, scroll to zoom, hold a pose with **Space**, then press **F10** for a clean PNG. Photos land in `%LOCALAPPDATA%\Wildsong\Photos`.

[Compare seven scenes with the original game](docs/GALLERY.md) · [Download the press kit](https://github.com/xLillium/wicked-botw-survivors/releases/latest/download/Wildsong-Press-Kit.zip) · [Media guide](docs/PRESS.md)

## Inside the native port

The [original WILDSONG](https://github.com/xLillium/t3-botw-survivors) supplies the combat reference and character art. The native game rebuilds the simulation, rendering, interface and sound for Windows. The converted art and test fixtures are included in this repository.

| Start here | What to look for |
| --- | --- |
| [Simulation](src/sim/Simulation.cpp) · [Replay](tests/ReplayTests.cpp) | A seeded world advances at 60 Hz. The same journey finishes with digest `67A5F6F7` at eight frame rates from 30 to 359 Hz and with irregular frame times. |
| [Renderer](src/render/Painter.cpp) · [HLSL](shaders) | Two shadow cascades, volumetric clouds in horizon views, wind and contact in the grass, GPU particles, ambient occlusion, temporal antialiasing and selective bloom. Lighting is HDR internally with SDR output. |
| [Audio](src/audio/Music.cpp) · [XAudio2](src/audio/Output.cpp) | Six arrangements and synthesized effects stream at 48 kHz. The score follows the encounter, from the first steps in the meadow to the victory cue. |
| [Session](src/game/Session.cpp) · [Profile](src/sim/Profile.cpp) | Drafts, the Codex, run records and upgrades share the session. A checksum and backup protect the last good save. |

**Measured on a Ryzen 7 3800X and RTX 2080 Ti** at 1080p Cinematic with a 165 FPS cap. A synthetic fight with up to 130 enemies, all six evolutions and XAudio2 running averaged **164.88 FPS**. The 99th-percentile frame took **6.58 ms**. [Hardware, test conditions, uncapped results and logs](docs/QA.md)

### Build and verify

To run the six C++ suites with CMake 3.20+ and a C++17 compiler, use the commands below. The simulation tests run independently of Wicked Engine and the GPU.

```sh
cmake -S . -B out/core -DWILDSONG_DESKTOP=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build out/core --config Release --parallel 2
ctest --test-dir out/core -C Release --output-on-failure
```

For the Windows game, follow the [prebuilt Wicked Engine setup](docs/BUILD.md), then run `.\build.bat`. The [capture guide](docs/CAPTURE.md) covers scripted scenes, the input-driven playthrough, video recording and the Windows input rehearsal.

[Validation report](docs/QA.md) · [Art sources and third-party notices](docs/BUILD.md#art-and-attribution)
