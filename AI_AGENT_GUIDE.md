# allplay-tesla AI agent guide

This document is intended for AI agents that have already obtained the target head unit root shell and need to generate/verify the allplay-tesla release package on that firmware.  
This document only describes **Extract Fingerprint → Compile → Package → Deploy → Acceptance**. For offset definitions and general instructions, see [OFFSETS.md](OFFSETS.md).

**Do not guess values based on version numbers, and do not apply 200.11 values to other firmwares.** First confirm the actually running files, then extract,
write to the corresponding configuration, and rebuild for verification. The `readelf`, `nm`, and `objdump` commands below are executed on the build/analysis machine.
The 200.11 rootfs does not have `readelf`, `objdump`, `nm`, `file`, or `python*`; it has `od`, `hexdump`,
`xxd`, and `awk`. When you only have the head unit shell, first use `cat`/`dd`/`base64` or existing transmission channels to copy the target library as-is to the analysis machine; do not use `strings` or guess the Build ID on the head unit.

## 1. First, lock down the files actually loaded by QtCar

```sh
pid=$(cat /run/service/qtcar/qtcar.pid)
grep -E 'libQtCarGUI|libQtCarUIFramework|libQtCore|/QtCar' /proc/$pid/maps
```

The default path for 200.11 is:

```text
/usr/tesla/UI/lib/libQtCarGUI.so.1.0.0
/usr/tesla/UI/lib/libQtCarUIFramework.so.1.0.0
/usr/lib/libQtCore.so.4.8.7
/usr/tesla/UI/bin/QtCar
```

When the path in `/proc/$pid/maps` has ` (deleted)`, it means the process is using an old mapping. First restart the corresponding service or the entire machine, then fetch it again; otherwise, the retrieved file and the actually loaded Build ID will be inconsistent. Also record a `sha256sum` to avoid pointing the symlink to another library.

## 2. Three GNU Build IDs

Execute on the analysis machine:

```sh
for f in \
  /usr/tesla/UI/lib/libQtCarGUI.so.1.0.0 \
  /usr/tesla/UI/lib/libQtCarUIFramework.so.1.0.0 \
  /usr/lib/libQtCore.so.4.8.7; do
  printf '%s  ' "$f"
  readelf -n "$f" | sed -n 's/.*Build ID: //p'
done
```

Each line is a 40-character hexadecimal string, to be written respectively to
[`cmake/qtcar.buildids`](cmake/qtcar.buildids):

```text
ALLPLAY_QTCAR_GUI_BUILD_ID=...
ALLPLAY_QTCAR_FRAMEWORK_BUILD_ID=...
ALLPLAY_QTCAR_QTCORE_BUILD_ID=...
```

For the expected values of 200.11, see Section 5 of [OFFSETS.md](OFFSETS.md). `file` and `sha256sum` cannot replace it:
The Build ID is the 20-byte value of `NT_GNU_BUILD_ID` in the ELF `PT_NOTE`, not the SHA-256 of the entire file.
Keep a backup of the original configuration when switching firmware. When building plugins, CMake fixedly reads `cmake/qtcar.buildids`, no need to rename by version.

## 3. 7 UI Object Layout Offsets

These 7 values are distributed across two libraries: 6 `SteeringWheelControlsManager` offsets in
`libQtCarGUI.so.1.0.0`, and the `ExternalInteractiveView` size in
`libQtCarUIFramework.so.1.0.0`. Both are private C++ object layouts with no public headers available.
First, check whether the target libraries still retain DWARF/symbols (`readelf -S` to check `.debug_info`, `nm` to check for symbols);
if debug information is present, use a tool like `pahole -C SteeringWheelControlsManager` to read member offsets directly.
Both of these libraries in 200.11 are stripped (no `.debug_info`), so you must either disassemble them according to the object anchors below,
or inspect memory on the target in-vehicle system using gdb:

```sh
nm -D -C libQtCarGUI.so.1.0.0 | grep SteeringWheelControlsManager
objdump -dC libQtCarGUI.so.1.0.0 > /tmp/qtgui.dis
nm -D -C libQtCarUIFramework.so.1.0.0 | grep ExternalInteractiveView
objdump -dC libQtCarUIFramework.so.1.0.0 > /tmp/qtframework.dis
```

