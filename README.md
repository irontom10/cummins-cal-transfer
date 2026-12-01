# Calibration Transfer

Independent, GPL-2.0-only Cummins ECM calibration transfer utility for Windows and Android. Uses a shared ISO C89 core over J1939/RP1210.

## Downloads

| Platform | Latest build |
| --- | --- |
| Windows x86 | [EXE](builds/latest/CalibrationTransfer-win-x86.exe) |
| Android | [APK](builds/latest/CalibrationTransfer-android.apk) |

[SHA-256 checksums](builds/latest/) · [Versioned releases](https://github.com/irontom10/cummins-cal-transfer/releases)

Windows requires a 32-bit RP1210 vendor DLL. The native application uses the static Microsoft CRT.

## Features

- Read calibration data into `.xcal` files.
- CLIP, ECH/ECHO and legacy ENI / ELITE II (CM550/CM554) readback.
- Validated upload on supported controllers; ECH/ECHO and legacy programming are intentionally blocked.
- RP1210 adapter discovery, automatic bitrate detection and CRC validation.
- Persistent TOML settings shared across frontends.

**Status:** Active development. A valid CRC does not establish ECM compatibility. Programming can render an ECM unusable; use the correct calibration, stable power and a reliable connection. Hardware bench validation is still required.

## Build

```sh
git clone --recurse-submodules https://github.com/irontom10/cummins-cal-transfer.git
cd cummins-cal-transfer
```

Existing clones: `git submodule update --init --recursive`.

| Command | Target |
| --- | --- |
| `build.bat` | Native WinAPI x86 (static CRT) |
| `./build-android.sh` or `build-android.bat` | Android APK |

Windows builds require x86 MSVC tools and the Windows SDK. See the [Android build guide](src/android/README.md).

## Configuration

Windows: `%USERPROFILE%\.config\CalibrationTransfer\config.toml`  
Android: app-private `files/config.toml`.

Set `adapter.baud = 0` for automatic bitrate detection. Unsupported auto mode fails rather than silently choosing a fixed bitrate.

CRC utility: `build\tools\crc_call.exe check mycal.xcal` or `set mycal.xcal`.

## Source and documentation

- [errs-lib/](https://github.com/irontom10/errs-lib) — pinned shared C89 utilities.
- [src/core/](src/core/) — calibration protocols and transport interfaces.
- [src/windows/](src/windows/) and [src/android/](src/android/) — platform backends and frontends.
- [Upload validation](docs/upload-validation.md) — 2,287 reference requests matched byte-for-byte.
- [Memory descriptors](docs/memory-descriptor-validation.md) · [ECH/ECHO](docs/ech-echo.md) · [CM2450E Secure CLIP](docs/cm2450e-secure-clip.md) · [Experimental CM2450A/BKK](docs/experimental-cm2450a-bkk.md).

GitHub Actions builds Windows x86 and Android on normal pushes and pull requests. Version tags publish release assets. Both publication paths require the IKOS core analysis to pass.

### Static analysis

Run `bash scripts/ikos-core.sh` with IKOS 3.5 and LLVM/Clang 14 installed. The script links all shared core C sources and the production `errs-lib` utilities as LLVM bitcode, then analyzes the exported core functions as independent entry points. Reports are written to `build/ikos/` and retained as GitHub Actions artifacts, including on failure.

A failed analysis, missing/empty summary, or definite unsafe check blocks publication. Warnings are retained for review but are not currently a blocking condition. Unconstrained function arguments, external calls and the Linux analysis ABI can limit precision; this is not proof of correctness for the Windows or Android frontends, vendor adapters, or hardware.

## License

[GPL-2.0-only](LICENSE). Independent project; not affiliated with or endorsed by Cummins Inc.
