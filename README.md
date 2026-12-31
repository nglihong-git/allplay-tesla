<p align="center">
  <img src="assets/logo.png" width="128" alt="AllPlay Logo">
</p>

<h1 align="center">allplay-tesla</h1>

<p align="center">Use wireless CarPlay on your Tesla infotainment screen</p>

<p align="center">
  <a href="#features">Features</a> ·
  <a href="#preparation">Preparation</a> ·
  <a href="#installation">Installation</a> ·
  <a href="#usage">Usage</a> ·
  <a href="#faq">FAQ</a> ·
  <a href="DEVELOPMENT.md">Development Docs</a>
</p>

---

allplay-tesla runs directly on the car's head unit without any extra boxes or adapter devices. Once installed, an AllPlay icon will appear in the application launcher, and it will automatically connect when your iPhone is nearby.

<p align="center">
  <img src="assets/demo.gif" width="800" alt="AllPlay Real-vehicle Demo: Split-screen switch to full-screen navigation, track switching, turning camera display, and returning to split-screen after reversing ends">
</p>

> [!IMPORTANT]
>
> - **Vehicle Compatibility**: Currently compatible with the vast majority of AMD-based vehicles. **ATOM-based vehicles are not yet supported**.
> - **Applicable Firmware**: The default configuration is suitable for **AMD vehicles, CN version 2026.26.200.11**. For CN version 2026.26.300.12, use `-DALLPLAY_QTCAR_PROFILE=2026.26.300.12`, and see [cmake/2026.26.300.12](cmake/2026.26.300.12/) for configurations. For other versions, refer to [Adapting to Other Firmware](#adapting-to-other-firmware).
> - **Root Access**: Running this project requires root access on the head unit. **This project does not provide any method to obtain root access**.

## Features

- **Wireless Connection**: After pairing once, it automatically reconnects when the iPhone is close to the vehicle.
- **Full-Screen or Split-Screen**: Can fill the infotainment screen entirely or narrow down to the right side to display side-by-side with the native car UI, supporting two-finger gestures.
- **Automatic Screen Yielding**: Yields the screen during reversing, automatically narrows down when parking assistance or driver warnings appear, and restores the original layout afterwards.
- **Steering Wheel Controls**: Track switching, play and pause, answering and ending calls. Long press the voice button to summon Siri, short press retains the original car voice assistant.
- **In-Car Microphone**: Used for Siri and phone calls.
- **Vehicle Information**: Provides vehicle location, speed, battery level, and day/night mode to the iPhone for use by mapping apps and other applications.
- **Parked Video**: Supports AirPlay and DLNA. When in Park (P) and the vehicle is stationary, you can select AllPlay via the casting menu of compatible apps.

## AI-Assisted Development & Adaptation

The author encourages you to use AI to customize AllPlay to your liking, such as adjusting the split-screen layout, tailoring button actions, or developing new features you desire.

Even for the same vehicle model, hardware configurations may vary. When encountering compatibility issues, you can refer to the [AI Adaptation Guide](AI_AGENT_GUIDE.md) to let AI use runtime logs to locate issues and complete the adaptation.

```text
I am providing you with the method to obtain the head unit Root Shell: ..., strictly follow the steps in [AI_AGENT_GUIDE.md](https://github.com/XiaoMiku01/allplay-tesla/blob/main/AI_AGENT_GUIDE.md) to autonomously complete project adaptation, compilation, packaging, deployment, and verification within the authorized scope.
```

## Preparation

| Requirement | Description |
| ----------- | ----------- |
| Head Unit | AMD vehicle, CN build firmware 2026.26.200.11 |
| Root Access | Must be acquired by yourself; this project does not provide any acquisition methods |
| iPhone | Supports wireless CarPlay |
| Computer | macOS (with Docker installed) or Linux x86-64, used for compilation |
| Qt Header Files | Linux header files for Qt 4.8.7, must match the Qt version of the firmware |
| MFi Identity Files | Optional, automatically uses the chip if an available MFi chip is present on the head unit |

The Qt header files **must match the Qt version in the vehicle firmware**; version 2026.26.200.11 uses Qt 4.8.7. This project does not provide Qt header files, and you need to prepare them yourself.

If the AllPlay settings page indicates missing MFi identity, please prepare legally authorized `identity.pk8` and `certificate.p7b` files yourself, place them into the `identity/` directory at the project root, and repackage and deploy.

## Installation

### 1. Compilation

```sh
./scripts/build-ffmpeg.sh          # Only needs to be run once, downloads about 15 MB of source code
export QT4_INCLUDE=/path/to/qt4    # Qt header directory matching the firmware version, containing QtCore/QObject
./scripts/build.sh                # Outputs to build/release/ by default
```

For CN version 2026.26.300.12, append `-DALLPLAY_QTCAR_PROFILE=2026.26.300.12` to the command.

macOS will automatically use Docker; the first run requires an internet connection to download the toolchain. See [Development Docs](DEVELOPMENT.md) for more options.

### 2. Packaging

macOS:

```sh
mkdir -p dist
docker run --rm --platform linux/amd64 --network none \
    -v "$PWD:/src:ro" -v "$PWD/build/release:/build" -v "$PWD/dist:/dist" \
    --user "$(id -u):$(id -g)" local/allplay-tesla:native \
    cmake --install /build --prefix /dist/allplay-tesla
```

Linux:

```sh
cmake --install build/release --prefix dist/allplay-tesla
```

> [!WARNING]
> Do not share release packages containing MFi private keys.

### 3. Deploying to the Head Unit

Copy the entire `dist/allplay-tesla` directory to `/tmp/allplay-tesla` on the head unit; the path cannot be changed. Then run as root on the head unit:

```sh
/tmp/allplay-tesla/restart_media.sh
```

Seeing a line starting with `AllPlay service=allplay` indicates successful startup, and the AllPlay icon will appear in the application launcher.

Since the program is placed in `/tmp`, changes to system directories are also temporary. The head unit will return to its original state after rebooting, requiring redeployment. Pairing states are also saved in this directory and may need to be re-paired after redeployment.

## Usage

### Initial Pairing

1. Open AllPlay on the head unit, tap the gear icon to enter "AllPlay Settings".
2. Turn on "CarPlay Bluetooth" and "Wi-Fi Hotspot", and wait for both to be ready.
3. Keep your iPhone on the "Settings → Bluetooth" page, **do not tap the head unit on your phone**.
4. Tap "Pair New Phone" on the head unit, verify the device name and address suffix, then tap "Pair".
5. Confirm the pairing on your iPhone and allow CarPlay usage.

Once these two switches are turned on, paired iPhones will connect automatically when nearby.

To share vehicle cellular data, turn on "Hotspot Share SIM Data" (disabled by default) in "Advanced Features"; the hotspot name and password will be displayed below the switch.

### Using TV Casting in Bilibili and Other Apps

1. Keep the vehicle in Park (P), vehicle speed at zero, wireless CarPlay connected, and keep the AllPlay interface visible on the head unit.
2. Allow video apps to access the local network on your iPhone. Open a regular video and tap the **TV Casting** button on the player.
3. Tap **AllPlay** directly in the device list. "CarPlay" seen after entering AirPlay might only transmit audio. If the device cannot be found, verify local network permissions and connection status, then refresh the casting list.

Leaving Park (P), changes in vehicle speed, expiration of vehicle status data, or disconnection of CarPlay will cause the receiver to stop playback and revoke broadcasting. You need to recast after re-parking. Playback effectiveness depends on the video URL provided by the app, head unit network, and supported codecs.

### Steering Wheel Controls

| Button | Function When CarPlay Is Connected |
| ------ | ---------------------------------- |
| Left Scroll Wheel Left / Left Scroll Wheel Right | Previous / Next track, answer / hang up when a call comes in |
| Middle Button | Play or Pause |
| Voice Button | Long press to summon Siri, short press to use original car voice assistant |

### Adjusting the Display

Tap "Full Screen" in half-screen mode, or "Narrow" in full-screen mode. The button is located together with "Settings" in the lower-left or bottom-center of the screen. You can still manually switch to full-screen during alerts, which will cover the current prompt. By default, it narrows down again when the next alert appears.

Enabling "Fixed Window Size" in "AllPlay Settings → Advanced Features" prevents D-gear departure and alerts from changing the manually selected size. Full-screen may obscure native vehicle prompts.

Open "Debug Info" in the upper-right corner of the settings page to view frame rate, latency, video encoding, and decoding methods.

After getting in the vehicle and connecting to CarPlay, it restores the last used full-screen or half-screen mode by default. You can disable automatic restoration in "AllPlay Settings → Advanced Features", or adjust the delay for restoring full-screen after reversing or alerts end (1–10 seconds, default 5 seconds).

### Blocking OTA Updates

The AllPlay background service is enabled by default every time it starts and can be disabled in "AllPlay Settings → Advanced Features". When enabled, it hides the OTA download arrow and alarm clock in the top bar, and blocks the "Install Now / Schedule" pop-up. Versions 200.11 and 2026.2.11 will also skip automatic queries on the software page and hide downloaded, unscheduled regular updates. At the same time, it intercepts cloud `PROC_ICE_X_REBOOT` restart tasks, terminating tasks directly with exit code 0 without calling `RebootCid`. Disabling restores original tasks and restarts odin-engine. Background may still receive updates, and existing reservations are not cancelled. Blocking OTA may affect vehicle safety updates.

### Bypassing Service Mode Geofencing

After turning on "Bypass Service Mode Geofencing" in "AllPlay Settings → Advanced Features", the CN region can also enter service mode (adapted for 200.11 and 2026.2.11). Factory restrictions are restored when turning off the switch or uninstalling the view. The switch is retained with the current X display session and resets to off after a head unit reboot. Bypassing restrictions may affect vehicle safety; please exercise your own judgment.

## FAQ

**No AllPlay icon in the application launcher**

First, confirm that the head unit is an AMD model, the firmware is CN build 2026.26.200.11 or 2026.26.300.12, and then check `/tmp/allplay-tesla/rootd.log`.

**Startup script throws errors or displays no picture**

Check `restart_media.log`, `rootd.log`, and `media.log` under `/tmp/allplay-tesla/`.

**Cannot find iPhone via search**

Confirm that the iPhone stays on the "Settings → Bluetooth" page. A single search takes up to about 90 seconds; tap "Pair New Phone" again after timeout.

**Paired but cannot connect**

Confirm that both Bluetooth and hotspot are ready in the settings page with no red warning text, and that both iPhone Bluetooth and Wi-Fi are turned on. If it still doesn't work, unpair on both sides and re-pair.

**How to update**

Overwrite the entire directory of the new version onto the head unit, and run `restart_media.sh` once again. The various programs must match; do not replace only one of them.

## Adapting to Other Firmware

You can look up or share offset values and Build IDs for various firmware versions in [Issue #1](https://github.com/XiaoMiku01/allplay-tesla/issues/1).

This project relies on object layouts and function addresses internal to the firmware, which change with firmware versions. The plugin checks the host library's Build ID upon loading and refuses to create the interface if they do not match.

To use it with other firmware, you need to find and modify three files in the [cmake](cmake/) directory yourself:

| File | Content |
| ---- | ------- |
| [qtcar.layout](cmake/qtcar.layout) | Layout offsets of UI objects |
| [qtcar.appbox](cmake/qtcar.appbox) | Function offsets used for app launcher injection |
| [qtcar.buildids](cmake/qtcar.buildids) | Build IDs of the host library |

The Qt header files must also be replaced with versions consistent with that firmware. If it is not 4.8.7, pass the actual version during compilation using `ALLPLAY_QT_VERSION`, for example:

```sh
./scripts/build.sh -DALLPLAY_QT_VERSION=4.8.6
```

The meaning and origin of each value can be found in [OFFSETS.md](OFFSETS.md). How the AI agent with a head unit root shell extracts fingerprints, compiles, packages, and deploys can be found in [AI_AGENT_GUIDE.md](AI_AGENT_GUIDE.md). Do not just change the Build ID to bypass checks; incorrect offsets may cause the head unit interface to crash. In addition to offsets, interfaces of other firmware may also differ, and working functionality is not guaranteed after modifications.

## Privacy

- This project has no cloud relay service. Parked videos can be fetched directly by the head unit from public media URLs or loaded via the currently connected iPhone. The head unit uses proxy configurations provided by the phone only for the current session.
- DLNA broadcasts device names and service addresses on the head unit hotspot. Control, subscriptions, and media streams provided by the phone are limited to the IPv4 address of the current CarPlay phone. DLNA control messages use plaintext HTTP; please use only on trusted hotspots.
- CarPlay pairing status and logs are saved in `/tmp/allplay-tesla` on the head unit. Please inspect the contents before sharing logs.
- Firewall rules only apply to the head unit hotspot and are revoked when the hotspot is turned off or upon normal exit.

## Disclaimer

This project is an independent research project and is not affiliated with or endorsed by Tesla or Apple. Names and logos such as Tesla, CarPlay, and iPhone belong to their respective owners.

Modifying car software may affect vehicle functionality and warranty; use at your own risk. Please complete installation and setup while parked, and keep your focus on driving while on the road.

## Acknowledgments & License

The original code of this project has been relicensed under the more permissive [MIT License](LICENSE). You are free to use, modify, and distribute these codes in any form as long as copyright and license notices are preserved, including direct sales or integration into commercial products.

This project is based on [AllPlay](https://github.com/UnmetDecade/AllPlay). Complete programs containing upstream code can also be used commercially, provided that [GPL-3.0](third_party/AllPlay/LICENSE) is complied with during distribution, and corresponding source code is provided as required.

AllPlay's protocol implementation references [DiPlay](https://github.com/shihabal3amri/DiPlay) and xcertplay. See [Third-Party Notices](third_party/AllPlay/THIRD_PARTY_NOTICES.en.md) for details.