| Value to retrieve                      | 200.11 Anchor                                                                                                                                                                                                 |
| -------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `ALLPLAY_VOLUME_TARGET_OFFSET` (0x68)  | Access to the start field of `VolumeTarget` in `SteeringWheelControlsManager::updateVolumeSource()`; the `source` field within the structure is at offset `0x90` relative to the object base address            |
| `ALLPLAY_VOLUME_SOURCE_OFFSET` (0x90)  | Access to the `source` field in the same function; must satisfy `targetOffset + offsetof(VolumeTarget, source) == volumeSourceOffset`                                                                         |
| Four `ALLPLAY_BUTTON_*_OFFSET`         | Offsets of the `SteeringWheelButtonListener` sub-objects within `SteeringWheelControlsManager`; vtable scanning in 200.11 will yield **8 candidates**, and you cannot select four based on the vtable alone (see 3.1) |
| `ALLPLAY_VIEW_SIZE` (0x968)            | Size parameter of the sized deleting destructor of `ExternalInteractiveView` in `libQtCarUIFramework.so.1.0.0`, `operator delete(void*, size_t)`; the `static_assert` for this class is in `src/plugin/carplay_qtcar.cpp` |

The values are **byte offsets starting from the object base address**, not absolute addresses, nor vtables. During disassembly, note that x86-64
Release builds may merge/unroll multiple accesses, so you cannot rely on a single `mov` instruction; you must cross-confirm at the construction/method call points of `SteeringWheelButtonListener`
and `SteeringWheelControlsManager`. The 4 button offsets obtained must be verified separately using the vtable check in the current code and the actual runtime behavior of `QtCar`.

#

## 3.1 Independent Derivation Steps (Do Not Grep for Old Values First)

The following steps do not treat 0x68, 0x90, 0x98... as inputs, but instead find candidates from the symbols and object structures of the target libraries first.
The libraries in 200.11 are stripped, and only dynamic symbols are available.

1. Use `readelf -Ws --wide` or `nm -D -C` to find function addresses and sizes to determine the disassembly range.
   For example, `SteeringWheelControlsManager::updateVolumeSource()`,
   `SteeringWheelControlsManager::SteeringWheelControlsManager()`;
   the `D0/D1` destructors of `ExternalInteractiveView` are in
   `libQtCarUIFramework.so.1.0.0`.

2. **Volume Offset**: Disassemble `updateVolumeSource()`. `SteeringWheelControlsManager` in 200.11
   first has an `IntDataValue` base class sub-object, which occupies up to manager+`0x68`; **do not mistakenly treat `0x58` at the end of the base class as the start of VolumeTarget**. The first own member after the base class is the target:

   ```text
   manager+0x68 / 0x70 : volume / mute DataValue pointers
   manager+0x78/0x80/0x88 : step / min / max
   manager+0x90 : int source
   ```

   `source` relative to the target is `+0x28`, and relative to the manager it is `0x90`
   (`ALLPLAY_VOLUME_SOURCE_OFFSET` uses the manager absolute offset).
   Accesses in `updateVolumeSource()` (approx. 0x34ddf44/0x34ddf70 `cmp/mov ...,0x90(%rbx)`),
   `adjustVolume()`, and `volumeIsConsideredMuted()` can cross-validate this structure.

3. **View Size**: Find the **sized deleting destructor** (`D0`, not `D1` which only frees members) of
   `ExternalInteractiveView` in `libQtCarUIFramework.so.1.0.0`, and look at the size parameter of `operator delete(void*, size_t)` at the end. The disassembly in 200.11 is:

   ```text
   62df2a: be 68 09 00 00  mov $0x968,%esi
   ```

