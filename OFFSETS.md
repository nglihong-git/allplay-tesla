# allplay-tesla Compile-Time Offset Description (2026.26.200.11)

The values in this document apply to AMD vehicles, CN builds, and firmware version 2026.26.200.11. The CN version 2026.26.300.12 has the same layout and AppBox offsets, but a different Build ID. Its configuration is in [cmake/2026.26.300.12](cmake/2026.26.300.12/), and you should use `-DALLPLAY_QTCAR_PROFILE=2026.26.300.12` when building. Other firmware versions require finding and modifying these values yourself. For build instructions, see [DEVELOPMENT.md](DEVELOPMENT.md).

A full current build passes **10 numeric offset macros** via CMake `target_compile_definitions`, divided into two groups:
7 UI object layout offsets and 3 AppBox injection offsets. None of these are literal values in the C/C++ source code.

## 1. UI Object Layout (7 items)

Default values source: [`cmake/qtcar.layout`](cmake/qtcar.layout)  
CMake implementation: [`cmake/QtCarLayout.cmake`](cmake/QtCarLayout.cmake)

These macros are passed only to `AllPlayView` (`libAllPlayView.so`) via the `qtcar_layout` INTERFACE target.

| Macro                          | 200.11 Value | Source File                         | Meaning                                                      |
| ------------------------------ | -----------: | ----------------------------------- | ------------------------------------------------------------ |
| `ALLPLAY_VOLUME_TARGET_OFFSET` |       `0x68` | `src/plugin/steering_controls.cpp`  | Offset of the volume target structure within `SteeringWheelControlsManager` |
| `ALLPLAY_VOLUME_SOURCE_OFFSET` |       `0x90` | `src/plugin/steering_controls.cpp`  | Offset of the volume source field                            |
| `ALLPLAY_BUTTON_TOP_OFFSET`    |       `0x98` | `src/plugin/steering_controls.cpp`  | Up button listener offset                                    |
| `ALLPLAY_BUTTON_BOTTOM_OFFSET` |      `0x100` | `src/plugin/steering_controls.cpp`  | Down button listener offset                                  |
| `ALLPLAY_BUTTON_MIDDLE_OFFSET` |      `0x168` | `src/plugin/steering_controls.cpp`  | Middle button listener offset                                |
| `ALLPLAY_BUTTON_VOICE_OFFSET`  |      `0x308` | `src/plugin/steering_controls.cpp`  | Voice button listener offset                                 |
| `ALLPLAY_VIEW_SIZE`            |      `0x968` | `src/plugin/carplay_qtcar.cpp`      | `ExternalInteractiveView` object size; verified by `static_assert` |

The first six offsets are calculated from the starting position of the `SteeringWheelControlsManager` object; `ALLPLAY_VIEW_SIZE` is the full object size.
When loading the plugin, the host library Build ID is also verified (`src/plugin/carplay_build.h`): the three 200.11
GNU Build IDs come from [`cmake/qtcar.buildids`](cmake/qtcar.buildids),
passed at compile time by `QtCarBuildIds.cmake` instead of being hardcoded in C++ source code.

**Value Sources:** These are layout constants for the private 200.11 Qt/C++ ABI, not public headers or
fields in QtCar configuration. The first six `SteeringWheelControlsManager` offsets come from
`libQtCarGUI.so.1.0.0`; `ALLPLAY_VIEW_SIZE` comes from
`libQtCarUIFramework.so.1.0.0`:

- The four button positions come from the `SteeringWheelButtonListener` member embedded inside `SteeringWheelControlsManager`; the source code uses vtables and old/new object type checks to verify address acquisition.
- `0x68` is the offset of the volume target structure in `SteeringWheelControlsManager`; its internal `source` field is located at `0x90`, constrained by `static_assert`.
- The `ExternalInteractiveView` size of `0x968` is checked by the sized deleting destructor of `libQtCarUIFramework.so.1.0.0` (see the comments in `src/plugin/carplay_qtcar.cpp`).

## 2. AppBox Injection Offsets (3 items)

Default values source: [`cmake/qtcar.appbox`](cmake/qtcar.appbox)  
CMake implementation: [`cmake/AppBoxOffsets.cmake`](cmake/AppBoxOffsets.cmake)

These 3 macros are passed to `allplay-rootd` via the `allplay_appbox_offsets` INTERFACE target.
Rootd converts them into command-line arguments passed to `inject/ptrace_call` within `run_ptrace_call()` in `src/rootd/allplay_rootd.c`:

| Macro                         | 200.11 Value | Source/Meaning                                                | ptrace_call Argument |
| ----------------------------- | -----------: | ------------------------------------------------------------- | -------------------- |
| `ALLPLAY_LIBC_DLOPEN_OFFSET`  |    `0x8f720` | `dlopen` symbol address in head unit `libc.so.6`              | `argv[2]`            |
| `ALLPLAY_SCHEDULE_OFFSET`     |     `0x2770` | `allplay_schedule` symbol address exported by `inject/allplay_sched4.so` | `argv[4]`            |
| `ALLPLAY_LIBC_DLERROR_OFFSET` |    `0x8efc0` | `dlerror` symbol address in head unit `libc.so.6`              | `argv[5]`            |

Corresponding files:

