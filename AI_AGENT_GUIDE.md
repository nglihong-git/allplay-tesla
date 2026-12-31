# allplay-tesla AI agent Guide

This document is for AI agents that have already obtained the target car infotainment root shell and need to generate/verify the allplay-tesla release package on that firmware.  
This only describes **Extracting fingerprints → Building → Packaging → Deployment → Acceptance**. Definitions of offsets and general instructions can be found in [OFFSETS### 6.2 Compilation

```sh
cd /path/to/allplay-tesla

./scripts/build-ffmpeg.sh
export QT4_INCLUDE=/absolute/path/to/qt4   # Contains QtCore/QObject
./scripts/build.sh --docker --jobs 4
```

Linux x86-64 uses the native toolchain by default, while macOS uses Docker by default. Release builds use `build/release/`, and tests use `build/tests/`. Custom builds use `--build-dir name`, outputting to `build/name/`.

```sh
./scripts/build.sh --docker --test --jobs 4
```

Do not use `--no-plugin` for release packages: it will not build `AllPlayView`, `inject/` helpers, or installation items.
Verify the following after a successful compilation:

```text
build/release/bin/allplay-rootd
build/release/bin/allplay-usb
build/release/bin/carplay-allplay
build/release/bin/carplay-view
build/release/apps/AllPlayView/libAllPlayView.so
build/release/inject/ptrace_call
build/release/inject/allplay_sched4.so
```

`scripts/build.sh` validates the layout, AppBox offsets, and Build ID; after linking, `allplay_sched4.so` also automatically validates the `allplay_schedule` address using `nm -D`. Do not proceed with packaging if any of these checks fail.

## 7. Generating the Release Package

`scripts/build.sh` only compiles. When packaging, both MFi identity files must be present to be installed together. Run on Linux:

```sh
rm -rf dist/allplay-tesla
cmake --install build/release --prefix dist/allplay-tesla
```

When building with Docker, mount the release directory from the host machine to `/build` in the container.

```sh
mkdir -p dist
rm -rf dist/allplay-tesla
docker run --rm --platform linux/amd64 --network none \
    -v "$PWD:/src:ro" -v "$PWD/build/release:/build" -v "$PWD/dist:/dist" \
    --user "$(id -u):$(id -g)" local/allplay-tesla:native \
    cmake --install /build --prefix /dist/allplay-tesla
```

Verify that the installation output contains:

```text
dist/allplay-tesla/restart_media.sh
dist/allplay-tesla/bin/{allplay-rootd,allplay-usb,carplay-allplay,carplay-view}
dist/allplay-tesla/apps/AllPlayView/{libAllPlayView.so,app.conf,allplay.png}
dist/allplay-tesla/inject/{ptrace_call,allplay_sched4.so}
dist/allplay-tesla/identity/{identity.pk8,certificate.p7b}  # Optional
```

If a compressed archive needs to be transferred:

```sh
tar -C dist -czf allplay-tesla-deploy.tar.gz allplay-tesla
```

If the MFi private key was packaged, do not share the release directory or the compressed archive. `phone-state/` and `wired-pair/` are not included in the package; they are pairing states created at runtime.

## 8. Deployment on the Head Unit Root Shell

**The deployment target path is fixed to `/tmp/allplay-tesla`, do not rename it.**
Both `restart_media.sh` and `allplay-rootd` within the release package are based on this path.

### 8.1 Clean Deployment (Freshly rebooted, no old AllPlay instances)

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

`restart_media.sh` registers and starts a runit service named `allplay`. The following logs indicate that the four processes are ready.

```text
AllPlay service=allplay rootd=<pid> usb=<pid> source=<pid> view=<pid>
```

Then wait for rootd to complete application registration and input link acceptance. You can use the following commands to check the status.

```sh
sv status /run/allplay-tesla/sv/allplay
cat /run/allplay-tesla/ready
tail -n 50 /tmp/allplay-tesla/rootd.log
tail -n 30 /tmp/allplay-tesla/media.log
```

You should expect to see `input peers registered ...`, `vehicle inputs two-way link ready`, `launcher injected into QtCar pid=...`, and `QtCar factory AppArmor restored and verified`.
Confirm that QtCar is running the new plugin; if the old plugin state persists, run `sv restart qtcar` once more.

### 8.2 Existing Old Deployment or Old Path

Upload the complete package and run `/tmp/allplay-tesla/restart_media.sh`. The script will check the ownership of old processes and uniformly manage the new instances through a single service. If you encounter old path conflicts, first confirm the source of the original deployment. Rebooting the head unit will clear old temporary mounts, after which you can redeploy the full package according to 8.1.

### 8.3 Post-Deployment Minimum Acceptance

- `sv status /run/allplay-tesla/sv/allplay` shows running, with the main process being `allplay-rootd --service`, and the three child processes in the ready record all belonging to it.
- `/tmp/allplay-tesla/rootd.log` shows `vehicle inputs two-way link ready` and `QtCar factory AppArmor restored and verified`.
- Bluetooth and hotspot in the settings page have no red text; first-time use requires enabling both options in the settings page, though the two `--request ... on` commands above are sufficient to trigger this if necessary.
- AllPlay appears in the app bar, clicking it expands `AppView_AllPlay`; plugging in/casting displays video.
- If a rollback is needed, rebooting the head unit will clear `/tmp/allplay-tesla` and the temporary bind mounts.