4. **Button Candidates**: First find the symbol address of `vtable for SteeringWheelButtonListener`.
   Under the Itanium C++ ABI, the vptr inside an object points to the vtable address point (that symbol address + 16).
   In 200.11, the vtable symbol is `0x5157718`, and when inspecting object memory, use `0x5157728`.

   Then, obtain the `SteeringWheelControlsManager` instance in the target process: you can first inspect the disassembly of
   `SteeringWheelControlsManager::instance()`, follow the global pointer it uses,
   or read `/proc/<pid>/mem` with root privileges to find the object whose vptr equals that manager vtable address point.
   Scan the readable region of this object for all words satisfying

   ```text
   *(uint64_t *)(manager + offset) == vtable_for_SteeringWheelButtonListener + 16
   ```

   **Actual measurements in 200.11 show this scan yields 8 candidates**:

   ```text
   0x98 0x100 0x168 0x1d0 0x238 0x2a0 0x308 0x3f8
   ```

   Therefore, vtable scanning only identifies "which positions are ButtonListener," and **cannot independently determine**
   which four are Top/Bottom/Middle/Voice. You also need to look at which DataValue global symbol the constructor saves immediately after storing each listener pointer into a stack slot, passing it to the binding function. The disassembly in 200.11 allows reading this mapping directly:

   | Listener Object Offset | Bound DataValue Symbol | Connection/Purpose |
   | ---: | --- | --- |
   | `0x98` | `STW_leftTop` | `released()` → `mediaTrackPrev()`；`held()` → `mediaFavoritePrev()` |
   | `0x100` | `STW_leftBottom` | `released()` → `mediaTrackNext()`；`held()` → `mediaFavoriteNext()` |
   | `0x168` | `STW_leftMiddle` | `released()` → `mediaPlayPause()` |
   | `0x308` | `STW_voiceRec` (`isStalkless()` branch) | `pressed/released/held/releasedAfterHold` → voice handling; `updateVoiceRecButtonListener()` directly takes `manager+0x308` |
   | `0x1d0` | `STW_rightBottom` | decreaseFollowDistance |
   | `0x238` | `STW_rightTop` | increaseFollowDistance |
   | `0x2a0` | `STW_leftTop` other branch | `releasedAfterHold()` → `screenshot()` |
   | `0x3f8` | `STW_leftMiddle` other branch | `held()` → `executeMultifunction()` |

   For example, the listener corresponding to `0x98` is saved into `-0xa0(%rbp)`, and subsequently
   `mov -0xa0(%rbp),%r13` is immediately followed by loading `STW_leftTop@Base` (see addresses in
   `nm -D -C libQtCarGUI.so.1.0.0`) and calling the binding function at `0x34df8d1`.
   Thus, the Top/Bottom/Middle/Voice used by the current plugin can be independently determined as
   `0x98`, `0x100`, `0x168`, and `0x308`. The right steering wheel and the other two branch listeners still exist; do not mix them in just because the scan returns 8.

   The `sizeof` of a listener is `0x68` (the `operator delete` parameter of `SteeringWheelButtonListener::~...` D0), which also verifies the spacing between adjacent candidates.

   Example of actual pathfinding in 200.11: Take the base of `libQtCarGUI` mapped starting from offset 0; read
   `base+0x5387658` (the target of `mov 0x...(%rip),%rbx` in the `instance()` disassembly) to get pointer P,
   then read `*(P+8)` to get the manager object (a readable address in `/proc/<pid>/mem` for this example);
   `*(manager)` should equal `base+0x5157788+16` (the manager vtable address point).
   Read 1024 bytes starting from the manager, comparing in 8-byte chunks against
   `base+0x5157718+16`, yielding the 8 candidates above. Addresses vary with ASLR and processes and cannot be hardcoded.

5. Any candidate value must be brought back to the vtable/type check in `src/plugin/steering_controls.cpp`
   and verified via actual button presses and volume control; relying solely on "some number appearing in the disassembly" does not count as complete.

After making changes, run `scripts/build.sh`, and then verify at least: the plugin can load (all three Build ID groups pass),
the four steering wheel button/volume events reach the phone, and AppArmor and the input pipeline restore `enforce`.
Do not skip runtime verification just to make it "compile successfully."

## 4. 3 AppBox Injection Offsets

**Two from libc** (`dlopen`, `dlerror`), taken from the libc actually mapped by QtCar:

```sh
libc=$(awk '/\/libc\.so\.6/ {print $6; exit}' /proc/$pid/maps)
readelf -Ws --wide "$libc" | awk '$8 ~ /^(dlopen|dlerror)@/ {print $2, $8}'
```

