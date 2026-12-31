# Development Documentation

For developers who need to compile, debug, or modify allplay-tesla. For installation and usage, see [README](README.md); for version-related offsets and Build IDs, see [OFFSETS.md](OFFSETS.md).

Compilation and unit tests can both be done locally without connecting to a vehicle or phone. When troubleshooting runtime issues, you can first check [Startup Process and Responsibilities](#startup-process-and-responsibilities).

## 2026.2.11 Registered UI

For hosts that have already registered AllPlayView and have BlueZ and receiver identities. This configuration only packages the runtime program, interface module, resources, and matching files, excluding identity files, system launchers, or registration tools. Use an independent build directory and an empty installation directory to avoid mixing in artifacts from other firmwares. The following commands are executed in the Linux x86-64 build environment.

```sh
QT4_INCLUDE=/path/to/qt4 ./scripts/build.sh --native --test --build-dir hosted-2026.2.11 \
    -DALLPLAY_QTCAR_PROFILE=2026.2.11
cmake --install build/hosted-2026.2.11 --prefix "$PWD/build/hosted-2026.2.11/package/allplay-tesla"
```

When you need to include the complete package injected by the AppBox launcher, use `-DALLPLAY_QTCAR_PROFILE=2026.2.11-full` instead. It uses the same group of
2026.2.11 Build ID, layout, and [AppBox offset](cmake/2026.2.11/qtcar.appbox), enables conditional compilation for 2026.2.11,
and installs both `inject/` and `restart_media.sh`. When the host is already responsible for application registration, still use `2026.2.11`; this configuration does not build the injection.

- `0x900` in the [layout](cmake/2026.2.11/qtcar.layout) is the number of bytes for the view object. Preserving external layers, XDamage refreshes, and host split-screen layouts, `1180×1020` is the measured split-screen size for this device. First check the [three Build IDs](cmake/2026.2.11/qtcar.buildids); stop loading if they do not match. Reflection cannot verify object sizes or field offsets.
- Qt 4 looks up public parameterless boolean slots or invokable methods in the thread to which the object belongs, and then tries declared readable boolean properties. The control panel uses `isControlsPanelOpen## 2026.26.300.12 Full Package

Using the CN version 2026.26.300.12 [layout](cmake/2026.26.300.12/qtcar.layout), [Build ID](cmake/2026.26.300.12/qtcar.buildids), and [AppBox offset](cmake/2026.26.300.12/qtcar.appbox), built in the same way as the full package. The Qt header files remain 4.8.7.

```sh
QT4_INCLUDE=/path/to/qt4 ./scripts/build.sh --native --test --build-dir 300-2026.26.300.12 \
    -DALLPLAY_QTCAR_PROFILE=2026.26.300.12
```

- The Build IDs of the three host libraries differ from 200.11. `libc.so.6` has the same bytes as 200.11, and `dlopen` and `dlerror` remain `0x8f720` and `0x8efc0`.
- `allplay_schedule` is the export address of `allplay_sched4.so` for this build (currently `0x2770`), which is checked by [VerifyAppBoxSchedule.cmake](cmake/VerifyAppBoxSchedule.cmake) after compilation. It must be rebuilt and confirmed when changing the toolchain, source code, or moc output.
- The installation tree preserves three configurations in `compatibility/2026.26.300.12/`, and installs `inject/`, `restart_media.sh`, and identity files just like the default full package.

## Build Environment

The target platform is Linux x86-64, and the reference firmware is QtCar 2026.26.200.11.

- **macOS** uses Docker by default. On the first run, it builds the Ubuntu 24.04 toolchain image `local/allplay-tesla:native` according to the [Dockerfile](Dockerfile), which requires internet access. Afterwards, it mounts the source code and Qt header files in read-only mode for compilation inside an offline container.
- **Linux x86-64** uses the native toolchain by default, and the dependency packages can be found in the [Dockerfile](Dockerfile).

All build directories are located under the project's `build/`. When switching between `--docker` and `--native`, please use separate caches, for example, `--build-dir host` corresponds to `build/host/`.

### Qt Header Files

A full build requires Linux header files for Qt, and the version must match the Qt version in the in-vehicle firmware. 2026.26.200.11 uses Qt 4.8.7, which is also the default value. For other firmware, pass the actual version using `-DALLPLAY_QT_VERSION=4.x.y` (only Qt 4 is supported). An error will be reported during the configuration stage if the header files do not match this version. This must be passed every time `build.sh` is run; otherwise, it will revert to the default value. If compiling `allplay_sched4.so` prompts that moc is incompatible, you need to regenerate [moc_allplay_sched4.cpp](special/appbox-inject/moc_allplay_sched4.cpp) using that version of moc. Set `QT4_INCLUDE` to the directory containing `QtCore/QObject`. The Qt symbols provided by the host are used when loading plugins; Qt library files are not required.

### libavformat

The libavformat built into the in-vehicle system lacks HLS and MPEG-TS, so the receiver statically links its own copy.

[scripts/build-ffmpeg.sh](scripts/build-ffmpeg.sh) downloads the official FFmpeg 6.1.5 source code (approx. 15 MB), verifies the SHA-256, compiles MOV, HLS, MPEG-TS, AAC, FLV demuxing as well as HTTP and HTTPS support, and generates `third_party/ffmpeg/libavformat.a`. When upgrading from an older version without FLV, please first remove the old static library and rerun the script. Both the source package and the generated libraries are ignored by Git.

- If the download is interrupted, rerunning it will resume. You can also manually download [ffmpeg-6.1.5.tar.gz](https://ffmpeg.org/releases/ffmpeg-6.1.5.tar.gz) and place it in `third_party/ffmpeg/`.
- To recompile, first delete `libavformat.a`.

### Expat

The DLNA control service uses Expat to parse SOAP XML. The build image installs `libexpat1-dev`, and the target system provides `libexpat.so.1`.

### libcurl

`libcurl.so.4` is provided by the in-vehicle system at runtime. During build time, it links to a stub library of the same name generated by [curl_stub.c](src/receiver/curl_stub.c), which only provides symbol names and does not go into the release package.

- When the receiver uses new curl functions, the function names must be added to this file; otherwise, linking will fail.
- If you need to link against actual library files, you can pass `-DALLPLAY_TARGET_CURL=/path/to/libcurl.so.4` and place its dependent `libcares.so.2` in the same directory. Passing an empty value reverts to using the stub library.

## Common Commands

```sh
# Full build, output to build/release/
./scripts/build.sh

# Compile only the four executables, no Qt required, output to build/no-plugin/
./scripts/build.sh --no-plugin

# Compile and run CTest in build/tests/
./scripts/build.sh --test --jobs 4

# Run non-plugin tests in build/tests-no-plugin/
./scripts/build.sh --no-plugin --test

# Switch to native libavformat and curl, for local testing only
./scripts/build.sh --no-plugin --test --build-dir host -DALLPLAY_USE_SYSTEM_MEDIA=ON
```

Test programs are located under `tests/bin/` in the selected directory. [Firmware integration tests](tests/test_allplay_native.sh) use `build/integration/` separately and require matching versions of runtime libraries and test resources.

Native QtCar mode is enabled by `allplay-rootd --service` passing `--qtcar-native` to `carplay-view`. Plugins use the compilation macro `ALLPLAY_QTCAR_NATIVE`.

## Build Artifacts

| Artifact | Source | Purpose |
| --- | --- | --- |
| `build/release/bin/allplay-rootd` | [src/rootd](src/rootd/) | runit service main process, Bluetooth, hotspot, and device management |
| `build/release/bin/allplay-usb` | [src/usb](src/usb/) | Independent static program, exports firmware information and logs |
| `build/release/bin/carplay-allplay` | [src/receiver](src/receiver/) | Receives screen mirroring, decoding, and audio processing |
| `build/release/bin/carplay-view` | [src/view](src/view/) | X11 display, touch, and settings interface |
| `build/release/apps/AllPlayView/libAllPlayView.so` | [src/plugin](src/plugin/) | Creates the interface via the host's `LoadPlugin` interface |
| `build/release/inject/ptrace_call` | [special/appbox-inject](special/appbox-inject/) | Remotely calls QtCar's `dlopen` |
| `build/release/inject/allplay_sched4.so` | [special/appbox-inject](special/appbox-inject/) | Registers AllPlay to the app tray |

The full package tracks the PID of QtCar via `allplay-rootd` and registers app tray entries on demand. For already registered interface versions, the host is responsible for registration.

When restarting `rootd`, QtCar may still be running. To prevent crashing QtCar due to repeatedly loading the launcher, `qtcar_tick` checks `/proc/<pid>/maps` when it recognizes the process for the first time. If `allplay_sched4.so` is already present, the log will show `already has the AllPlay launcher; skipping reinjection`. Newly started QtCar instances still wait for 8 seconds according to the original process before loading.

After AllPlayView binds to the window, it checks the launcher entry on the Qt main thread every 5 seconds. Only when the entry is missing and the original window and view are still present will the icon be restored using the current view. Restoration is deferred during bottom bar editing. Existing entries will not be re-added, nor will driver favorites be altered or hidden apps be forced to show. When restoration succeeds, the QtCar log will show `AllPlay: restored missing launcher entry`. If the entry still cannot be found after adding, wait 30 seconds before trying again.

### Icons

- [assets/allplay.png](assets/allplay.png): App tray icon, 180×180, installed with the plugin.
- [assets/allplay-1254.png](assets/allplay-1254.png): High-definition original image. Scaled down during build and embedded into the receiver for waiting, connecting, and error pages.
- [assets/logo.png](assets/logo.png): Small image used by the README.

### Release Package

The default full package directory structure generated by `cmake --install` is as follows; packaging commands can be found in [README](README.md#2-packaging).

```text
allplay-tesla/
├── restart_media.sh                From special/legacy/
├── PROC_ICE_X_REBOOT.py            Odin task definition
├── bin/                            Four executable programs
├── apps/AllPlayView/               Plugin, app.conf, and icons
├── inject/                         ptrace_call and allplay_sched4.so
└── identity/                       Optional, contains identity.pk8 and certificate.p7b
```

[InstallIdentity.cmake](cmake/InstallIdentity.cmake) checks for `identity/` in the project root directory during installation. By default, it installs both files as a pair only when both are complete, with permissions set to `0600`. If either is missing, the installation still completes and cleans up the old pair of files in the target package. Source files are unaffected. Identity files are not required during the compilation process. `phone-state/` and `wired-pair/` are pairing states created at runtime and do not go into the release package.

Even if identity files exist in the source directory, they can be explicitly excluded during installation. On Linux, run `ALLPLAY_SKIP_IDENTITY=1 cmake --install build/release --prefix dist/allplay-tesla`. When using the Docker command in the README, add `-e ALLPLAY_SKIP_IDENTITY=1` to `docker run`. Directly overwriting the in-vehicle directory during an upgrade may retain old files, and the release package cleanup only applies to the current installation target.

## Operating Mechanism

### Startup Processes and Responsibilities

The `default` and `2026.2.11-full` full packages only register **a single runit service `allplay`**. It contains four resident project processes, managed directly by the system's `runsv` for the foreground main process `allplay-rootd`.

```text
runsvdir -P /service                 System
└── runsv allplay                    System
    └── allplay-rootd --service      root
        ├── allplay-usb              root
        ├── carplay-allplay --service  tesla
        └── carplay-view             tesla
```

| Resident Process | Responsibility | Log |
| --- | --- | --- |
| [allplay-rootd](src/rootd/allplay_rootd.c) | Starts, stops, and reaps three child processes; manages Bluetooth pairing and reconnection, iAP2, MFi, hotspots, firewall, SIM sharing, QtCar registration, and system-level settings. | `rootd.log` |
| [allplay-usb](src/usb/allplay_usb.c) | Scans mounted writable USB flash drives every 5 seconds, exporting firmware data and logs. | `/run/allplay-usb.log` |
| [carplay-allplay](src/receiver/receiver.cpp) | Listens on TCP 7000, handles CarPlay/AirPlay sessions, audio/video, microphone, touch and key feedback, parking playback, and DLNA. | `media.log` |
| [carplay-view](src/view/carplay_view.c) | Creates an X11 off-screen window, composites graphics and settings pages, handles touch, layout, and display heartbeats. | `media.log` |

Relative paths are all under `/tmp/allplay-tesla/`. Refer to `restart_media.log` for the deployment process. When checking services, first confirm that the runit main process PID and the first column of the first-frame ready record are identical, and the next three columns are the USB, receiver, and view PIDs respectively.

```sh
sv status /run/allplay-tesla/sv/allplay
cat /run/allplay-tesla/sv/allplay/supervise/pid
cat /run/allplay-tesla/ready
```

**Registration and Upgrades**

The [startup script](special/legacy/restart_media.sh) references [PlaidBox's runit registration method](https://github.com/jiahao2333/PlaidBox/blob/9f377e18915b51ab6e1a5579d69006dcccc736b2/realcar-appstore/bin/appstore-ctl.sh#L2193-L2257), preserves the original services of each running mode in `/run/allplay-tesla/run-modes/`, and adds links pointing to the same `sv/allplay` directory to each mode. It only updates the runtime links in `/run/runit/runsvdir/`, preserving the selection of current and default modes. `/sbin/runmode_helper` and the factory mode directory remain unchanged. The script exits with an error if system runit is not available.

The `supervise` folder in the service directory is linked to `/run/service/allplay/supervise` according to system conventions. In the 2026.26.200.11 simulation environment, creating `supervise` directly under the service directory causes `sv` to report `access denied` when opening `supervise/ok`, even if `runsv allplay` is already running. The upgrade script preserves existing locks and pipes when migrating old directories. If independent state directories exist in both old and new locations, the script will stop and report a conflict.

After uniformly uploading the full package, run `restart_media.sh` for upgrades. The script first checks files and audio, then uses `sv` to stop and start the entire group as a whole. The initial migration checks the process paths taken over by PID 1 in the old version and exits the old instances entirely. The script verifies the service PID, first frame, child process ownership, control socket, plugin files, and TCP 7000 before requesting the system to restart QtCar.

After the new service is ready and QtCar successfully restarts, the script reads mount points from `/proc/self/mountinfo`, unmounts temporary mounts targeting `/sbin/runmode_helper` layer by layer, exposing the factory files. Skips if there are no mounts, and reports an error if unmounting fails. Existing whitelists are no longer retained. You can verify with `awk '$5 == "/sbin/runmode_helper"' /proc/self/mountinfo`, expecting no output.

**Fault Recovery and Communication**

- The [service management thread](src/rootd/rootd_service.c) starts USB first, and starts media after rootd's control and authentication channels initialization is complete. The media child process drops privileges to tesla, retaining the pipewire and audio groups. When the main process exits abnormally, the three child processes exit along with it, and runit restarts the entire service. Rootd is responsible for reaping child processes when stopping the service normally.
- USB retries independently after exiting. When the view exits, the receiver and phone sessions are kept. When the receiver exits or there is no display heartbeat for 20 consecutive seconds, both media processes are recreated. The retry interval for consecutive failures doubles from 1 second up to a maximum of 16 seconds. The ready record is temporarily withdrawn during child process replacement.
- Every time the view starts, rootd passes one end of a new Unix stream socket to the receiver using `SCM_RIGHTS`. Both ends directly send and receive raw frames, touch, and layout events. [Hardware accelerated direct display](src/receiver/native_video.cpp) still uses X11 Pixmap. When switching views, the receiver releases old touch points, surfaces, and unwritten frames. A separate heartbeat pipe only reports rendered frames to rootd.
- rootd receives view control requests and receiver session states via `/run/allplay-rootd.sock`. The receiver requests authentication via `/run/allplay-rootd.mfi`, and the view reads hotspot information via `/run/allplay-rootd.sim-info`.
- The system process QtCar loads `allplay_sched4.so` to register icons, loads [libAllPlayView.so](src/plugin/carplay_qtcar.cpp) to embed the off-screen window, and coordinates split-screen, full-screen, and input. The plugin and receiver exchange steering wheel buttons and vehicle data through the [session D-Bus](src/common/vehicle_bus.cpp). Both modules use QtCar's PID, and logs can be found at `/var/log/qtcar/current`.

**On-Demand Processes and System Services**

| Initiator | Process or Command | Trigger Condition and Responsibility |
| --- | --- | --- |
| `allplay-rootd` | [ptrace_call](special/appbox-inject/ptrace_call.c) | When a new QtCar PID is found and the launcher is not yet loaded, wait at least 8 seconds before attempting registration, and exit once the call ends. Logs can be found in `rootd-inject.log`. |
| `allplay-rootd` | `bt-type`, `bt-power`, `lv`, `apparmor_parser`, `sv` | Bluetooth identification and recovery, system policy loading, service control. Operates factory `btd`, `qtcar-bluetooth` on demand, and may restart `odin-engine` when switching reboot tasks. |
| `allplay-rootd` | [ip, iptables, iw, wl, tcuctl](src/rootd/rootd_net.c) | Queries or configures hotspots, routing, firewall, and traffic sharing based on hardware and switches. |
| `restart_media.sh` | `setsid`, `flock`, `sh`, `xpin`, `chpst` | Isolates startup sessions, prevents duplicate execution, prepares permissions and runtime environment, switches users. |
| `restart_media.sh` | `timeout`, `pw-cli`, `audioctl`, `pgrep`, `cmp`, `ss`, `sv` | Pre-checks audio, verifies processes and plugins, checks listening ports, requests the system to restart QtCar. |

On-board hotspot DHCP, MFi services, and Bluetooth iAP2 run within rootd. DLNA, parking player, media proxy, FFmpeg decoding, and audio processing run within the receiver. BlueZ, ConnMan, wpa_supplicant, PipeWire, audiod, X11, and D-Bus are provided by the system. `PROC_ICE_X_REBOOT.py` in the package is used by Odin; the startup script does not run it separately.

The `2026.2.11` registered interface version retains four running programs, with startup and app registration arranged by the host, excluding `restart_media.sh` and `inject/`. `carplay-supervisor` is for QEMU and preview testing only and is not installed in the release package.

Locally use `ctest --test-dir build/tests -R "^(usb-startup|media-service|usb-worker)$" --output-on-failure` to check single-service registration, repeated upgrades, pre-check failures, SSH disconnection, reconnection after half-frame disconnection, and USB export.### MFi Accessory Authentication

`allplay-rootd` checks the in-car chip upon every startup, and also checks when Bluetooth and hotspot are turned off. The currently verified platforms are Tesla Poppyseed, AMD, CN 2026.26.200.11. The [hardware implementation](src/rootd/mfi_device.cpp) checks the Tesla vendor and AMD MP2 adapter name, only accessing `/dev/i2c-2` and address `0x10` specified by the original factory `/opt/functional-tests/test-apple_mfi_detect.sh`. It does not scan other buses, nor does it forcibly preempt bound addresses. For register definitions, refer to Apple [HomeKit ADK](https://github.com/apple/HomeKitADK/blob/master/HAP/HAPMFiHWAuth%2BTypes.h). On this adapter, register selection and reading must be separate; when the chip is busy, only the failed steps are retried.

1. Check the MFi 3.0 version, self-test flag, and certificate length, and read the PKCS#7 certificate in chunks. Have the chip sign a locally generated 32-byte digest, and verify the signature using the P-256 public key in the certificate. The chip's private key remains inside the chip.
2. Load files only when the chip is unavailable. File identity must also pass local signing and verification. When both are unavailable, CarPlay authentication is blocked while keeping the settings page and DLNA. Status snapshot v5 appends `mfi_missing` to the end of v4. Only when the value is 1, a prompt to supplement files is shown next to "Wireless Connection"; old or unknown statuses do not trigger the prompt.
3. Bluetooth iAP2 and the receiver share the same identity. The receiver obtains the certificate and completes AirPlay and in-session iAP authentication via the [native channel](src/common/mfi_channel.cpp). `/run/allplay-rootd.mfi` is an independent Unix socket. The server checks the receiver UID, executable file, and requesting process, while the receiver checks the server UID and certificate. Only `rootd` opens the I²C device or identity files. Chip operations are serialized, and failures during authentication will not switch certificates. Switching identities requires restarting both the daemon and the receiver together, and updates must also simultaneously update the settings page.

**Verification Methods**

- Run `ctest -R '^(install-identity|mfi-device|mfi-channel|rootd-iap2|rootd-state)$' --output-on-failure` in the Linux test build directory. These tests use only temporary identities or simulated devices. The display, hiding, and old-version snapshot compatibility of the settings page are covered by [test_carplay_view.py](tests/test_carplay_view.py).
- To inspect the hardware individually, run `cmake --build build/tests --target mfi-probe`, and run `build/tests/tests/bin/mfi-probe` separately on the target vehicle. This program does not use file fallback, does not accept externally signed data, and is not installed with release packages. The new version of the daemon currently using the chip holds the device lock; in this case, view its startup logs directly.
- Check `rootd.log` during pairing. The startup lines `MFi source=chip` or `MFi source=files` indicate successful local verification, and `unavailable` indicates both sources are unavailable. Seeing `MFi accepted by phone` means the iPhone has returned an iAP2 authentication success message. You also need to confirm that an AirPlay session can be established and screen mirroring works. Local verification cannot confirm the iPhone's authorization judgment for CarPlay.

### USB Flash Drive Diagnostics Export

`allplay-usb` always runs in the foreground as a service. During initial deployment, if media pre-check fails, the same `allplay` service can run USB diagnostics only, and the upgrade script will return a failure. When the upgrade pre-check of an existing service fails, the original service is retained. `/run/allplay-usb.lock` prevents duplicate runs, and `/run/allplay-usb.log` records the export results. Starting the export program standalone does not require Qt, audio, or Bluetooth services.

Check system-mounted writable USB volumes every 5 seconds, including the TeslaCam drive, skipping temporary, formatted, and update mounts. `allplay-debug/` in the root directory of each volume requires approximately 106 MiB, with logs taking up additional space. QtCar logs may contain personal information; please only plug in trusted USB flash drives.

| File | Source and Update Method |
| --- | --- |
| `manifest.json` | CPU model and architecture, kernel, firmware version, region, platform, variant, build time, release scope, Qt version, as well as the raw text of `/etc/customer-version`, `customerVersion.txt`, and `version.txt` |
| Binary files and `SHA256SUMS` | Actual files of `QtCar`, `libQtCarGUI`, `libQtCarUIFramework`, `libQtCore`, and `libc.so.6`. The manifest includes source paths, sizes, and SHA-256 hashes |
| `logs/*.log` | Current top-level logs in `/tmp/allplay-tesla/`, including `restart_media.log`, `rootd.log`, `rootd-inject.log`, `media.log`, and `/run/allplay-usb.log` |
| `logs/bluetooth.log` | Front and rear row HCI, drivers, USB vendor ID, product ID, and device revision number, hardware and software versions from original factory service reports, AllPlay's currently selected adapter, broadcast status, and front row patches and fallback information |
| `logs/qtcar.log` | The entire `/var/log/qtcar/current`, excluding rotated archives |

Run `sha256sum -c SHA256SUMS` under `allplay-debug/` to verify the exported binary files. If firmware materials are missing, available items are still saved, `complete` is set to `false`, and a retry occurs after about 60 seconds. Logs are synchronized by an independent thread every 5 seconds, appending only differences when source files have new content, and replacing them upon rotation or truncation. Logs are independent of the `complete` status.

`bluetooth.log` saves the latest snapshot and is not rewritten when contents remain unchanged. The static export program extracts drivers and USB models from sysfs according to front and rear row tags; USB fields for non-USB controllers are typically `unknown`. `rootd` reads `adapterHardwareVersion` and `adapterSoftwareVersion` of the original factory services on both sides approximately every 30 seconds, refreshing early if the selected adapter or patch status changes. Service status and version changes are also written to `rootd.log`, which can be filtered by `allplay-rootd: Bluetooth`.

Front row `running`, `lmp`, and chip information come from the daemon's latest valid detection of the current controller, and `expected` comes from the patches bundled with the car. Diagnostics do not wake up Bluetooth, do not initiate extra HCI queries or searches, and do not export device names, addresses, or pairing keys. `rootd` publishes snapshots via `/run/allplay-rootd.bluetooth` with a write lock; when the process exits or old versions lack a snapshot, it displays `allplay runtime=unavailable`. Missing individual fields display as `unknown`.

Locally use `ctest --test-dir <build directory> -R 'usb-worker|rootd-adapter-bus'` to check front and rear row versions, service delayed startup, snapshot invalidation, controller replacement, and USB log updates.### Bluetooth

`allplay-rootd` maps the factory service's `adapterAddress`, udev flags, and BlueZ's `Adapter1.Address`, and confirms to the kernel that classic Bluetooth (BR/EDR) is enabled. The HCI index may vary. The current address is written to `/run/allplay-rootd.adapter`, which the receiver reads on every AirPlay `/info` response, omitting the Bluetooth identifier when the snapshot is invalid.

#### Front and Rear Support Range

In the CN 2026.26.200.11 rootfs, `/usr/bin/is-tcu-available` checks for `TCU0001:00`. When a TCU is present, `/usr/bin/bt-type` selects `qca-tcu` or `qca-elektra`, and `/etc/sv/btd/run` starts the front `stack-synergy`. Direct-connected QCA7605 (`BTQC6595:00`, `/dev/ttyBT`) is selected as `qca` by `bt-type`. The firmware retains `bluez-tcu`, `bluez-qca`, and `btattach` branches, but this version's selection script does not automatically enter the first two BlueZ branches. Vehicle models equipped with a rear screen and corresponding USB Bluetooth hardware start `stack-bluez-rear` via `/etc/sv/btd-rear/run`.

The factory front end can use `com.tesla.BluetoothStack` to search for and pair phones, but its public D-Bus interface lacks interfaces to register custom Bluetooth services or deliver RFCOMM connections. AllPlay also requires BlueZ's `ProfileManager1.RegisterProfile` and `Profile1.NewConnection` to establish the iAP2 channel. When only the factory front service is available without a corresponding BlueZ controller, the front end cannot be used for the current CarPlay workflow, so it must switch to the firmware's `bluez-tcu` or `bluez-qca` branch.

#### Front BlueZ Switching

`allplay-rootd` defaults to prioritizing front Bluetooth across all vehicle models. `restart_media.sh` preserves any externally passed `ALLPLAY_BT_ADAPTER`, which can be explicitly set to `front` or `rear`.

When enabling CarPlay Bluetooth, if no available controller is found, it attempts to switch the front end to the firmware-bundled `bluez-tcu` or `bluez-qca`. In automatic mode, even if the rear is available, as long as the BlueZ manifest is complete, no front flag is present, and the factory front address has no matching entry in the manifest, rootd will first check whether the front end can be switched. After a successful switch, controllers are re-selected. When hardware is unsupported, parking or idle conditions are not met, or the switch fails, the rear can still be used. Disabling Bluetooth, refreshing the device list, and performing read-only checks do not trigger a switch.

1. Write to `/run/allplay/bt-type`, and bind mount `/usr/bin/bt-type` to it. First, add an XPin exception for the replacement file; if the exception import fails or is still rejected by XPin, temporarily write `/sys/kernel/security/xpin/enforce=0`. Then confirm that `/usr/bin/bt-type` actually returns the target branch (`bluez-tcu` or `bluez-qca`), and do not restart `btd` while the script is still non-executable; older scripts mistakenly entered `stack-lgit` due to this. Re-importing an existing exception returns `EINPROGRESS`, which is handled as successfully cleared.
2. The TCU only loads the AppArmor profiles for `/usr/bin/btattach`, `/usr/bin/bt-power-tcu`, `/usr/bin/bttcuctl`, and `/usr/bin/bt-reset` as complain. Direct-connected QCA uses the AppArmor profile corresponding to the factory `bluez-qca`, which tests show requires no modification to complain. Do not replace the profiles for `btd`, `bluetoothd`, `btd-helper`, or `obexd`: on-vehicle verification confirms that clearing the `btd` profile prevents it from connecting to the system D-Bus, resulting in `Not connected to DBus` in the logs.
3. Switch only when the factory stack is `qca-tcu` or `qca`, the corresponding serial ports and services are complete, and the onboard firmware target is clear. First confirm park gear, zero vehicle speed, and factory front idle status; stop the front `btd` and protect the Synergy pairing database before starting BlueZ. Direct-connected QCA must also invoke `bt-power cycle` before starting `btd`, because `bluez-qca`'s `btattach -P qca2` re-downloads patches and NVM by itself and cannot reuse a controller that already has Synergy patches loaded. Upon initial switch, wait 5 seconds and then check `/var/run/btd/bt-front`, waiting for up to 10 more seconds. Once the controller is ready, the TCU uses `sv start qtcar-bluetooth` to preserve already running clients, whereas direct-connected QCA still restarts clients. If the controller does not appear, attempt to restore Synergy. During TCU patch automatic restoration, use the slow-start handling described below.

On actual TCU vehicles, the front end is `hci1`, which belongs to a virtual controller in `/sys`; direct-connected QCA becomes a UART controller after switching, which is `hci0` on this vehicle. The address matches the factory front `adapterAddress`. During the switching process, the rear `hci0` and `btd-rear` continue running. Controller indices may change, and actual ownership is determined by marker files and addresses. Switching does not write back to rootfs; rebooting the head unit restores Synergy by default, and rootd will switch again as needed. Merely disabling CarPlay Bluetooth will not switch back to Synergy. Front BlueZ uses an independent pairing database, and re-pairing may be required upon first use.

#### Front Patch Detection and Recovery

rootd makes judgments based on hardware capabilities and the actively running RAM patch, rather than relying on vehicle versions, platform codenames, BlueZ versions, or fixed LMP sub-versions.

- Check the TCU device, the `/dev/ttyBtTcu` character device link, and factory services. Read the file headers of contemporaneous `gnnvNN_tcu.bin` and `gnbtfwNN.tlv` in `/lib/firmware` and its `qca` subdirectory, obtaining the product ID, ROM, and target patch number from the TLV. Do not switch stacks if files are missing, malformed, have target conflicts, or if links point outside the firmware directory. Direct-connected QCA performs the same target checks using `BTQC6595:00`, `/dev/ttyBT`, and contemporaneous `gnnvNN.bin`, with NVM matched separately for the two transports.
- Verify front-end identity using front/rear markers, factory addresses, BlueZ service processes, and HCI UART addresses. First read the local HCI version, confirming that the manufacturer is Qualcomm and the LMP sub-version matches the factory report, then query QCA's product ID, ROM, SoC, and RAM patch numbers. Packet formats refer to Linux [btqca.c](https://github.com/torvalds/linux/blob/master/drivers/bluetooth/btqca.c) and [btqca.h](https://github.com/torvalds/linux/blob/master/drivers/bluetooth/btqca.h). TCU patches and NVM are initialized by factory Synergy; direct-connected QCA patches are downloaded by the kernel `qca2` driver after switching to `bluez-qca`, and rootd only reads versions without actively issuing patches.
- Compare patch numbers only when the product ID and ROM match the target and responses are valid. Even if the running version is unseen or higher than the target, it is treated as a mismatch. When unable to read, version fields are invalid, hardware does not match, or controller ownership is in question, wait for the next sampling cycle without restarting or counting failures.

Running `allplay-rootd --check-front-firmware` independently checks the front end. The following script uses the running rootd by default, but an absolute path to the binary to be tested can also be passed. The check does not start services, perform searches, or access pairing databases. `allplay_selected` in the output indicates whether AllPlay currently has this front controller selected.

```sh
ssh car 'bash -s' < tools/lab/front-bt-status.sh
```

| Exit Code | Output | Meaning |
| --- | --- | --- |
| 0 | `warm` | Running patch matches the vehicle's built-in target; radio or pairing normality cannot be confirmed solely from this |
| 1 | `mismatch` | Hardware matches, but running patch differs from the target |
| 2 | `unknown` | Unable to confirm hardware, firmware, or running state, or current rootd does not support this check |

**Guarding and Fallback**

The following TCU secondary recovery and fallback budget applies exclusively to `bluez-tcu`. Direct-connected `bluez-qca` reports patch status, and power-cycle recovery is handled by independent guard logic, see "Front Direct-Connected QCA" below.

1. During stack switching, only recognize the XML root tag of pairing files. The Synergy library is atomically renamed in its original directory to `.allplay-synergy-bt_devices.xml`, preserving the original inode and permissions. The original name is restored after BlueZ and QtCarBluetooth are ready and the front end remains continuously stable for about 4 seconds. Revert on switch failure, and check for leftover temporary files upon next startup if rootd exits abnormally. Pause switching and do not overwrite target files when encountering LGIT, backups, malformed formatting, or file conflicts.
2. TCU reboots may lose RAM patches, requiring version re-reading after H4 re-attachment. When temporarily using the rear due to automatic card selection, continue checking the AllPlay-taken-over front TCU, re-checking missing front devices every 3 seconds. Skip this if rear was manually specified or if fallback to rear has exhausted the budget. Retain the current card selection when front patches are normal.
3. Sample every 10 seconds when patches match, or every 5 seconds when readings are unknown. Re-check approximately 2 seconds after first detecting a mismatch, and pause new searches for that front end. Consider recovery only after reading the same controller, same target, and same set of mismatched versions twice consecutively. Changing controllers, invalid readings, or intervals exceeding 20 seconds between reads will interrupt continuous sampling.
4. Operate only when in park gear, vehicle speed is zero, receiver is idle, and there are no searches, pairings, phone operations, calls, media, or front device connections. When rear provisional broadcasting is active, rear idle status must also be confirmed. When conditions are not met, retain attempts and re-check in about 3 seconds. Pause probing during searches and receiver activity, and resume in the main loop once idle. Re-confirm patch and idle conditions after stopping AllPlay broadcasting. Invoke factory Bluetooth sleep to exit H4. When direct-load conditions are met, attempt TCU direct loading as described below; otherwise, restore Synergy initialization via wake. Re-read actual patches after returning to front BlueZ. Do not pre-select rear while waiting for front re-registration. Original vehicle Bluetooth may briefly become unavailable during this period.
5. Attempt at most twice per round, with an interval of at least 120 seconds. Clear the counter after 60 seconds of continuous matching. After the second operation, continuous confirmation of mismatch is still required; meeting the same parking and idle conditions will hand the front end back to Synergy, and it will no longer switch back to front BlueZ. Consecutive stack switch failures twice, or a stack switch failure during the second recovery, also terminate front retries. If factory recovery cannot be confirmed, log the event and stop operating on the front end.
6. After fallback, AllPlay attempts only verifiable rear controllers, even if front was specified at startup. If no rear is available, CarPlay Bluetooth is paused; hotspots are unaffected. Explicitly re-enabling Bluetooth or restarting rootd clears this round of restrictions.

**Ultra TCU Direct Loading**

Attempted only when both detections and post-stop rechecks confirm that the front TCU is a QCA7605 V2 with product `0x12`, SoC `0x400B0200`, ROM `0x0200`, and cold version `0x0FB9`. The target is restricted to the vehicle-bundled `gnbtfw20.tlv` and `gnnv20_tcu.bin`, checking length, file ownership, and SHA-256. Direct UART, BCM, rear, and other firmware do not follow this path.

When the registered front HCI is removed, QtCarBluetooth triggers a reset. Do not switch HCI user channels on a running front end. Reuse the idle window after factory sleep, confirm the original selector is `qca-tcu`, ensure QtCarBluetooth, btd, and btattach are all stopped, and invoke `bt-power on` to start the tunnel. Verify the pseudo-terminal pointed to by `/dev/ttyBtTcu`, line discipline, and service status; open exclusively and send/receive according to the H4 byte stream. Check address, manufacturer, and chip version. Send baud rate switching requests referencing [Linux QCA UART Initialization](https://github.com/torvalds/linux/blob/master/drivers/bluetooth/hci_qca.c), set local pseudo-terminal to 3 Mbaud, collect responses, and re-read cold version. Send patches and TCU NVM according to [Linux btqca](https://github.com/torvalds/linux/blob/master/drivers/bluetooth/btqca.c) TLV segment format. Populate the original address of the controller into memory copies only. Check patch tail segments and individual NVM segment acknowledgments, and read back RAM version and address after reset. Release the channel and follow existing BlueZ startup and pairing library protection procedures.

Factory reboots launch `bt-migrate` before versions can be read for the first time. When AllPlay has already taken over `bluez-tcu`, detection of missing front markers causes Synergy files to be staged temporarily. Only files actively staged this time are allowed to continue through the next restoration, and are restored upon successful handover or when Synergy is about to be awakened. When no handover occurs, front markers must appear continuously for 10 seconds before restoration. Pre-existing staged files, conflicting files, and LGIT are not taken over. During testing, compare file inodes and SHA-256 before and after reboot, while checking for new migration records.

Direct loading is attempted only on the first recovery attempt of each round. Logs sequentially check `direct start`, `direct verified`, `handover ready`, `result=warm`, and front broadcasting. `nvm=ack` only indicates the device accepted the transmission. On load failure, output the stage and elapsed time of `direct failed`, logging segment failure offsets and return codes separately. When still holding exclusive lifecycle, close the tunnel first to clean up partial downloads, then directly transition to factory wake for this instance, avoiding a two-minute wait for the same failure. Rounds encountering `requesting OEM QCA initialization` are logged separately as a fallback.

Run `ctest -R 'rootd-front-(guard|load)' --output-on-failure` to check service status, pseudo-terminal packetizing, abnormal responses, disconnections, and readback failures. After a full package upgrade, test front Bluetooth cold boot and TCU reboots separately. Use a single monotonic clock to record reboot, initial cold read, direct-load verification, front broadcasting, and recovery budget clearing times. Verify `--check-front-firmware` RAM version, original address, pairing library digest, and fallback status each round. Confirm stability before starting the next round.

**Ultra TCU Slow-Start Handling**

- Check front services approximately once per second after factory wake. Require the same D-Bus service to be continuously healthy for 10 seconds; service changes, abnormal health status, or sampling intervals exceeding 3.5 seconds reset the timer. Pre-switch checks through existing idle and pairing library checks are still required.
- From requesting `btd` start, controller appearance, client startup, and service stabilization share a 105-second window. If `sv -w 10 start btd` exits on timeout, subsequent registrations are still checked. The main loop re-checks on schedule without repeating stack switching. Start the client after front markers appear, confirming that the same service remains continuously healthy for 4 seconds and that BlueZ can select a front controller matching the marker, before restoring the pairing library and resuming broadcast registration. Continue if ready early; marker jitter does not extend the deadline.
- If not ready upon expiration or service startup explicitly fails, restore the factory stack, retaining the existing two-attempt limit. User Bluetooth disabling or normal daemon exit also cancels incomplete switches without deducting from stack switch failure counts. The 105-second window covers only the phase of switching back to BlueZ; factory initialization, command returns, and failure cleanup require additional time.

Filter logs for `front Bluetooth:` in `logs/rootd.log`. When any recovery is deferred, `recovery deferred` records the inspection stage, first blocking reason, current card selection, attempts used, next recheck interval, and remaining cooldown time. During sustained busyness without new probes, duplicate prompts occur at most every 10 seconds. Factory command failures record return values, stack switch failures record the failed step, `handover timeout` records the stage, reason, and elapsed time, and `recovery verification` can be checked after valid patches are re-read. Logs do not output device addresses or raw vehicle signals.

```text
front Bluetooth: recovery deferred stage=rear reason=device-connected selected=rear attempts=0/2 retry_ms=3000 cooldown_ms=0
front Bluetooth: recovery verification attempt=1/2 result=warm
```

Locally run `ctest --test-dir <build directory> -R 'rootd-(front-|adapter|control|reconnect)' --output-on-failure`. Tests use simulated firmware headers, HCI responses, and isolated D-Bus, covering status changes from `0x0FB9` recovery to `0x4D41` after TCU reboot, rear temporary takeover and continuous occupancy, unknown search or connection states, manual specification, direct-connected QCA and BCM, unfamiliar patches, hardware mismatches, controller re-registration, retry intervals, second success, exhausted retries, and pairing library protection.

Slow-start testing in `rootd-front-guard` and `rootd-adapter-bus` simulates temporary factory service unavailability, service restarts, normal fast readiness, controller appearance after 60 seconds, marker loss, 105-second timeouts, and switch cancellations. Simulation tests do not involve actual TCU power cuts.

#### Front TCU Paired Phone Recovery

On 200.11, factory clients can auto-reconnect after the front `btd` switches to BlueZ. Restarting `qtcar-bluetooth` at this point triggers `currently connected to a device, disconnecting first`, after which BlueZ marks the phone as `Blocked=true`. Normal iAP2 reconnections skip this phone. The Bluetooth toggle in settings settings is independent of the block status of individual phones. Enabled toggles remain enabled during background re-registration; user clicks to turn off still take effect immediately, following actual results after switching finishes. When first opening the interface, if the background is currently recovering, snapshots and startup prompts at that moment still apply.

On 200.11 front TCUs, after ACL timeouts, the factory `com.tesla.BluetoothStack` (`btd`) writes `Device1.Blocked=true` via `Properties.Set`. Directly calling `connectDevice` pulls up the factory audio connection. During reproduction, `QtCarBluetooth` enters `moveToIdle` after connecting, actively calls `disconnectDevice`, and then `btd` blocks the same phone again. By observing `Blocked` writes per individual device path on the system bus and cross-referencing the sender's unique name with the current owner of the factory service, local disconnection can be distinguished from phone rejection.

The front TCU requests a phone incoming connection mode from the factory in the following scenarios.

- Prior to controller repair, retain the single iAP phone in the retain list that was unblocked at the time, for up to 60 seconds.
- When known to be a historical failure, explicitly enable "CarPlay Bluetooth" or execute `allplay-rootd --request bluetooth on`. When front services are not yet ready, wait up to 60 seconds to obtain the first device list. Restarting rootd alone does not clear blocks of unknown origin.
- The current BlueZ owner reports `Device1.Disconnected(org.bluez.Reason.Timeout, ...)`, and the same path becomes blocked within 2 seconds. Retain for up to 30 seconds when idle, with a 60-second cooldown. When active factory disconnection records exist, verification via the rules below is also required.
- The 200.11 QtCar interface emits `asyncGoIdle` and `asyncDisconnectAllHidDevices` in `BluetoothManager::displayStateChanged()`. QtCarBluetooth calls `smGoIdle` upon receiving `BluetoothImpl::goIdle`, after which factory `btd` issues a disconnection for that phone. At this point, the phone may end ACL first, causing BlueZ to report `Reason.Remote`. It is impossible to determine who initiated the disconnection based solely on `Local`, `Remote`, or the state machine's `user disconnected from device`.

When handling disconnections caused by display-off, require the same controller and same device to disconnect first and be blocked within 2 seconds. Allow projection to end naturally, retaining events for up to 60 seconds. The main thread reads the end of `/var/log/{qtcar,qtcar-bluetooth,btd}/current` only when processing new events, up to 256 KiB each, matched by outer time-zone-aware timestamps. Require agreement among `Going to Idle for DisplayOff`, `goIdle`, `smGoIdle`, `disconnectDevice`, batch HID disconnections, and the factory disconnection command for the same phone. The time difference between display off and service request must not exceed 250 milliseconds, batch commands within 1 second, and factory disconnection to Bluetooth events at most 5 seconds. Request only once, with a 60-second cooldown. Retain blocks if logs are missing, rotation causes incomplete evidence, clock jumps, duplicate commands, mismatched phones, `disconnect`, `disconnectByAddr`, switched phones, or forgotten devices. Record judgment results only, without copying factory logs or phone addresses.

Executed only when front `bluez-tcu` patches match, broadcasting is normal, and the system is idle. Factory and BlueZ must confirm the same controller, the same unique paired and trusted phone, and BlueZ must additionally confirm binding, phone category, iAP service, and block status. Skip if other front devices are present to avoid affecting similar devices. Request `setIncomingConnectionMode("phone", true)` from the factory unique bus name, letting the factory decide whether to allow it. rootd does not write `Blocked`, `Trusted`, or pairing libraries. Release connection mode on shutdown only when the original controller, original service, and original phone remain verifiable and idle.

Run `ctest -R 'rootd-(adapter-bus|front-guard|front-idle|reconnect|front-store|pairing|wifi)' --output-on-failure`. `rootd-front-idle` replays desensitized logs from the three factory components, while `rootd-reconnect` verifies object and signal ownership using a private bus. Verify `incoming phone mode trigger=display-off`, acceptance results, and subsequent `blocked=no` in `rootd.log` on the remote end. Check `keeping phone blocked` during manual disconnections to confirm no connection request was initiated. Verify `requesting paired phone iAP2 service` after hotspot and receiver readiness. Confirm `Connected=true`, `ServicesResolved=true`, port 7000 connected, and visible video frames in `media.log` respectively.

On 2025-12-25 on CN 2026.26.200.11, front `hci0`, patch `0x4D41`, old pairings recovered from blocked to factory phone, media connections, and CarPlay display. Paired device identifiers and Synergy pairing file checks matched. Firmware cold start was not forced this time. During deployment, the original QtCar process experienced one SIGSEGV when the launcher reloaded; the system automatically restarted the interface and recovered, while factory Bluetooth processes were not restarted.

#### On-Vehicle Records of Front Enabling but Failing to Discover Phones (CN 2026.26.200.11)

The following results come from previous Poppyseed TCU on-vehicle testing. The new dynamic recognition and two-failure fallback flows have only undergone local testing. On this vehicle, LMP sub-version `0x4D40` corresponds to RAM patch `0x4D41`; the two cannot be directly compared.

Factory Synergy loads `gnbtfw20.tlv` and `gnnv20_tcu.bin`, then reports RAM patch `0x4D41`, NVM `0x0009`. After switching to `bluez-tcu`, `btattach` hooks up using H4 only. When QtCarBluetooth initializes and finds `bt_devices.xml`, it runs `bt-migrate lgit-front`. On actual vehicles, the root node of the Synergy file is `bt_devices`, whereas the migration script searches for `X_CYPRESS_COM_BluetoothAdapter/bt_devices/device`. **A migration report of 0 does not mean the original file was empty**. The factory migration script cleans up old files upon exit, and QtCarBluetooth also calls `bt-reset` after successful migration.

On actual vehicles, executing `bt-power cycle` reverts the controller to `0x0FB9`. Another factory power operation overlapped, producing `bt-power already running. Exit.` in the logs; power was not cut, and patches were retained. At this point, the same TCU tunnel successfully returned search results. The first front end discovered the rear end and an iPhone acting as visible controls; after making the rear invisible again, the second front end still discovered the iPhone. The two rounds of HCI result events were 4 and 2 respectively, with 0 hardware errors. Event counts do not equal device counts. This verification covers the discovery phase only.

**On-vehicle cold boot verification (one instance).** Restart front Bluetooth when parked and with no active connections; rootd identifies `0x0FB9` and loads factory `0x4D41` and NVM `0x0009` upon first recovery. It takes about 43 seconds from initiating cold boot to resuming broadcasting. Synergy file staging and recovery were observed during stack switching, and LGIT migration was not triggered again after BlueZ took over. Broadcast setup experienced one D-Bus failure, which retried and succeeded automatically after about 5 seconds, and front BlueZ showed both CarPlay and iAP2 services visible. Factory front search started with an empty list, discovering an iPhone 4 seconds later, with HCI reporting 2 result events and 0 hardware errors. No pairing was initiated; existing pairing reconnection, screen projection, and vehicle sleep/wake have not yet been verified.

During regression testing, verify from both cold boot and existing pairing states while in park gear, zero vehicle speed, and with no active connections. Wait for QtCarBluetooth to stabilize before reading versions, keep the iPhone Bluetooth settings page open, perform two consecutive searches with the front end, and check HCI results, factory device lists, and AllPlay lists. Separately verify pairing record retention, iAP2, and screen projection, and finally recheck calls and rear Bluetooth.

#### Selection and Pairing

Automatic card selection first avoids controllers that recently failed initialization, then prioritizes identified front controllers supporting classic Bluetooth. This also applies to virtual TCUs and unpowered front ends; existing rear iAP pairings or connections do not alter priorities. When the front end is unavailable, remaining candidates are still sorted by iAP connection, physical controller, iAP pairing, rear identifier, and power state. Do not actively switch cards when broadcasting is normal.

When starting the daemon, `ALLPLAY_BT_ADAPTER=front` or `rear` can be used to pin selection to a specified side, and it will not switch to the other side if addresses cannot be verified. Fallback rules after confirmed front recovery failure are described above. Restarting the daemon after unsetting this variable or setting it to `auto` restores automatic selection.

The settings page provides "Pair New Phone" only on identified and idle controllers. The front end invokes `/BluetoothStack`, and the rear invokes `com.tesla.BluetoothStackRear`'s `/BluetoothStackRear`. Search and pairing are bound to the same controller and D-Bus service process, with phone identity verified after user selection. Factory `deviceIds` support 12-digit hex and 17-character delimited addresses. Normalize formats when matching BlueZ devices, and retain original IDs when invoking factory methods. Reject pairing when multiple different IDs map to the same address. Rear and factory `bluez-bcm`, `bluez-qca` front ends request `setIncomingConnectionMode("phone", true)` through their respective factory stacks. Pairing records on both sides are independent; re-pairing on the target controller may be required after switching, but existing records do not need to be cleared.

#### Front Direct-Connected QCA

Like Spinach, front ends may also use QCA serial ports. Rely on the vehicle's `bt-type`, controller ownership, and serial port devices. Direct connections use `/dev/ttyBT`, `gnnvNN.bin`, and contemporaneous `gnbtfwNN.tlv`. TCUs use `/dev/ttyBtTcu` and `gnnvNN_tcu.bin`. NVM types are matched separately.

- `qca` corresponds to factory Synergy. When the switching conditions above are met, rootd attempts to switch to firmware `bluez-qca`, power-cycling the controller first. When BlueZ has no services and neither front nor rear has controller markers, `--check-bluetooth` returns 1. Returns 3 when queries are denied, timeouts occur, or services are missing while markers remain. `--check-front-firmware` returns 2 when no usable front end is found. Diagnostics distinguish between firmware file `expected` and live controller `running`, retaining `unknown` when direct reading is impossible.
- `bluez-qca` retains the factory confirmation proxy, where `pairing=native` in logs refers to this proxy. Read QCA versions only when front markers, services, hardware, firmware, and controllers match. Consecutive mismatches only record status without triggering TCU restarts, fallbacks, or search pauses.
- After the user selects a newly discovered phone in this round, stop factory searches and have BlueZ invoke `Device1.Pair`. Once calls succeed, `Paired` and `Bonded` are both true, and factory `devicePaired` confirms, write `Blocked=false` exactly once for this phone, which remained blocked continuously since discovery. Invoke `Device1.Connect` once when read back as cleared and disconnected. Resume stable re-checking for 1.5 seconds after `Connected` and `ServicesResolved` are simultaneously true. End the round if services change, device identities change, requests are denied, or blocks occur again. This flow does not handle old devices, does not set `Trusted`, and does not repeatedly unblock in the daemon loop.
- `rootd-discovery` tests delayed confirmation, connection interruption, re-blocking, rejection, and cancellation using isolated D-Bus. Binding success with `Blocked=true` was previously observed after manual BlueZ pairing on actual vehicles. After clearing once and connecting, continuous observation for 66 seconds showed factory phone and media both connected, without re-blocking during the period. The complete pairing flow in the new settings page still awaits on-vehicle verification.
- A direct-connected QCA7605 V2 on a Spinach vehicle uses Synergy, with startup logs reporting RAM `0x4D41`, NVM `0x0009`. The temporary selection script was rejected by XPin, causing the factory service to enter `stack-lgit` without producing a front HCI. After automatic recovery, verify the original pairing library, serial parameters, and service status. While in park gear, zero vehicle speed, and with no call and media connections, keep the phone on the Bluetooth settings page; factory front search runs for 12 seconds, discovering an iPhone around the 6th second. No pairing was initiated. This result verifies Synergy search only, while AllPlay iAP2 and screen projection remain to be verified.
- Verified on this direct-connected QCA7605 V2 on 2026-12-24: `--check-front-firmware` reads target `expected=0x4D41` prior to switching. When the built-in rootd requests Bluetooth enabled in park gear and zero vehicle speed, it imports the XPin exception for `/run/allplay/bt-type`, overrides script returns to `bluez-qca`, stops Synergy, stages pairing libraries, invokes `bt-power cycle` before starting `btd`, kernel `qca2` re-downloads `gnbtfw20.tlv` and `gnnv20.bin`, logging `QCA setup on UART is completed` and front `hci0`, after which rootd records `selected hci0 (front, BR/EDR) stack=bluez-qca pairing=native` and opens broadcasting. If power-cycling is skipped, the kernel re-issues TLV on the controller already loaded with Synergy patches, reporting `QCA Failed to send TLV segment (-110)` and triggering hardware error `0x40`. `qca`/Synergy was restored after verification; iAP2 and screen projection still require verification.

##### Power-Cycle Recovery After Exiting Service Mode

After a direct-connected QCA7605 actual vehicle exits service mode, `bt-type` remains `bluez-qca`, but front HCI and markers disappear, both `btd` and `btattach` stop, and `bt-power state` returns `BT power=off`. At this point, factory Bluetooth services cannot respond to pre-switch idle checks. Manually executing `bt-power btdon` once restores broadcasting in about 6 seconds, and phones subsequently reconnect. After recovery, `BLUETOOTH_serviceState` may still display `Shutdown`, which the daemon does not use.

- When AllPlay still requests Bluetooth enabled, front selection is permitted, and BlueZ explicitly finds no available controllers, rootd checks direct-connected hardware, firmware, `bluez-qca` selectors, and front markers. Service mode must be explicitly disabled, the vehicle must be in park gear with zero vehicle speed, the receiver must be idle, with no searches, pending switches, or wake freezes. It must also confirm power is off, both services are `down`, and `com.tesla.BluetoothStack` has no owner. Do not operate when critical states are unknown.
- Request factory `bt-power btdon` only when two consecutive checks spaced 5 to 10 seconds apart satisfy conditions. Do not repeat stack switches, power-cycle actively, or modify pairing libraries. Leave confirmation of recovery to conventional controller selection and broadcasting flows. Wait at least 120 seconds before re-sampling after the initial request, making at most two requests. Reset counts when front direct connection resumes broadcasting or when the user disables Bluetooth.
- Run locally `ctest -R '^rootd-front-guard$' --output-on-failure`, covering service mode, service startup phases, status read failures, sample expirations, and retry limits. During actual vehicle re-testing, keep AllPlay Bluetooth enabled in park gear and zero vehicle speed, confirming power is not replenished inside service mode. If the factory does not auto-power on after exit, check for logs of `requesting btdon`, front controller re-selection, broadcast resumption, and phone reconnection. Separately confirm that disabling AllPlay Bluetooth does not trigger this. Manual power-on is verified on actual vehicles, while automatic recovery awaits verification.

#### Factory Front BlueZ BCM

BCM4349B1 in Spinach export records is managed by factory `btattach` and `btd stack-bluez`. All four records of active phone pairing exhibited the same device being blocked, Wireless iAP authorization failure, and disconnection after BlueZ established binding. Logs also showed default proxies switching from factory to AllPlay. Records are insufficient to prove which specific factory rule triggers cleanup, nor do they cover new factory active pairing.

- Enabled based on `bluez-bcm` returned by `bt-type` and front controller ownership, retaining existing automatic card selection. No need to fix head unit versions, models, hardware version strings, or HCI indices. The factory front end provides BlueZ directly without switching stacks or executing QCA version queries or patch recovery. `--check-bluetooth` shows `stack=bluez-bcm pairing=native`, and `--check-front-firmware` returns 2 marked as `not_applicable`.
- AllPlay registers CarPlay and iAP services only, retaining factory default pairing proxies. Cross-reference factory front and BlueZ controller addresses before requesting phone connection modes. Respect factory rejections, revoking modes only when requests succeed and identities still match. Device block states, pairing deletions, or factory service pauses are not cleared.
- Selecting "Pair New Phone" in AllPlay settings invokes searches via factory `/BluetoothStack` and calls `pairDevice` once for the original ID selected by the user. Wait for factory `devicePaired` to align with BlueZ's `Paired`, `Bonded`, and unblocked states. Wait at least 1.5 seconds after initial confirmation, re-checking after search stops. End the round without re-initiating pairings if binding is revoked, devices disappear, or services change.
- Locally simulate controller renumbering, factory service restarts, delayed confirmation, and brief post-binding cleanup using isolated D-Bus. On-vehicle coexistence still needs verification while parked. Keep phones on Bluetooth settings pages, initiate pairing from head units, and confirm via factory prompts. Check `logs/bluetooth.log`, `logs/rootd.log`, factory pairing records, iAP2, screen projection, calls, and media reconnection. Existing pairings can be verified directly for reconnection without pre-clearing pairing libraries.

#### On-Vehicle Verification

When in park gear and vehicle speed is zero, perform a read-only check of controllers using the newly built `allplay-rootd`. This command can coexist with running daemons without starting services, publishing states, or initiating searches. Exit code 0 indicates a matching controller exists, 1 indicates none, 2 indicates parameter error, and 3 indicates inability to reliably verify. iAP2 must still be verified after finding controllers.

```sh
ALLPLAY_BT_ADAPTER=auto  ./allplay-rootd --check-bluetooth
ALLPLAY_BT_ADAPTER=front ./allplay-rootd --check-bluetooth
ALLPLAY_BT_ADAPTER=rear  ./allplay-rootd --check-bluetooth
```

On CN 2026.26.200.11 TCU actual vehicles, the front runs `stack-synergy tcu`, factory search is available, and pairing records with the same iPhone as the rear are retained. Prior to switching, BlueZ lists only rear `hci0`, and the three checks above return 0, 1, and 0 in order. When older scripts temporarily replaced `bt-type`, XPin rejections caused them to mistakenly enter `stack-lgit`; directly running `btattach` resulted in TCU serial access being rejected by AppArmor. The same switching is now completed by the rootd steps above, dispensing with the old `bluez-on` flow.

On 2026-12-24 on a 200.11 TCU actual vehicle, switching was verified via equivalent manual steps: XPin exceptions were successfully imported, and after setting only the four helper profiles above to complain, `bt-type` returned `bluez-tcu`, `sv restart btd` produced `hci1` with an address matching the factory front `adapterAddress`, and `ALLPLAY_BT_ADAPTER=front --check-bluetooth` returned `hci1 (front, BR/EDR)`; at the time, the older `auto` version selected the actively connecting rear `hci0`. Settings page re-pairing, iAP2, and wireless projection still need verification after starting the new rootd.

1. Read-only cross-check startup parameters of both `btd` processes, `/var/run/btd/bt-front`, and `/var/run/btd-rear/bt-rear`. Compare factory addresses on both sides with BlueZ controller addresses. When only the rear matches, check whether `native front Bluetooth address has no matching BlueZ Adapter1` appears in logs.
2. In park gear, zero vehicle speed, and front idle, start the daemon with `ALLPLAY_BT_ADAPTER=auto` and enable CarPlay Bluetooth. When the front end is already in BlueZ, it should directly record `selected hciN (front, BR/EDR)`. When the front needs switching and conditions are met, switch logs should appear first. When both sides are available, even if the rear already has an iAP connection, read-only checks for `auto` and `front` should return the same front HCI, while `rear` continues returning the rear. Afterward, verify front identifiers in settings pages, actual search results, phone confirmations, iAP2 connections, and wireless projection. Successful factory phone pairing proves only that general Bluetooth pairing works. Post-switch front BlueZ pairing libraries are independent, requiring re-pairing the first time.
3. Verify vehicle calls, rear headphones, and existing phone reconnections. BlueZ default pairing proxies are global; check whether factory device pairing on the other side is affected. After verification, restart the head unit to restore Synergy; disabling CarPlay Bluetooth itself does not restore the front factory protocol stack.### Hotspots

After a standalone TCU restart, the factory build may still report `SapEnabled=true`, in which case iAP2 waits for the hotspot to recover. When CarPlay Bluetooth is already enabled, the receiver is idle, there are no searches or pending operations, and no available hotspot interface is found for 100 consecutive seconds, additionally query `tcuctl hostapd is-beaconing`. Only when it explicitly returns `no` and the check switch is still enabled, toggle it once via ConnMan. Query failures, disabled switches, or existing sessions are skipped. During acceptance, check for `TCU hotspot: one-time restart request`, interface re-selection, actual broadcasting, and iAP2 reconnection.

Hotspot switches are selected by `rootd` based on hardware. When `TCU0001:00` is detected, prioritize using the factory ConnMan's `ToggleSap`, `SapEnabled`, and the original retry flow. On 200.11, identify the hotspot via VLAN 22 of `eth0`. Pause operations when platform information is unreadable. Probe onboard Wi-Fi only after confirming the absence of a TCU, independent of vehicle model or firmware version.

**Preserve Wi-Fi selection after wakeup.** On 200.11, if the TCU hotspot reconnects before Wi-Fi, the factory `WifiManager::wifiDependencyChanged()` disables Wi-Fi because SAP is enabled while STA is not yet connected. When the hotspot needs to be restored before sleep, `rootd` publishes `/usr/tesla/UI/apps/AllPlayView/wifi.resume` upon detecting an actual wakeup, following the original 5-second hotspot recovery timing. This temporary file contains only the boot clock timestamp and version, using the same write lock as the hotspot snapshot. The factory QtCar configuration allows reading the application directory, but 200.11 rejects directly reading new files under `/run`. Recovery retries refresh the timestamp, and a single-file flag is valid for a maximum of 30 seconds. Revoke the flag upon manual hotspot operations, completion of the recovery observation, or process exit.

The [UI plugin](src/plugin/qtcar_wifi_resume.cpp) checks the flag every 100 milliseconds. Only when the factory-saved `LINK_wifiUserSelectedEnabled` is a valid truthy value, temporarily route the parked SAP branch through the factory path that keeps Wi-Fi unchanged. After verifying the host Build ID, function ownership, size, and instructions, the plugin modifies only a one-byte test mask in that branch. `setWifiEnabled`, shared by manual switches and other strategies, remains unchanged. Restore when the user selection is turned off, the value becomes invalid, or the flag expires. Retain factory behavior when verification fails. The plugin does not issue Wi-Fi switch requests.

For offline testing, specify `-DALLPLAY_TEST_QTCAR_GUI=<matching libQtCarGUI.so.1.0.0>` and run `ctest -R '^qtcar-wifi-resume$' --output-on-failure`. Cover user selection enabled, disabled, and unknown states, manual shutdown during the recovery period, snapshot expiration, write lock loss, instruction mismatch, and restoration. When the 200.11 simulation environment remains connected and replays the recovery flag, verify that the QtCar logs sequentially show `[AllPlayWifi] SAP auto-off guarded` and `restored`. To prevent SSH from disconnecting along with Wi-Fi during tests, test actual sleep when an independent debug connection is available, checking user selection, hotspot recovery, STA reconnection, and manual switches before and after wakeup respectively.

For the onboard branch, see [rootd_ap.c](src/rootd/rootd_ap.c). Keep the vehicle Wi-Fi enabled, find the single managed interface via `iw dev`, and check STA and AP concurrency capabilities on the same wireless card. When already connected, use only the current Wi-Fi channel; fall back to `iw dev wlan0 link` to verify the actual frequency if the channel is missing. Skip disabled channels, those prohibiting active transmission, and radar-detected channels. If the wireless driver is not loaded, an AP already exists, interface names conflict, or conditions are not met, abort startup without closing the existing connection or calling `ToggleSap` (which requires a bridge).

Measured on 2026.2.11, when BCM4359's bcmdhd 1.363.71 directly creates an `__ap` interface, broadcast startup times out after about 10 seconds, and deletion results in `timeout in waiting IF_DEL event`. Even if there are no active P2P groups, subsequent creations may still report `Multi p2p not supported`. Only when bcmdhd is loaded and `/var/lib/wifi-bt-module-name` is `BCM4359`, first build the standalone interface as managed, and let wpa_supplicant switch it to AP. When shutting down, first revoke the temporary network, then set the proprietary interface to down, switch back to `__ap`, and delete it. Re-verify interface ownership upon every switch. When driver residues exist, the system Wi-Fi reset disconnects the original connection; the program does not reset automatically.

The standalone interface `allplayap0` must belong to the same phy as the original interface and have a different MAC address. Disable IPv6 exclusively on this interface, and use the system wpa_supplicant D-Bus interface to create a temporary WPA2-PSK network. Hotspot name and password are taken from ConnMan's `SapSsid` and `SapPwd`; do not start the hotspot if parameters are invalid. iAP2 and the settings page use the values from this startup. Publish `/run/allplay-rootd.hotspot` only when wpa_supplicant confirms the current network is ready, DHCP is running, and the AP interface, index, IPv4, and prefix reported by the kernel all match. The receiver checks new connections against this snapshot, which does not contain the hotspot name and password.

Exclude subnets overlapping with existing routes in order from `192.168.247.0/29` to `192.168.240.0/29`. The head unit uses .1, and the built-in DHCP assigns .2 to .6 exclusively on the new interface. Require the FORWARD default policy to be DROP. Dedicated input and output chains first allow DHCP, while CarPlay reuses existing per-interface allow rules. DHCP responds to clients only after the hotspot is published and the first round of shared state checks is completed.

In Spinach real vehicles, the end of the INPUT chain sequentially rejects UDP, TCP, and all remaining protocols. Appending entry points after these rules causes phones to associate yet fail to acquire an IP, while the dedicated chain's DHCP counter remains zero. [rootd_ap_filter.c](src/rootd/rootd_ap_filter.c) inserts the `allplayap0` entry point before those three trailing rules only when they are fully matched, preserving the preceding interface restrictions and INVALID drop rules. Other layouts continue to be appended in the traditional manner. When closing the hotspot, precisely delete entry points by interface and target chain.

When handing over the onboard hotspot to iAP2, use `iw dev allplayap0 info` to read the actual primary channel, verifying interface name, index, AP type, and frequency. Only under the BCM4359 managed creation path, if interface information is valid but the channel line is missing, read `wl -i allplayap0 channel`, requiring the current channel and target channel to be identical and valid. Center frequency, original Wi-Fi channel, or startup candidate values cannot be used as substitutes. Postpone handover and retry when a valid primary channel cannot be read. The TCU continues to use the original value 0. The Wi-Fi configuration (`0x5703`) and session start request (`0x4301`) are taken from the same configuration, with the latter carrying the current hotspot IPv4 and receiver port. Logs record only the channel, security type, and local endpoint, omitting the hotspot name, password, or raw packets.

During BCM4359 acceptance, `iw dev allplayap0 station dump` may be empty. Cross-check using `wl -i allplayap0 assoclist` and wpa_supplicant's `AP-STA-CONNECTED`. On 2026.2.11, first verify the wireless backend, then switch to the registered interface run package of `7269a1f`. The original hotspot interface has been released; after reconstruction, the original Wi-Fi and standalone hotspot are online simultaneously on channel 149, and the phone automatically reconnects, acquires a lease, and establishes a TCP 7000 session. The receiver negotiates to `1188×1028`, crops 8 pixels each from the right and bottom locally, and preserves the `1180×1020` display and touch areas. Within two minutes, the display logs frequently show `visible=1 state=video` and non-zero frames, and the worker process does not restart.

This verification reuses the pre-loaded AllPlayView. The new plugin passes in-package symbol checks, and `qtcar-optional` passes independently on the target machine's QtCore. Neither of the two target methods and properties hit string checks in the UI library; actual object lookup results, panel recovery, and card exit still need to be verified after normally loading the new module. The run package and backup are located in the head unit's temporary directory; persistence across reboots is not verified.

During troubleshooting, compare the hotspot snapshot, `iw` primary channel, and two iAP2 logs. Stage 5 only indicates that an attempt to send a start request was made. Additionally check whether the phone has connected, initiated a TCP connection to port 7000, and whether the receiver has entered screen mirroring and is displaying non-zero frames. HTTP 200 received by the browser only verifies that the port is reachable. Testing `rootd-iap2` decodes two types of messages from the simulated phone side, while `rootd-ap` covers primary channel changes, interface replacements, and error frequencies.

Revoke resources created this time upon shutdown, exit, or startup failure; sleep recovery and interface loss inherit the hotspot retry logic. `/run/allplay-rootd.board-ap` records only the interface index; after abnormal reboots, verify the interface name, index, and alias before cleaning up legacy interfaces and dedicated rules. Preserve the environment when flag conflicts occur to avoid deleting interfaces of other services.

Run locally: `ctest -R '^(rootd-(ap.*|wifi|firewall|sim-share)|hotspot.*)$' --output-on-failure`. During real-vehicle acceptance, first provide Wi-Fi to the head unit using a first phone, then enable the hotspot via the settings page; connect a second phone and verify DHCP, CarPlay, and the original connection. After turning off the hotspot, confirm that the original Wi-Fi is still online and the standalone interface and dedicated chains have been removed. TCU cars should continue using the factory hotspot without `allplayap0` appearing.

Both snapshot files are held under lock by root and published with `0640` permissions. The settings page displays the Bluetooth controller and hotspot interfaces and IPs beneath the switches, showing red text when devices are not found or the hotspot remains unready.

### Hotspot Shared SIM Data

Enable sharing in "Advanced Features", or run `allplay-rootd --request sim-share on` as root. Disable using `sim-share off`. Sharing is independent of Bluetooth and will not proactively turn on the Wi-Fi hotspot. Revoke forwarding when the hotspot is turned off or the cellular link is interrupted; the current process retains the switch intent and re-configures once the link is ready. Default to disabled after restarting `rootd`.

[rootd_sim_share.c](src/rootd/rootd_sim_share.c) first confirms that the hotspot is available and that the default route of the 200.11 `cellular` table goes through `eth0.2` (VLAN 20, address `192.168.20.2`, gateway `192.168.20.1`). [rootd_wifi.c](src/rootd/rootd_wifi.c) verifies that the hotspot on the TCU platform belongs to VLAN 22 of `eth0`. Do not enable sharing when platform information is ambiguous.

**TCU Hotspot.** In the 200.11 simulation environment, the TCU's DHCP assigns gateway and DNS `192.168.22.1`, while the head unit's `192.168.22.2` is used for CarPlay. Preserve factory DHCP during sharing; do not add policy routes and NAT on the head unit. First confirm from `tcuctl hostapd help` that the firmware provides sharing commands, then sequentially invoke `tcuctl hostapd start-tether` and `tcuctl hostapd internet 1`. Each control command has an execution time limit, and success is confirmed only when it exits successfully and replies with a standalone `ok`. Display a configuration anomaly when capabilities are missing or commands fail. Do not repeatedly start the same hotspot when it remains continuously online.

When turning off sharing, switching hotspots, losing the cellular link, or exiting normally, sequentially invoke `tcuctl hostapd internet 0` and `tcuctl hostapd stop-tether`, still attempting to stop forwarding even if the preceding step fails. Record items pending cleanup in `/run/allplay-rootd.sim-share.rules` before each enable operation. v2 records only TCU operations, while v1 is reserved for head unit forwarding rules. Roll back based on records upon failure or timeout; unconfirmed cleanup operations are left for retries, and abnormal exits trigger restoration upon the next startup. Sharing enabled by other services will not be proactively closed when there are no records.

**Onboard Hotspot.** The head unit checks that IPv4 forwarding on both ends is enabled. Policy rules with priority 18220 match the current hotspot input and source subnet simultaneously. Append only restricted `FORWARD` and `POSTROUTING` rules, excluding private destination addresses such as the in-vehicle network, and allow only established and related connection reply packets. Do not modify the main routing table, global forwarding switch, or existing rules.

The onboard hotspot can coexist with the head unit Wi-Fi default route. After adding policy routing, first use `ip -4 route get` to simulate the route to the public DNS when the first lease address enters from `allplayap0`, without sending data packets. Install NAT and forwarding rules only after confirming forwarding through the cellular gateway and `eth0.2`, re-verifying every 15 seconds during runtime. If a Wi-Fi egress, link failure, or installation failure is detected, revoke sharing and continue providing local connections. The TCU does not execute this extra query.

The onboard DHCP assigns the hotspot gateway and public DNS (1.1.1.1, 8.8.8.8) only when sharing is active. The lease term is 180 seconds, with a recommended initial renewal time of 30 seconds. Immediately revoke forwarding after turning off sharing; client routes and DNS are updated after re-acquiring leases. During acceptance, keep the head unit connected to another phone's Wi-Fi, turn off the test phone's own cellular data, and check the sharing switch, disconnection recovery, and whether the original Wi-Fi default route remains unchanged.

Status snapshot v4 adds sharing status to the end of v3. The new settings page displays this item as unavailable when reading v1–v3. Hotspot names and passwords are passed on-demand via independent local sockets; `rootd` verifies the settings page's UID and executable file before returning current hotspot credentials. Neither item is written to status snapshots, rule records, or logs. Turning off sharing, hotspot failure, or exiting the settings page clears the display cache.

"Sharing Active" indicates that the TCU has confirmed the two enable commands or the onboard hotspot has been configured for forwarding. On 2026-12-27 in the 200.11 simulation environment, after manually executing the two TCU enable commands, both phones and computers can access the internet. Computers acquire gateway `192.168.22.1` via DHCP, binding hotspot addresses to access HTTPS returns 200, and the head unit's original forwarding and NAT counters remain zero. This verification covers factory enable commands only.

After a full package upgrade, first confirm that sharing is disabled by default. Turn on sharing and keep automatic acquisition of IP and DNS enabled. Wireless CarPlay iPhones can click "Check for Internet Access" in wireless LAN details. Temporarily turn off the phone's own cellular data and verify internet connectivity using the new webpage. Access the new webpage again after turning off sharing to confirm that external internet is disconnected while local CarPlay remains usable. Turn on again and verify hotspot reconstruction, cellular link recovery, and cleanup after normal process exit. Restore phone cellular data after testing.

Execute `ctest -R 'rootd-(sim-share|control|state|firewall)' --output-on-failure` in the test build directory to verify rule scopes, failure rollbacks, and status protocols. For settings page tests, see [test_carplay_view.py](tests/test_carplay_view.py), using simulated hotspot information.### Blocking OTA Updates and Installation Schedule Popups

[rootd](src/rootd/allplay_rootd.c) clears mounts left behind by abnormal exits when starting up. After the control service is ready and reads the previous Bluetooth and hotspot states, it attempts to enable `va-block` once, temporarily overriding the local resolution of `va.tesla.cn`, and immediately publishes the actual mount state. If it fails, it logs the error and continues starting up. Once manually closed, reopening the interface or waking the vehicle will not re-enable it. The background service revokes the mount when exiting, and restores the default enabled state on the next startup.

When an update package has been downloaded, the vehicle system can still pop up the installation schedule window on its own. [AllPlayView](src/plugin/layout_controller.cpp), after binding the center console screen, reads the switch state forwarded from [carplay-view](src/view/carplay_view.c) to the [rootd state snapshot](src/rootd/rootd_state.c) via X11's `_ALLPLAY_OTA_V1`, without needing to connect a phone or keep AllPlay in the foreground. The firmware's QtCar AppArmor profile does not permit plugins to read `/run/allplay-rootd.state`, so the plugin only uses this fallback channel and no longer reads the snapshot directly, avoiding AppArmor DENIED audits triggered by periodic polling. The display process rereads the snapshot every 400 milliseconds, providing a timestamped enabled state only when `va_block` is confirmed to be 1. The plugin verifies whether the window still holds touch selection rights, and ignores timestamps older than 2 seconds; if no state is received or the state has expired, it treats it as unknown and does not block the popup. The popup is blocked only when this forwarding confirms it is enabled, and QtCar confirms it is not scheduled and closing is permitted. This channel only affects the UI and does not send switch commands to the background.

On CN 2026.26.200.11 and 2026.2.11, `SoftwareUpdateManager::checkForStagedIndicatorFile()` returns `void`. [Normal update filtering](src/plugin/staged_update.cpp) applies to `checkSentinelFileName(std::string)` which it calls twice. It preserves the factory parsing, only converting a return value of `1` to `0`. This way, after `zen-updater`'s normal updates are hidden, QtCar will still continue checking `gadget-updater`. Map updates (`2`) and other return values remain unchanged. The plugin does not modify installation packages, sentinel files, installation plans, or automatic update preferences.

Filtering is enabled only when the switch is active, closing is permitted, no installation is scheduled, and neither the software nor the gateway is in the process of installing. Both versions require `GUI_softwareUpdateScheduled` to be explicitly false. The plugin checks for the independent auto-schedule flag `GUI_softwareUpdateAutoScheduled` at runtime. If not found, it judges the scheduling status based solely on the former. If found, it also requires the auto-schedule flag to be explicitly false; if the value is invalid or true, the factory behavior is preserved.

If updates already exist before the plugin binds, enabling filtering will trigger a factory rescan. After filtering regular updates, closing the switch, forwarding expiration, changing protection conditions, or normally unloading the view, the filter is revoked first, and then rescanned according to the current file. QtCar updates `GUI_softwareUpdateAvailable` and `GUI_mapUpdateAvailable` accordingly. The software settings page and update statuses published by `CenterDisplayServiceDataPublisher` are also affected.

When opening "Controls → Software", `VersionInfoAndReleaseNotes::onAboutControlsPanelShown()` automatically determines whether to request `check_for_firmware_update`. When filtering is enabled, `shouldRequestCurrentServiceFirmare()` (original firmware spelling) returns `false`, skipping the request and check animation while refreshing the local version number as usual. When closed and the page is reopened, it follows the factory judgment. The plugin does not modify the last check time, nor does it forge server responses. 200.11 records the time after receiving a 200 or 304 response. When a valid time already exists, it requires more than 24 hours to pass and other conditions to be met before requesting again when opening the page.

`startupChecks()` triggered by center console power-on and periodic callbacks, as well as `stagedFolderChanged()` triggered by directory changes, both read local updates through the aforementioned scanning. 200.11 additionally has `automaticallyScheduleOTA()` handling automatic scheduling. The independently running `zen-updater`, `gadget-updater`, and server pushes do not pass through the software page judgment and cannot guarantee that the background stops downloading based on this.

The three build configurations (`default`, `2026.2.11`, `2026.2.11-full`) share the [symbol lookup logic](src/plugin/qtcar_update_checks.cpp), still verifying the host Build ID according to their respective configurations. When first enabled, the plugin searches for the `DT_JMPREL` entries of the two functions in the verified `libQtCarGUI` using their full C++ symbol names and caches the results. Function addresses come from the dynamic symbol table, and binding positions come from the relocation table. The plugin requires immediate binding, that the original function resides in the code segment, that the binding slot resides in the RELRO section, and that it currently points to the original function. If symbols are missing, matches are not unique, addresses do not match, or writing fails, factory behavior is preserved only for the corresponding check without falling back to a fixed offset. Both are restored if the switch state is unknown.

`SoftwareUpdateManager::checkNeedToConfirmNewUpdate()` checks `GUI_suppressSoftwareUpdatePopup` before parking auto-reminders. Factory scans may clear this flag; the plugin synchronizes it after rescanning and rechecks the switch in existing Qt timers approximately every 250 milliseconds. When closed or uninstalled, it only restores the reminder flags set by the current view.

When shifting into P gear, `SoftwareUpdateManager::gearChanged()` may also directly open the scheduling window. `popupWillShow` is emitted during base class construction, at which point it only subscribes to name and visibility changes. The factory template `SoftwareUpdateSchedulerPopup` names its instance `SoftwareUpdateScheduler` after creating child controls and before the initial layout. The plugin synchronizes checking in `viewNameChanged` whether the type of the active popup is precisely `SoftwareUpdatePopup`, and confirms the presence of `InstallNowButton`, `ScheduleButton`, and the `dismiss()` slot. If blocking conditions are met, it immediately calls `show(false)`, and re-checks even if redisplayed. Installation countdowns, failure prompts, and auto-schedule reminders use other types.

The factory connects close callbacks only after template construction returns. The plugin uses high-priority Qt events in the next round to recheck the switch, forced state, and schedule state, and then calls the native `dismiss()` to release the popup and touch focus. Visibility is restored if conditions change or the factory refuses to close. When binding, the plugin cross-checks existing windows by instance name and template name. If other firmwares lack signals or delay button creation, re-checks will still occur in the event loop, though they might miss the first frame.

The top bar's `ScheduleStatusBarItem` uses the same `ButtonView` to display alarms and download arrows. The plugin preferentially locates direct buttons by name in the current top bar's `StatusBarNearLayout`, and can also search via the `SCHEDULE_statusIcon` data source bound to `StatusIcon`. Icons 1 and 2 represent unscheduled and scheduled alarms respectively. If the forced state is temporarily unknown, the alarm is hidden only if `GUI_softwareUpdateAvailable` is explicitly true, while the popup is still retained. Icons 3 and 4 represent downloading and waiting for Wi-Fi, and are hidden only when the update is dismissable and both map and game update flags are false. Forced updates, schedule management interfaces, and installation countdowns remain unchanged.

When upgrading, replace `carplay-view` and `libAllPlayView.so` together, and confirm that the vehicle interface has loaded the new plugin. Check `[AllPlayOTA]` in `/tmp/allplay-tesla/media.log`. It records `viewer ready` when the display process starts, and records the switch source, icon number, forced state, button visibility, and popup blocking decisions when the plugin reports changes. The plugin now only accepts `source=viewer` forwarded by the display process, with `button=missing` indicating the target button was not found. During isolation validation, retain the two-layer container of the top bar, let the display process read simulated states, confirm that buttons can be hidden and restored when forwarding is available, and confirm that the plugin process does not read `/run/allplay-rootd.state`.

Monitor icon indices and button visibility changes themselves, using `QPointer` to track button rebuilding. When unblocking or uninstalling the plugin, restore display according to factory rules only for buttons hidden by itself, requiring the current icon index to be greater than zero and the control panel not to be open. During isolation validation, register `ScheduleStatusBarItem` in the factory `StatusBarView`, toggle update states and blocking switches, and check touch hits at button centers using `DisplayDevice::viewAtPoint`. It is also necessary to verify that unblocking after an update finishes does not leave behind blank buttons.

Run `ctest --test-dir build/tests -R '^(update-prompt|rootd-(state|domain|rebootguard|control)|allplay-layout|plugin-entry)$' --output-on-failure` to check switches and recognition conditions. For offline validation, specify `-DALLPLAY_TEST_QTCAR_GUI=/path/to/libQtCarGUI.so.1.0.0` for each build configuration, compile `test-qtcar-update-checks`, and run `ctest --test-dir build/tests -R '^qtcar-update-checks$' -V`. This test checks the Build ID and two bindings in a memory copy, simulating a missing symbol and missing RELRO respectively, without executing firmware code.

`tests/test_allplay_native.sh --qtcar` creates two test flags in the container's independent `/var/spool` memory disk, and verifies regular updates, map fallbacks, close switches, and resweeps after forwarding expiration in both directories using 200.11 factory startup checks and directory change callbacks. Software page tests call factory page display callbacks, using counters instead of network requests, checking behavior when repeatedly opening pages, closing switches, and forwarding expiration. The test also loads factory scheduling window templates, skips the completion callback for reading vehicle update information, checks that windows are not visible upon initial layout and redisplay before processing any Qt events, and then checks that the factory popup has exited and touch hits have recovered.

### Blocking Cloud Rboot Tasks

When "Block OTA Updates" is enabled, [rootd_rebootguard.c](src/rootd/rootd_rebootguard.c) also intercepts Odin's cloud Rboot task `PROC_ICE_X_REBOOT`. It bind mounts `/tmp/PROC_ICE_X_REBOOT.py` (included in the package as [special/legacy/PROC_ICE_X_REBOOT.py](special/legacy/PROC_ICE_X_REBOOT.py)) to `/opt/odin/odin_bundle/odin_bundle/networks/Common/tasks/PROC_ICE_X_REBOOT.py`, and requires the replacement file to be executable (0755). The replacement task's `enter.start.connection` is changed from `RebootCid.reboot` to `exit.exit`, `metadata.remote_principals` is emptied (removing `odin-software-update-management-system` and `odin-research-and-development-level1`), and `local_principals` remains `['odin-service-repair-and-maintenance']`. Therefore, as soon as the task enters, it reaches the exit node and ends with exit code 0, without executing `cid.RebootCid` or calling `/sbin/reboot`.

When first enabled, the original task is backed up to `/tmp/PROC_ICE_X_REBOOT.py.orig`. The XPin exceptions list content consists of `## XPin Exceptions List` plus `inherit /tmp/PROC_ICE_X_REBOOT.py`, written to `<root_base>/rebootguard.xpin` and then imported via `XPIN_IOC_ADD_EXCEPTIONS`; duplicate imports resulting in `EINPROGRESS`/`EALREADY` are treated as successful, and it is skipped if there is no XPin kernel; after successful import, `/sys/kernel/security/xpin/exceptions` displays as `inherit /PROC_ICE_X_REBOOT.py` based on the tmpfs root. After successful installation, execute `sv -w 10 restart /etc/sv/odin-engine` to make Odin reload the task graph. When closing, perform `umount2(MNT_DETACH | UMOUNT_NOFOLLOW)` on the target path and restart odin-engine, making the original task visible again; the `/tmp` replacement file, `.orig`, and XPin exceptions are retained. Restarting the vehicle is not required here. Re-enabling after closing will remount and restart odin-engine again.

Every `set_va_block()` call first checks existing mounts, replacement contents, and backups: if it is already the current replacement, it skips idempotently without repeatedly restarting odin-engine; if contents change, or mount/umount has completed but the restart failed, a pending-restart flag is retained and retried on the next call. When rootd exits, it follows the existing `va.tesla.cn` hosts cleanup, but does not revoke the bind mount of `PROC_ICE_X_REBOOT`; when started next time with blocking enabled by default, it will validate and directly reuse that mount. The log prefix is `allplay-rootd: rebootguard:`, successful enabling is logged as `enabled: intercepting Odin PROC_ICE_X_REBOOT`, and closing as `disabled: restored the original Odin PROC_ICE_X_REBOOT task`.

`test_rootd_rebootguard` uses hard links to simulate bind mounts, covering idempotent enablement, EALREADY exceptions, mount or unmount failures, replacement content changes, restart failure retries, not overwriting the single original when backups are missing, and restoring the original task after closing.

### Lifting Service Mode Geofencing

`VehicleUtils::isServiceModeAllowedOutsideGeofence()` in 2026.26.200.11 returns `false` in the CN region, which blocks access to the service mode entry point. It is exported by two shared libraries: the virtual address (VA) of the symbol in `libQtCarGUI.so.1.0.0` is `0x3cf00d0`, and in `libQtCarVAPI.so.1.0.0` it is `0x73e8d0`; for 2026.2.11, these correspond to `0x38aef40` and `0x629fc0`. Both GUI call instructions bind to this symbol via the same `DT_JMPREL` entry of type `R_X86_64_JUMP_SLOT`, and cannot be modified by sharing library name or function entry address. After dynamic symbol resolution, this slot may point to either the GUI or VAPI implementation; regardless of which implementation resolution selects, replacing the slot intercepts all calls. VAPI itself does not contain relocation entries for calling this function.

This follows the OTA symbol binding method: [qtcar_geofence.cpp](src/plugin/qtcar_geofence.cpp) traverses the `DT_JMPREL` of loaded objects in the verified QtCarGUI process, requiring immediate binding, `DT_PLTREL` to be `DT_RELA`, the symbol to be the full C++ name `_ZN12VehicleUtils35isServiceModeAllowedOutsideGeofenceEv` and to be a code segment function, with the binding slot located in the RELRO section. The slot VA for 200.11 is `0x533d3e8`, and for 2026.2.11 it is `0x48efd28`, both used solely for verification; the implementation does not read function entry bytes, compare function sizes, or hardcode these addresses. At runtime, `dladdr()` is used to confirm the exported symbol name currently pointed to by the slot, maintaining compatibility with both implementation sources; if symbols, binding slots, or current targets do not match, the hook is not enabled.

When enabled, [geofence_filter.cpp](src/plugin/geofence_filter.cpp) temporarily opens RELRO write permissions using `mprotect`, and then uses an atomic compare-and-swap to change the slot to a wrapper within the plugin that always returns `true`; when closing the switch or destroying the controller, it writes back the original target, with multiple views sharing a reference count. If write permissions cannot be obtained during restoration, `dlopen(..., RTLD_NOLOAD)` is used to retain the plugin still referenced by the slot. This implementation does not modify executable code pages, nor does it depend on the function layouts of 200.11/2026.2.11. If replacing any slot fails midway during enablement, previously modified slots are written back to their original targets; rollback failures are marked in logs and retried in subsequent polls. If restoration fails upon closing, the slot is kept pointing to the plugin wrapper retained via `dlopen(..., RTLD_NOLOAD)` and retried, avoiding dangling pointers. Failures are logged to stderr, and factory checks continue to be used while not successfully installed.

A new line "Lift Service Mode Geofencing" is added to the end of "Advanced Features" on the settings page, saved by the `_ALLPLAY_GEOFENCE_V1` root property (a CARDINAL). When reading, it is enabled only if the value is `1`; missing, `0`, or other values are treated as disabled; the property persists until the current X session ends when the viewer is closed, and resets to disabled after the vehicle restarts. The plugin reads and synchronizes this via `allplay_read_geofence()` within the existing 250-millisecond update prompt polling, without reading the rootd snapshot or adding new settings process commands. When opened, the log is `[AllPlayGeofence] hook enabled, bindings=N`, and when closed, it is `[AllPlayGeofence] hook disabled`.

For offline validation, specify an additional `-DALLPLAY_TEST_QTCAR_VAPI=/path/to/libQtCarVAPI.so.1.0.0` for each build configuration, compile and run `test-qtcar-geofence`; it checks GUI's `DT_JMPREL` bindings, VAPI's lack of call bindings, and switch toggling of binding slots on a memory copy. The auto-recovery test in `test_carplay_view.py` covers the new switch's X property, state recovery after restarting the viewer, illegal properties, and ensuring overlapping areas of delayed controls are not falsely triggered. During live vehicle acceptance, first record that CN service mode entries are blocked when disabled, then turn on the switch to confirm access is possible, confirm entry restrictions recover after closing or uninstalling the view, and verify `[AllPlayGeofence]` related logs.

### Firewall

Local communication rules for CarPlay and DLNA are added only to the dedicated chain corresponding to the current hotspot interface, scoped by actual subnets and local addresses, with outbound traffic additionally restricted by receiver UID. When interfaces change, switches are closed, or during normal exit, the daemon revokes the rules added by this process.

SSDP multicast exclusively opens UDP 1900 with destination address `239.255.255.250`, and outbound source ports are also restricted to 1900. Unicast responses, HTTP control, and event notifications reuse existing hotspot unicast rules. Upgrading DLNA for the first time requires updating `allplay-rootd` and `carplay-allplay` together.

### CarPlay Video Decoding

[NativeVideo](src/receiver/native_video.cpp) verifies the kernel driver of `renderD128` and the VA-API driver returned by X11. It supports AMD's `amdgpu` paired with `radeonsi`, as well as Intel Atom's `i915` paired with `iHD` or `i965`. This compatibility only involves video processing; the QtCar configuration in the repository remains applicable only to the 2026.26.200.11 CN firmware on AMD models.

When the driver provides a decoding entry point for HEVC Main, and system FFmpeg supports HEVC VA-API, the receiver provides `hevcInfo` at the top level of `/info`. When the phone also proposes `hevc` in SETUP, the receiver adds it to `enabledFeatures`. Subsequent `/info` responses match this negotiation. The usage of these two fields references [Redline's actual test records](https://dashboard-docs.redline-labs.com/design/carplay-port.html#hevc-2026-08-02) and [xcertplay's capability declarations](https://github.com/shilapi/xcertplay/blob/master/shared/src/main/java/com/shilapi/xcertplay/airplay/AirPlayInfoPlist.kt).

When troubleshooting, first look for `Screen HEVC offered` in `media.log`, then confirm the configuration actually sent by the phone. Receiving `hvcC` indicates H.265, and receiving `avcC` indicates H.264. The appearance of `VAAPI HEVC active` or `VAAPI H.264 active` in the first-frame logs confirms that hardware decoding has produced frames.

When direct display fails, read back hardware-decoded frames first. After H.264 hardware decoding failure, software decoding can be recovered using original parameters and keyframes. After HEVC hardware decoding failure, the receiver closes the control connection once after the next `/feedback` response, allowing the phone to renegotiate H.264. Reconnection will interrupt current audio and video; whether it reconnects automatically depends on the phone. HEVC data will not be sent to the H.264 decoder before receiving a new `avcC`. Software decoding state for normal screen casting persists until the receiver process restarts. The parking player retains an independent VA-API reference and still requires hardware decoding.

In Linux test builds, the following three CTest checks can be run individually without a GPU. Generating sample clips requires the FFmpeg command-line tool with libx265.

```sh
ctest --test-dir build/tests -R '^(vaapi-device|screen-negotiation|screen-decoder)$' --output-on-failure
cmake --build build/tests --target test-native-video
python3 tests/test_allplay_gpu.py --wide --hevc build/tests/hevc.bin
```

On a target system equipped with matching drivers and an X11 display, verify 180 frames of direct display or read-back using the generated test program and sample clip. For testing H.264, remove `--hevc` from both generation and playback commands.

```sh
./test-native-video --wide --hevc hevc.bin
ALLPLAY_RENDER=download ./test-native-video --wide --hevc hevc.bin
### Simultaneous Flashing of Fullscreen, Settings Button, and Debug Box

QtCar monitors the AllPlay window via XDamage. The old version drew the video, buttons, and debug box onto the window sequentially, and the host would see all three disappear simultaneously if it took a screenshot after the first update. Checking only the screenshot after drawing ends makes it easy to miss this intermediate state.

[carplay-view](src/view/carplay_view.c) reuses an RGB Pixmap on the X server with the same dimensions as the window, which is rebuilt when the dimensions change. Both direct-render and pipeline video first composite the picture, blank areas, buttons, and debug box here, and then write to the window using a single `PictOpSrc`. The trade-off is one extra server-side copy per frame. Under static images, the debug box composites from the cached clean base map on every refresh, submitting only the upper-right region. In direct-render mode, when updating the buttons below the video independently, it only submits the area covered by the old and new buttons. Neither of these partial refreshes reads the shared video that the receiver might be modifying.

Run the following command in a Linux test environment equipped with `libxdamage1`. [Display Test](tests/test_carplay_view.py) uses `XDamageReportRawRectangles` to check that the simulated direct-render frame and the debug box refresh when static each trigger one window update, and confirms that modifying the shared video in advance does not change the debug box base map. This check is skipped if the library is missing.

```sh
xvfb-run -a -s '-screen 0 1920x1200x24' python3 tests/test_carplay_view.py build/tests/bin/carplay-view
```

### Version Compatibility

When upgrading, use the complete package from the same build and run `restart_media.sh`. rootd, the receiver, and the view require matching socket protocols and raw frame markers. `allplay-rootd` and `allplay_sched4.so` must also come from the same build, for reasons see [OFFSETS.md](OFFSETS.md).

## Code Structure

| Directory | Content |
| --- | --- |
| [core](core/) | CarPlay, AirPlay, and iAP2 protocol implementation |
| [src](src/) | Four executables, plugins, and shared interfaces and vehicle data processing in [src/common](src/common/) |
| [platform/posix](platform/posix/), [host](host/) | Network and media backends |
| [special](special/) | App bar injection and head unit startup scripts |
| [cmake](cmake/) | QtCar configuration files `qtcar.layout`, `qtcar.appbox`, and `qtcar.buildids` |
| [tests](tests/), [tools](tools/) | Tests and experimental tools |
| [third_party/AllPlay](third_party/AllPlay/) | Upstream versions, licenses, and third-party notices |

## Parked Video Protocols and Testing

Before the initial `SETUP` parameter, `/info` returns the local capabilities of the receiver. After negotiation, parked video continues to be declared only if this `enabledFeatures` includes `videoPlayback`. Other sessions use basic projection configurations while omitting the video additional feature bits, `videoPlaybackInfo`, `playbackCapabilities`, and video-specific display fields. HEVC, split-screen, and parking permissions are determined separately. Subsequent stream establishment and single-stream closure do not change the negotiation result, which is re-evaluated after the entire session ends.

On a real Spinach vehicle, an iPhone that has not negotiated parked video sends a session-level `TEARDOWN` immediately after `RECORD` upon receiving the complete video declaration. When verifying, compare `setup=feature negotiated=0` with the basic feature bits of `/info`, then confirm that subsequent `SETUP` establishes the iAP2 channel and screen stream, and that displayed frame counts continue to grow. For phones supporting parked video, check `negotiated=1` and `info=offered`; playback remains restricted by parking permissions. Run locally: `ctest -R '^(park_session|screen-negotiation|park_classic|park_routes)$' --output-on-failure`.

[DlnaService](src/receiver/dlna_service.cpp) reads the phone's IPv4 from the verified CarPlay session, checks the hotspot interface and parking permission, and then starts MediaRenderer. HTTP prioritizes TCP 8192 on the hotspot address; if there's a conflict, it is allocated by the system, and the SSDP announcement contains the actual port. Subscriptions and playback queues are destroyed after connection, hotspot, or permission changes. AirPlay and DLNA share the decoder; only the source of the current media can control that entry via the network.

[DlnaRenderer](src/receiver/dlna_renderer.cpp) provides AVTransport, RenderingControl, and ConnectionManager. It stages media upon receiving `SetAVTransportURI` and loads it upon receiving `Play`. It supports public network HTTP(S) standard ports, ports 4483, 8082, and 9305 of `bilivideo.cn` and `bilivideo.com` subdomains, as well as temporary HTTP(S) media sources provided by the currently paired phone on the hotspot. Local phone requests only allow the protocol specified by the initial address, the phone IP, and non-privileged ports, checking actual connection addresses one by one. DLNA does not reuse AirPlay proxy authentication information.

When receiving `bilibili://projection`, playback can only occur if DIDL-Lite simultaneously provides available standard HTTP video resources. The receiver will not send private protocols to the network loader. Failure logs include UPnP error codes, fixed reason classifications, and whether public network media resources were detected, without outputting the request body.

When troubleshooting TV projection, check `[DLNA] ready=1`, `ssdp_searches`, `http=description`, `http=SetAVTransportURI`, and `http=Play` in `media.log` in order. Device caches may omit the first few items. Control returning 200 indicates the command is accepted; successful playback also requires checking media loading, decoding, and display frame counts of `[ParkVideo]`.

[ParkProtocol](src/common/park_protocol.cpp) handles negotiation, queuing, player control, and status notifications. When the parking player is enabled, video, HLS, and Video V2 are added to the device's existing bitmaps, and bit 35 is additionally added for proxy-transmitted receivers. Vehicle permissions may still be false during the first read of `/info` after connection. Only real-time vehicle status and interface state can authorize playback; event receipts and media requests have no authority to change permissions. Exiting parking, session rebuilding, or changing entries cancels old resource requests.

[ParkClassic](src/common/park_classic.cpp) handles `/play`, `/rate`, `/scrub`, `/playback-info`, `/stop`, `/reverse`, and `/action` on the same verified and video-feature-negotiated CarPlay control connection. Reverse requests reuse this connection without creating a new independent generic AirPlay listening port.

[ParkHttp](src/receiver/park_http.cpp) handles HTTP(S), HLS manifests, and fragments. When the phone provides a valid proxy, [ParkProxy](src/receiver/park_proxy.cpp) routes requests to the verified phone. Phone loopback media addresses can only be accessed through this proxy. Custom protocols request the sender of the current entry through [ParkResourceChannel](src/common/park_resources.cpp); media data within a single response packet is up to 7 MiB, and manifests up to 1 MiB. Protected content decryption or offline cache playback is not implemented. Diagnostics only record address type, source classification, timestamp, and error code, without recording raw media addresses or proxy authentication values.

After running the full tests, you can execute the following regression checks individually in the Linux build environment. The last line is optional, using a self-provided plaintext H.264 MPEG-TS file to verify multi-level HLS parsing and software decoding. Video display for the official receiver still uses VA-API.

```sh
ctest --test-dir build/tests -R '^(dlna_|park_|iap_event|vehicle-inputs|rootd-firewall)' --output-on-failure
build/tests/tests/bin/test-park_http sample.ts
```

Keep the vehicle in Park with zero speed when retesting. Check the top-level and extended bits of `profile=info`, then look at `route=player` or `route=classic`, `queue_source`, `source=opened`, `prepared`, `display`, and frame counts in order. Only a newly created `stream_type=102` indicates audio has been observed; this alone does not mean the player has received video.