- `special/appbox-inject/ptrace_call.c` receives and uses the `dlopen_off`, `symoff`, and `dlerror_off` arguments, and does not contain these numeric literals itself.
- `special/appbox-inject/allplay_sched4.cpp` exports `allplay_schedule()`.
- `src/rootd/allplay_rootd.c` defines the `ALLPLAY_SCHED_SO` path and initiates `ptrace_call`.
- `cmake/VerifyAppBoxSchedule.cmake` runs `nm -D --defined-only` after `allplay_sched4.so` is linked, requiring the symbol address to equal `ALLPLAY_SCHEDULE_OFFSET`, causing the build to fail if they do not match.

**The measured `allplay_schedule` offset for the current build is `0x2770`**. The `0x2810` from older packages/precompiled helpers is incompatible and
must be used together with `allplay_rootd` and `allplay_sched4.so` built from the same compilation.

## 3. Build and Packaging Locations

`scripts/build.sh` clears the `ALLPLAY_*_OFFSET`, `ALLPLAY_VIEW_SIZE`, and `ALLPLAY_QTCAR_*_BUILD_ID` caches upon every configuration.
A full build will reload the configuration from `cmake/qtcar.layout`, `cmake/qtcar.appbox`, and `cmake/qtcar.buildids`.

```sh
export QT4_INCLUDE=/path/to/qt4
./scripts/build.sh
```

Full build artifacts:

```text
build/release/apps/AllPlayView/libAllPlayView.so
build/release/inject/ptrace_call
build/release/inject/allplay_sched4.so
build/release/bin/allplay-rootd
```

To view the current layout or explicitly pass layout values (decimal and hexadecimal are both supported):

```sh
./scripts/build.sh --list-layout
./scripts/build.sh -DALLPLAY_BUTTON_TOP_OFFSET=152 -DALLPLAY_VIEW_SIZE=0x968
```

The repository currently provides the 200.11 layout. If command-line values conflict with configuration files, an error will be thrown during the configuration phase.

`cmake --install` will generate:

```text
apps/AllPlayView/
inject/ptrace_call
inject/allplay_sched4.so
```

## 4. When Modifying Offsets

1. Modify `cmake/qtcar.layout` (7 UI layouts) or `cmake/qtcar.appbox` (3 AppBox offsets).
2. Re-run `scripts/build.sh`.
3. If `allplay_schedule` changes, post-build verification will directly output the actual value and fail; update `cmake/qtcar.appbox` according to the prompt and rebuild `allplay-rootd` and `allplay_sched4.so`.
4. The `-D` parameter can still be used to pass values that match the configuration file; configuration values should be changed in the aforementioned configuration files.

`ALLPLAY_QTCAR_NATIVE`, `ALLPLAY_BUILD_PLUGIN`, and `ALLPLAY_USE_SYSTEM_MEDIA` are compilation switches, not numeric offsets.
Audio/video buffer indices, protocol field positions, and dynamic reading positions for media files are calculated at runtime and do not belong to the aforementioned offsets.

## 5. Build ID (Non-Offset)

The full build also passes 3 40-character hexadecimal GNU Build IDs from [`cmake/qtcar.buildids`](cmake/qtcar.buildids):

| Macro                              | 200.11 Value                               | Corresponding Library          |
| ---------------------------------- | ------------------------------------------ | ------------------------------ |
| `ALLPLAY_QTCAR_GUI_BUILD_ID`       | `c21fcac2164ca9884cc31bef9b8083fc172442c0` | `libQtCarGUI.so.1.0.0`         |
| `ALLPLAY_QTCAR_FRAMEWORK_BUILD_ID` | `53113154a44b964212a9d756792645ac682ded0b` | `libQtCarUIFramework.so.1.0.0` |
| `ALLPLAY_QTCAR_QTCORE_BUILD_ID`    | `118ff227547a3546149b26cb24839423503523a1` | `libQtCore.so.4.8.7`           |

When loading the plugin, `check_build()` reads the actual value from ELF `PT_NOTE` / `NT_GNU_BUILD_ID` and compares it with these three strings;
creation of the view is permitted only if all three match.

### Service Mode Geofence Symbols (For Verification Only)

`VehicleUtils::isServiceModeAllowedOutsideGeofence()` is exported in both 200.11 shared libraries:
the symbol VA in `libQtCarGUI.so.1.0.0` is `0x3cf00d0`, and the symbol VA in `libQtCarVAPI.so.1.0.0` is
`0x73e8d0`. These two are for verification purposes only; the plugin looks up binding slots in `DT_JMPREL` by their full C++ symbol names and does not hardcode addresses or function entry bytes as compile-time offsets. The JUMP_SLOT slot VA for the 200.11 GUI is `0x533d3e8`; for 2026.2.11, the
symbol VA is `0x38aef40` / `0x629fc0` and the slot VA is `0x48efd28`. VAPI has no relocation entries calling this symbol.
Additionally, several executables statically carry copies with the same name, but there are currently no call sites. For implementation and switch explanations, see
[DEVELOPMENT.md](DEVELOPMENT.md).

## 6. AI Agent Guide

For instructions on how to independently extract fingerprints, compile, package, and deploy after obtaining a head unit root shell, see
[AI_AGENT_GUIDE.md](AI_AGENT_GUIDE.md).