Only take **`st_value`** (the first column) from this output; do not take PLT stubs or the PLT addresses from `objdump -d`.
For 200.11, `dlopen=0x8f720`, `dlerror=0x8efc0`. Write these hexadecimal values into
[`cmake/qtcar.appbox`](cmake/qtcar.appbox) as
`ALLPLAY_LIBC_DLOPEN_OFFSET` and `ALLPLAY_LIBC_DLERROR_OFFSET`. The libc path in the new firmware must also match
`find_lib_base(tid, "/libc.so.6")` in `special/appbox-inject/ptrace_call.c`.

The **allplay_schedule offset** is not retrieved from the firmware, but is the exported symbol address of `allplay_sched4.so` built by us this time. It must be compiled on the build machine first, then retrieved:

```sh
nm -D --defined-only build/release/inject/allplay_sched4.so | grep ' allplay_schedule$'
```

The first column is `ALLPLAY_SCHEDULE_OFFSET`. For 200.11 it is currently `0x2770`; the old precompiled package's
`0x2810` cannot be mixed. It changes with the compiler, optimization options, source code, and moc output; `scripts/build.sh`
already automatically verifies this after linking, and the build fails if the values are inconsistent.

## 5. Write-back and Acceptance

1. Write the target firmware configuration into `cmake/qtcar.buildids`, `cmake/qtcar.layout`, and `cmake/qtcar.appbox`, keeping the original configuration for fallback.
2. Run `./scripts/build.sh`. The build will stop if any configuration does not match the CMake verification or if the post-`nm` verification fails.

A complete run should also retain the `sha256sum` and Build ID output of the original libraries; do not just write "should match" in the report.

## 6. Compiling on the Build Machine

After the fingerprint configuration is ready, execute the following workflow in the root directory of the `allplay-tesla` project.

#

## 6.1 One-time Dependencies

- **Qt Header Files**: Qt 4 header files from the target firmware are required, and the directory should contain `QtCore/QObject`. 200.11 uses Qt 4.8.7;
  for other versions, pass the actual version using `-DALLPLAY_QT_VERSION=4.x.y`. If moc is incompatible when compiling `allplay_sched4.so`, you need to regenerate `special/appbox-inject/moc_allplay_sched4.cpp` using that version's moc.
- **libavformat.a**: Run `./scripts/build-ffmpeg.sh` for the first time to download and verify FFmpeg 6.1.5, generating
  `third_party/ffmpeg/libavformat.a`. It will not be downloaded repeatedly if this file already exists.
- **MFi Identity Files (Optional)**. The head unit prioritizes using available MFi chips. Only when the setup page prompts that the MFi identity is missing,
  place the authorized `identity.pk8` and `certificate.p7b` into `identity/` in the project root directory, and repackage and deploy. Do not commit these files.
- **libcurl**: Currently, `src/receiver/curl_stub.c` is used by default to generate a stub library with the same SONAME.
  There is no need to copy the firmware libcurl, nor should you put the stub library into the release package. To link against the target firmware library, pass
  `-DALLPLAY_TARGET_CURL=/path/to/libcurl.so.4`, and place dependencies required by this libcurl, such as `libcares.so.2`, in the same directory.

#

## 6.2 Compilation

```sh
cd /path/to/allplay-tesla

./scripts/build-ffmpeg.sh
export QT4_INCLUDE=/absolute/path/to/qt4   # Contains QtCore/QObject
./scripts/build.sh --docker --jobs 4
```

Linux x86-64 uses the native toolchain by default, and macOS uses Docker by default. Use `build/release/` for release builds, and `build/tests/` for testing. For custom builds, use `--build-dir name`, which outputs to `build/name/`.

```sh
./scripts/build.sh --docker --test --jobs 4
```

Do not use `--no-plugin` to make release packages: it will not build `AllPlayView`, `inject/` helpers, or installation items.
Confirm after a successful compilation:

```text
build/release/bin/allplay-rootd
build/release/bin/allplay-usb
build/release/bin/carplay-allplay
build/release/bin/carplay-view
build/release/apps/AllPlayView/libAllPlayView.so
build/release/inject/ptrace_call
build/release/inject/allplay_sched4.so
```

`scripts/build.sh` will verify the layout, AppBox offset, and Build ID; after `allplay_sched4.so` is linked,
it will also automatically use `nm -D` to verify the `allplay_schedule` address. Do not proceed with packaging if any check fails.

## 7. Generate Release Package

`scripts/build.sh` only compiles. When packaging, both MFi identity files will be installed together if they are complete. Run on Linux:

```sh
rm -rf dist/allplay-tesla
cmake --install build/release --prefix dist/allplay-tesla
```

When building with Docker, mount the release directory on the host machine to `/build` in the container.

```sh
mkdir -p dist
rm -rf dist/allplay-tesla
docker run --rm --platform linux/amd64 --network none \
    -v "$PWD:/src:ro" -v "$PWD/build/release:/build" -v "$PWD/dist:/dist" \
    --user "$(id -u):$(id -g)" local/allplay-tesla:native \
    cmake --install /build --prefix /dist/allplay-tesla
```

Confirm that the installation results contain:

```text
dist/allplay-tesla/restart_media.sh
dist/allplay-tesla/bin/{allplay-rootd,allplay-usb,carplay-allplay,carplay-view}
dist/allplay-tesla/apps/AllPlayView/{libAllPlayView.so,app.conf,allplay.png}
dist/allplay-tesla/inject/{ptrace_call,allplay_sched4.so}
dist/allplay-tesla/identity/{identity.pk8,certificate.p7b}  # Optional
```

When you need to pass a compressed archive:

```sh
tar -C dist -czf allplay-tesla-deploy.tar.gz allplay-tesla
```

If the MFi private key is packaged, please do not share the release directory and archive. `phone-state/` and `wired-pair/` are not included in the package;
they are pairing states created at runtime.

## 8. Deployment in Car Root Shell

**The deployment target path is fixed to `/tmp/allplay-tesla`, do not rename it.**
Both `restart_media.sh` and `allplay-rootd` inside the release package are based on this path.

#

## 8.1 Clean Deployment (Fresh reboot, no old AllPlay instance)

After transferring `allplay-tesla-deploy.tar.gz` to `/tmp`, execute the following in the root shell:

```sh
tar -xzf /tmp/allplay-tesla-deploy.tar.gz -C /tmp
ls -l /tmp/allplay-tesla/restart_media.sh \
      /tmp/allplay-tesla/bin/allplay-rootd \
      /tmp/allplay-tesla/inject/allplay_sched4.so

/tmp/allplay-tesla/restart_media.sh

/tmp/allplay-tesla/bin/allplay-rootd --request hotspot on
/tmp/allplay-tesla/bin/allplay-rootd --request bluetooth on
```

`restart_media.sh` registers and starts a runit service named `allplay`. The logs below indicate that the four processes are ready.

```text
AllPlay service=allplay rootd=<pid> usb=<pid> source=<pid> view=<pid>
```

Next, wait for rootd to complete application registration and input link acceptance. You can check the status with the following commands:

```sh
sv status /run/allplay-tesla/sv/allplay
cat /run/allplay-tesla/ready
tail -n 50 /tmp/allplay-tesla/rootd.log
tail -n 30 /tmp/allplay-tesla/media.log
```

You are expected to see `input peers registered ...`, `vehicle inputs two-way link ready`,
`launcher injected into QtCar pid=...`, and `QtCar factory AppArmor restored and verified`.
Confirm that QtCar is running the new plugin; if the old plugin state still persists, restart QtCar once via `sv restart qtcar`.

#

## 8.2 Existing Old Deployment or Old Path

Upload the full package and run `/tmp/allplay-tesla/restart_media.sh`. The script will verify the ownership of the old version processes and uniformly manage the new instance through a single service. If you encounter old path conflicts, first confirm the source of the original deployment. Rebooting the car will clear the old temporary mounts, and then you can redeploy the full package following section 8.1.

#

## 8.3 Minimum Acceptance After Deployment

- `sv status /run/allplay-tesla/sv/allplay` shows running, with the main process being `allplay-rootd --service`, and the three child processes in the ready record all belonging to it.
- `/tmp/allplay-tesla/rootd.log` shows `vehicle inputs two-way link ready` and
  `QtCar factory AppArmor restored and verified`.
- Bluetooth and hotspot in the settings page have no red text; for first-time use, both items need to be turned on in the settings page, and if necessary, the two `--request ... on` commands above are sufficient to trigger them.
- AllPlay appears in the app bar, and clicking it expands `AppView_AllPlay`; inserting/casting allows video to be seen.
- When a rollback is needed, rebooting the car will clear `/tmp/allplay-tesla` and the temporary bind mount.