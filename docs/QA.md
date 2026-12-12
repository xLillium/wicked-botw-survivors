# Release validation

**Windows x64 · 12 December 2026 · All six CTest suites passed** in the desktop and standalone core builds. The shipped game was launched from both the portable folder and a freshly extracted archive. [See the captures](GALLERY.md) and [reproduction commands](CAPTURE.md).

A second capture run in an empty folder reproduced **all 15 PNGs and all seven comparison pairs byte for byte** on this system. [Frame hashes](validation/frames.sha256) are relative to the docs directory. Different drivers, GPUs or installed fonts may produce different pixels.

## Playthrough

The packaged DX12 executable rendered a fresh seed-12 journey, driven by movement and draft inputs. It purified all three shrines, cleared both Stalkers and defeated the first Warden at **4:43.45** with 15 HP, level 24, 773 kills and 382 rupees. It continued into Endless Wilds and reached all six evolutions, all 24 Codex discoveries and three Warden kills. At the end it had 2,986 kills, 67 drafts and 24,689 active simulation ticks across 27,373 rendered frames. Hit stops and menu frames explain the difference between those counts.

The camera test projects each actor’s center into a padded screen rectangle. Aelion met the threshold in **27,305 of 27,305** active frames. A boss within 12 metres met its threshold in **2,998 of 3,018** frames. Twenty frames missed that stricter framing margin. The test does not check every limb, projectile or pixel for occlusion. [Tour log](validation/tour.txt) · [19 milestone records](validation/journey.csv)

## Portable package

The ZIP has a top-level Wildsong folder. Its 52 payload files include a manifest-driven set of 38 game shaders, two Wicked image shaders, three converted assets, the game, DXC, three app-local MSVC runtimes, the guide and notices. A separate SHA-256 manifest covers the payload.

The extraction test verifies the archive checksum, launches from a different working directory in a path containing spaces, accented Latin and CJK characters, and checks runtime module paths for the three Visual C++ DLLs. It exercises the Windows input rehearsal and a timed 130-enemy stress scene, opens the resulting PNGs and verifies all payload hashes again. All checks passed and no files were added inside the installation.

| Item | SHA-256 |
| --- | --- |
| Wildsong.exe | `7845dce92f099a7702446874d91982f1edd150f8616fc6537fcfcd5fb6762ff7` |
| Wildsong-Windows-x64.zip | `21ef3e351d5d2581271af50c1c5ac29ea3c25782e83de2e03ca0f1926dbda8e6` |

## Performance

Windows 10 Pro build 19045, Ryzen 7 3800X, 32 GB RAM, GeForce RTX 2080 Ti, NVIDIA driver 617.42. Cinematic quality, 100% render resolution, VSync off. Each run excluded the first 90 frames. All timing runs used the shipped executable, a hidden DX12 window, a swap-chain present each frame and no frame generation. PNG encoding happens after timing. This measures rendering and presentation throughput on one system. Display refresh, background GPU load and different hardware can affect live results.

| Scene | Resolution | Frames | Mean FPS | P95 ms | P99 ms | Mean GPU ms |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| Meadow | 1920 × 1080 | 540 | 509.24 | 2.329 | 2.371 | 1.904 |
| Shrine and Stalker | 1920 × 1080 | 540 | 464.47 | 2.483 | 3.691 | 2.057 |
| Warden | 1920 × 1080 | 540 | 457.50 | 2.470 | 3.389 | 2.108 |
| Hero Studio | 1920 × 1080 | 540 | 418.90 | 2.767 | 3.091 | 2.319 |
| Replenished crowd | 1920 × 1080 | 1,800 | 357.63 | 3.893 | 5.259 | 2.580 |
| Replenished crowd | 2560 × 1440 | 900 | 270.87 | 4.140 | 4.294 | 3.595 |
| Crowd, 165 Hz cap and XAudio2 | 1920 × 1080 | 1,600 | **164.88** | **6.503** | **6.581** | **2.505** |

