# Reproduce the Release captures

Run from the repository root in PowerShell after packaging. These commands start the real Windows executable. It creates a hidden DirectX 12 window and writes the resolved, composited frame to PNG. Scripted modes use their own session and do not read or overwrite the player's save. Use a separate output directory per concurrent run to avoid mixing logs.

```powershell
$game = (Resolve-Path .\dist\Wildsong\Wildsong.exe).Path
Start-Process -FilePath $game -WindowStyle Hidden -Wait -ArgumentList '--scene warden --width 1920 --height 1080 --frames 24 --capture artifacts\warden.png'
Get-Content .\artifacts\last-run.log
```

The PNG path resolves from the launch directory. A capture creates missing parent folders. The engine resolves all assets relative to its executable. The last two logs are `last-run.log` and `wicked.log` beside the capture. Use the process exit code and the clean shutdown entry to detect failures.

## Gallery and comparisons

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tools\Capture.ps1
powershell -NoProfile -ExecutionPolicy Bypass -File tools\Compare.ps1 -Source ..\t3-botw-survivors
```

The first command produces 15 native PNGs in [screenshots](screenshots). The portrait check always uses 720 × 1280. Add `-KeyScenesOnly` for the six principal scenes. The second uses FFmpeg to assemble [the pairs](GALLERY.md) against the original JPGs. The game itself has no FFmpeg dependency.

| Switch | Behavior |
| --- | --- |
| `--scene title`, `studio` | Live menu or character viewer |
| `--scene intro`, `journey` | Fresh starting world or full input-driven playthrough |
| `--scene meadow`, `shrine`, `swarm`, `warden`, `endless` | Reproducible encounter setups at 0:18, 1:53, 3:04, 4:35 and 5:17. They advance through normal simulation systems. |
| `--scene crowd` | Artificial 130-enemy stress test, all evolutions, replenished foes and invulnerability |
| `--scene blessings`, `codex`, `options`, `guide`, `pause`, `draft` | Menus and in-run panels |
| `--scene victory`, `defeat` | Staged results for layout tests |
| `--scene summary`, `journal` | Actual seed-12 victory and Journey Record generated from a fresh run |
| `--width 1920 --height 1080` | Set physical render dimensions. Defaults to 1600 × 900. |
| `--quality 0`, `1`, `2` | Light, Balanced or Cinematic |
| `--frames 24` | Count frames from setup, including animation and history warmup, at a fixed 60 Hz unless using paced timing |
| `--clean` | Hide the interface |
| `--lens 0..6 --clip 0..12` | Zero-based Studio lens and motion. The in-game UI numbers them from one. |
| `--yaw 0 --tilt 0 --zoom 1` | Orbit offsets in radians and distance multiplier |
| `--seek 6619 --frames 50` | For journey captures, replay inputs on CPU, then render 50 frames up to the first Stalker lock |
| `--dwell 60` | Hold each draft for 60 more display frames before choosing |
| `--continue` | Accept Endless Wilds after winning |
| `--audio-probe` | Exercise the XAudio2 device with muted output |

## Full journey and input rehearsal

```powershell
Start-Process -FilePath $game -Wait -WindowStyle Hidden -ArgumentList '--tour artifacts\journey --width 1280'
Start-Process -FilePath $game -Wait -WindowStyle Hidden -ArgumentList '--smoke --audio-probe --width 1280 --height 720 --capture artifacts\input\last.png'
```

The tour uses a 16:9 frame, captures 19 milestones, records the run in CSV and checks the end state and camera coverage. The rehearsal sends keyboard, pointer, focus and resizing messages through the game’s own window. It reports a failing action and frame on any missed check. See [the report](QA.md) for the recorded results and benchmark method.

## Film and audio

The game can route raw RGBA frames into a pipe and write 800 stereo samples per video frame from its own mixer. The recording wrapper starts a single FFmpeg process for video encoding with three worker threads. A second step combines the tracks.

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tools\Record.ps1 -Executable $game -Destination artifacts\fight.mp4 -Scene journey -Seek 6500 -Skip 25 -Frames 300 -Dwell 45
powershell -NoProfile -ExecutionPolicy Bypass -File tools\Showreel.ps1
```

Use MKV to retain PCM audio or MP4 for AAC audio. The reel is a minute-long edit combining staged fights, camera presets and sections of the automated journey. Its soundtrack comes from the same scenes. The script can reuse existing source clips with `-Reuse`. Omit that switch after changing game code or timings.
