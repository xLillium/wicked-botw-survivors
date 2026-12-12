# Build WILDSONG

[Download the Windows build](https://github.com/xLillium/wicked-botw-survivors/releases/latest) · [Player guide](PLAY.md) · [Test report](QA.md) · [Capture guide](CAPTURE.md)

A normal checkout includes the converted assets, HLSL, reference data and all test sources. Only the desktop target links Wicked Engine. Node.js and the original game checkout are optional tools for regenerating data.

## Test the core

Use a C++17 compiler and CMake 3.20 or newer. From the repository root, run these commands in order.

```sh
cmake -S . -B out/core -DWILDSONG_DESKTOP=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build out/core --config Release --parallel 2
ctest --test-dir out/core -C Release --output-on-failure
```

This runs Simulation, Audio, Session, Parity, Replay and Animation. The core tests use the CPU. The audio tests synthesize samples in memory, so a sound device is optional. The verified compiler for this release is x64 MSVC 14.29.

On Windows, `.\build.bat sim` is the equivalent shortcut for the toolchain below. Its working directory is `build\simulation`.

## Build the Windows game

Use 64-bit Windows, an x64 MSVC toolchain with the C++ desktop workload, a Windows SDK, CMake and Ninja. You also need a **prebuilt x64 Release SDK** from [Wicked Engine at 42f03d3](https://github.com/turanszkij/WickedEngine/tree/42f03d3b89adf2afe6087555b8d96e6399a24dd2). The [engine build instructions](https://github.com/turanszkij/WickedEngine/tree/42f03d3b89adf2afe6087555b8d96e6399a24dd2#readme) cover the upstream setup. An editor-only download lacks the static libraries.

The release was compiled with the Visual Studio 2019 Build Tools, MSVC 14.29, Windows SDK 10.0.19041.0 and CMake 3.20. That SDK used a newer `d3dcommon.h` from [DirectX-Headers](https://github.com/microsoft/DirectX-Headers) ahead of the Windows SDK headers for compatibility with the engine's bundled Agility headers. Keep the game and engine build environments consistent.

Set `WICKED_HOME` to the **parent of the source checkout**. The default is `%USERPROFILE%\tools\WickedEngine`. The scripts expect this layout.

```text
WICKED_HOME/
├── msvc_env.bat                        optional command wrapper
└── source/
    ├── LICENSE.txt
    ├── third_party_software.txt
    ├── WickedEngine/                   headers and engine source
    └── build/
        ├── WickedEngine/
        │   ├── WickedEngine.lib
        │   ├── Jolt.lib
        │   ├── LUA/LUA.lib
        │   ├── Utility/Utility.lib
        │   ├── dxcompiler.dll
        │   └── offlineshadercompiler.exe
        └── Samples/Template_Windows/shaders/hlsl6/
            ├── imagePS.cso
            └── imageVS.cso
```

Open an x64 Developer PowerShell with `cl.exe`, `cmake.exe` and `ninja.exe` available, or supply an `msvc_env.bat` that configures the environment, executes its arguments and propagates the exit code. [WithMSVC.bat](../tools/WithMSVC.bat) uses that helper when present.

```powershell
$env:WICKED_HOME = 'D:\SDKs\WickedEngine'  # Change to your SDK folder
.\build.bat
.\build\Release\Wildsong.exe
```

[PrepareEngine.ps1](../tools/PrepareEngine.ps1) copies the prebuilt DXC DLL and two Wicked image shaders. It checks the Template sample first, then the project cache. If both are missing it calls the SDK's offline compiler in the cache directory with at most six logical processors. [Desktop.cmake](../cmake/Desktop.cmake) links the static libraries, compiles the game's own HLSL through [Wicked's shader compiler](../tools/CompileShader.cpp) and writes an explicit runtime manifest. The batch files run Ninja with two concurrent jobs and run CTest before reporting success.

| Command | Result |
| --- | --- |
| `.\build.bat sim` | Core tests under `build\simulation` |
| `.\build.bat` | Runnable desktop build in `build\Release` |
| `.\build.bat playtest` | Alternate staging folder under `build\Playtest` |
| `.\package.bat` | Build, test and package the Release folder and ZIP in `dist` |

Run one build command at a time. Close the copy in the destination folder before rebuilding it.

## Package and verify

Packaging uses the x64 CRT redistributables under `VCToolsRedistDir` and includes the engine, third-party and math notices. [Package.ps1](../tools/Package.ps1) adds only the manifest files, required runtime DLLs, the guide, notices and a SHA-256 manifest. The ZIP is accompanied by a `.sha256` file.

```powershell
.\package.bat
powershell -NoProfile -ExecutionPolicy Bypass -File tools\VerifyPackage.ps1
```

[VerifyPackage.ps1](../tools/VerifyPackage.ps1) checks the ZIP, launches the extracted executable from a separate working directory, feeds Windows input, runs a timed crowd scene and verifies each file again. It requires a working DX12 GPU. On a machine with no audio endpoint, pass `-WithoutAudioDevice` to skip the muted XAudio2 probe.

For a downloaded copy, put the ZIP and its matching `.sha256` side by side and add `-Archive "D:\Downloads\Wildsong-Windows-x64.zip"` to the verification command. See the [capture guide](CAPTURE.md) for individual scenes, the full journey and film recording.

## Art and attribution

The [original WILDSONG project](https://github.com/xLillium/t3-botw-survivors/tree/6e3c527a66b4e37d93936811ebd09a3c313a3102) provides the combat reference, character art, icons and surface textures. Seven animated models, including Aelion, are stored in the packed rig file. The native game generates its terrain, plants, atmosphere, combat effects and sound.

To rebuild the data, install the original project's dependencies in a sibling checkout, then use a recent Node.js with `node:module` loader registration support. These steps **rewrite tracked files**. The source fixture generator runs the original TypeScript simulation. Review reference changes separately from native game changes.

```powershell
npm ci --prefix tools
node tools/cook.mjs ..\t3-botw-survivors
node tools/Icon.mjs
node tools/Reference.mjs ..\t3-botw-survivors
```

The Windows package includes [Wicked Engine's license](https://github.com/turanszkij/WickedEngine/blob/42f03d3b89adf2afe6087555b8d96e6399a24dd2/LICENSE.txt) and [bundled third-party notices](https://github.com/turanszkij/WickedEngine/blob/42f03d3b89adf2afe6087555b8d96e6399a24dd2/third_party_software.txt). The deterministic trigonometry uses the [V8 adaptation of fdlibm](https://github.com/nodejs/node/blob/v22.14.0/deps/v8/src/base/ieee754.cc). See the [retained notices](../third_party/fdlibm/LICENSE.txt).
