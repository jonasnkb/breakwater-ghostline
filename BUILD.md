# Build Breakwater Ghostline 1.2

Use GNU Make and Python 3.9 or newer from the repository root. The data step uses only the Python standard library. The Brick build uses Zig 0.14.1. The desktop executable uses macOS, the Xcode command line tools and SDL3.

## Game data

The repository contains the engine, game logic, build tools and the data index in `data/assets.h`. The [asset terms](ASSETS.md) cover the game data. The maps, textures, models, glyphs and music come prebuilt in the [v1.2.0 Brick ZIP](https://github.com/jonasnkb/breakwater-ghostline/releases/download/v1.2.0/Breakwater-Ghostline-Brick.zip). The original art pipeline is outside this build.

`make brick` and `make mac` fetch the ZIP automatically on first use. To prepare an offline build with an existing download, run

```sh
make data ARCHIVE=/path/to/Breakwater-Ghostline-Brick.zip
```

If the download fails with a certificate error, download the ZIP in your browser and run the offline command above. On macOS, the latest build script uses the system certificate bundle when Python has an empty trust store and no custom certificate paths.

`tools/prepare.py` reads 135,414,032 bytes at offset 79,760 in the release core without executing it. It verifies the SHA-256 digest below before replacing `build/assets.bin`. Later builds verify the cached file locally. Use the linked release for this step because other builds may place the data at a different offset.

```text
4c5b7b9a07d7f4ac1f92eaf58cdb83d08b146cc35ef269dd3034b9ad2548bcde
```

## TrimUI Brick

```sh
make brick
```

Set `ZIG=/path/to/zig` on the make command line if needed. The output is `build/Ports/Ghostline/`. Copy only this folder to `Ports/` on the card. Back up any existing saves first.

The target is AArch64 Linux with glibc 2.28 and Cortex-A53. The linker resolves OpenGL ES names against a generated library in `build/link-only/`. Never install that library. The Brick supplies the real `libGLESv2.so.2` at runtime. To use your own AArch64 development library with that SONAME, run `make -B brick GLES_DIR=/path/to/lib` where the directory contains `libGLESv2.so`.

## macOS

```sh
brew install sdl3
make mac SDL3_PREFIX="$(brew --prefix sdl3)"
./build/Ghostline
```

The executable uses the local SDL3 installation. The default prefix is `/opt/homebrew/opt/sdl3`. Use the same `SDL3_PREFIX` override for `make mac-test` if needed.

## Local checks on macOS

- `make mac-test` runs 240 scripted steps with offscreen graphics and dummy SDL audio.
- `make test` exercises save handling and 36 simulated matches under AddressSanitizer and UndefinedBehaviorSanitizer. Set `ROUNDS=4` for a short run.
- `make graphics-test` samples offscreen views while changing maps, tests reduced texture uploads and follows a Night Watch match.
- `make night-test` runs four longer simulation, weather, HUD and stereo checks.

These checks run on the host. Measure handheld frame rate on the Brick itself.