Uncapped runs feed one fixed interval per rendered frame. The final row uses elapsed real time, the default 165 FPS cap and the XAudio2 mixer with its endpoint muted. The final row averaged **129.8 active enemies**, peaked at 130 enemies and 60 projectiles, and completed 525,120 stereo sample frames on the audio device. The measured 99th-percentile frame was below the 8.33 ms budget for 120 FPS. No physical display latency was measured.

The crowd preset replenishes enemies, gives them extra health and runs six evolutions with an invulnerable hero. It isolates heavy rendering from the natural end of a fight. In horizon views, the cloud pass ray-marches a 3D noise volume. The downward field camera skips the hidden sky. Shadowed light shafts, haze, grass, contact shadows, lighting and postprocessing still run in battle. [Timing logs with GPU pass breakdowns](validation/measurements.txt)

### Reproduce a timing run

```powershell
$game = (Resolve-Path .\dist\Wildsong\Wildsong.exe).Path
Start-Process -FilePath $game -Wait -WindowStyle Hidden -ArgumentList '--scene crowd --width 1920 --height 1080 --quality 2 --benchmark --frames 1800 --capture artifacts\uncapped\end.png'
Start-Process -FilePath $game -Wait -WindowStyle Hidden -ArgumentList '--scene crowd --width 1920 --height 1080 --quality 2 --pace 165 --audio-probe --frames 1600 --capture artifacts\paced\end.png'
Get-Content .\artifacts\paced\last-run.log
```

## C++ tests

| Suite | Verified |
| --- | --- |
| [Simulation](../tests/SimulationTests.cpp) | 55 cases, 1,824 assertions covering progression, combat, collisions, pickups, shrines, enemies, bosses, saves and a fresh clear |
| [Audio](../tests/AudioTests.cpp) | 102 checks covering six arrangements, buffering, reproducible synthesis, silence, dynamics and 2,705 stress events |
| [Session](../tests/SessionTests.cpp) | 191 checks covering menus, settings, progression, repeated victories, unlocks and settlement through Endless |
| [Parity](../tests/ParityTests.cpp) | 192 original-source checkpoints and 4,112 ordered hit events with no differences across all six Relics, levels, evolutions, movement and dash cases |
| [Replay](../tests/ReplayTests.cpp) | 5,500 input windows and 93 cumulative source checkpoints. Identical native digest `67A5F6F7` at 30, 60, 90, 120, 144, 165, 240 and 359 Hz and a jittered cadence |
| [Animation](../tests/AnimationTests.cpp) | 187 checks on the packed art and playback. Seven rigs, 123,327 vertices, 25 tracks and 12 seamless loops |

[CTest output](validation/ctest.txt) · [Source fixture generator](../tools/Reference.mjs) · [Relic cases](../tests/reference.txt) · [Journey trace](../tests/journey.txt)

The reference generator runs the supplied TypeScript combat simulation offline. It compares quantized positions at millimetre precision along with ordered hits, criticals, damage, loot, projectiles and world state. The C++ replay also checks every input window against its 60 Hz native baseline. These fixtures establish agreement on the recorded scenarios. They cannot exhaust every possible seed and input sequence.

## Windows and audio checks

The [input rehearsal](../src/game/Rehearsal.cpp) passed **2,010 checks in 114 DX12 frames** at 1280 × 720, exercising window messages, movement, a dash, pause and focus changes, UI navigation, pointer drags, resizing, option changes and the Studio. Repeating those 114 frames in a 508 × 910 portrait window passed 1,868 checks. A 2560 × 1080 ultrawide run passed 2,010. The [extracted executable’s log](validation/windows-smoke.txt) shows XAudio2 processing 48 kHz stereo. Physical controller, vibration and touchscreen hardware were not exercised. Audio verification used a muted device, signal tests and recorded output.

The edited highlights file has 3,600 decoded game frames, 1920 × 1080 H.264 at 60 FPS and a 60-second 48 kHz stereo AAC track. FFmpeg measured −20.9 LUFS integrated and −2.4 dB true peak. The recording uses in-game frames and sound, with short audio fades at cuts.
