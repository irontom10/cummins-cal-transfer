# Historical WinAPI executable size measurements

The Windows build now uses a single native x86 MSVC target with the static CRT, built by `build.bat`. The previous alternate targets have been retired. These measurements are historical, not guarantees for the current revision.

## Measured binaries (Windows x86 Release, core identical to master)

| Build | Exact EXE size | KiB | Compared with baseline |
| --- | ---: | ---: | ---: |
| Original WinAPI executable | 338,944 bytes | 331.0 | Baseline |
| Compact standalone /MT, reduced icon resource | **242,688 bytes** | **237.0** | **-28.4%** |
| Runtime-linked /MD, reduced icon resource | **99,840 bytes** | **97.5** | **-70.5%** |
| Standalone /MT, no icon | **210,944 bytes** | **206.0** | **-37.8%** |
| Runtime-linked /MD, no icon | **70,656 bytes** | **69.0** | **-79.2%** |
| Experimental Clang/LLVM /MD, no icon | **66,048 bytes** | **64.5** | **-80.5%** |

Measured from GitHub Actions artifacts:
- Original: https://github.com/irontom10/cummins-cal-transfer/actions/runs/38205690636
- Historical standalone /MT (icon): https://github.com/irontom10/cummins-cal-transfer/actions/runs/38209013714
- Historical tiny /MD (icon): https://github.com/irontom10/cummins-cal-transfer/actions/runs/38209013845
- Historical no-icon MSVC and LLVM variants: https://github.com/irontom10/cummins-cal-transfer/actions/runs/38209013956

These figures are uncompressed PE32 executable sizes, not ZIP archive sizes. The measurements shown here were retested after reverting all src/core/ changes; the earlier, slightly smaller results with modified export headers are intentionally excluded.

