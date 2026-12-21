# NightPager

**A local-first bedside alarm clock and notification pager for the Ulanzi TC002.**

Leave your phone outside the bedroom without missing selected important notifications. NightPager turns the TC002's 52 × 16 RGB LED matrix, speaker and physical controls into an alarm clock that stays dark at night and wakes up when an alert arrives over your local network.

NightPager is an independent, experimental C++ application for the TC002's existing FlyThings runtime. It temporarily replaces the stock UI; it is **not a complete replacement firmware image** and does not flash the device.

## Features

- Daily alarm with physical dismissal and a five-minute snooze.
- Automatic display blackout after approximately 10 seconds of idle time; the white Wi-Fi indicator also switches off without disabling Wi-Fi.
- Local HTTP notification API: two lines of text, optional sound and configurable duration.
- Repeated notification sound for the duration of a sounding alert.
- Global volume control (1–10), using the left and right buttons at any time.
- Persistent alarm settings and volume, with automatic migration from earlier configuration formats.
- Central European local time (CET/CEST), daylight-saving transitions and periodic NTP synchronization.
- Compatible with any local HTTP client, including iPhone Shortcuts and home automation workflows.

## Status and compatibility

The current published code corresponds to the v0.8 development stage (periodic time synchronization). Tested by the maintainer on a retail TC002 with the Z21 ARMv7 platform and stock FlyThings/EasyUI runtime (app 1.1.1, MCU V1.0.17). Other models and firmware revisions are not verified; this is not intended for the TC001.

> **Important:** NightPager is experimental. Do not rely on it as your sole wake-up alarm or emergency notification device. A full reboot returns to the original Ulanzi application, so NightPager alarms and HTTP alerts will be unavailable until you sideload it again. Settings survive a reboot, but NightPager itself does not.

## Quick start

### 1. Prepare the device and development machine

- A TC002 already connected to your trusted local Wi-Fi network.
- ADB debugging already enabled on your own TC002, with its TCP port 5555 reachable from your computer. The project does not enable debugging or unlock the device for you.
- Docker (Docker Desktop on macOS), Git, ADB, and host utilities `curl`, `tar`, `unzip`, `file`, `shasum` and standard shell tools.
- An internet connection for the first build, which downloads the FlyThings toolchain and SDK packages. The x86-64 Linux toolchain runs inside an amd64 Docker container; Apple Silicon Macs use emulation.

On macOS, ADB can be installed with Homebrew:

```sh
brew install --cask android-platform-tools
```

### 2. Build from source

```sh
git clone https://github.com/tom2bec/NightPager.git
cd NightPager
./scripts/fetch-deps.sh
./scripts/build.sh
```

The build script creates an ARM shared library and checks the sideload bundle, including the required SigmaStar audio dependencies. Running the build does not access the device.

The generated files are:

```text
dist/
├── EasyUI.cfg
├── libzkgui.so
└── ui/
    ├── main.ftu
    └── audio/
        ├── alarm.mp3
        └── ding.mp3
```

### 3. Sideload NightPager

Replace `192.168.1.50` below with the address of your TC002. Consider reserving this address in your router's DHCP settings.

```sh
TC002_IP=192.168.1.50
adb connect "$TC002_IP:5555"
adb devices -l
```

Make sure only your intended TC002 is selected by ADB. If multiple devices are connected, set `ANDROID_SERIAL` before running the scripts.

```sh
export ANDROID_SERIAL="$TC002_IP:5555"
adb shell 'getprop init.svc.zkswe'
./scripts/sideload.sh
```

The sideload script copies the bundle into `/tmp` and restarts the existing `zkswe` service. A clock should appear and then go dark after about 10 seconds. Press the rotary knob to wake the display.

### 4. Verify the HTTP API

```sh
curl -i "http://$TC002_IP:8080/health"
curl -i -X POST "http://$TC002_IP:8080/api/alert" \
  -H 'Content-Type: application/json' \
  -H 'X-NightPager-Token: nightpager-dev' \
  -d '{"title":"CALL","message":"Incoming call","duration":10,"sound":true}'
```

Expect `200 OK` from the health endpoint and `202 Accepted` from the alert endpoint. The latter confirms the alert has been queued, not that it has been seen or heard. A sounding alert wakes the screen, displays the text and repeats its ding until the configured duration ends, unless interrupted by the local alarm.

### 5. Restore the original Ulanzi UI

```sh
./scripts/restore-stock.sh
```

This removes the NightPager bundle from `/tmp` and restarts `zkswe`. A full device power cycle also restores the stock UI. Saved NightPager preferences remain in `/data/nightpager/` and are reused on the next sideload.

## Physical controls

| Control | Action |
| --- | --- |
| Rotary knob click, display off | Wake the clock without opening settings |
| Rotary knob click or rotation, clock visible | Open settings |
| Rotate knob in settings | Change the selected value |
| Click knob in settings | Advance to the next setting; final click saves |
| Left / right ends of the bar | Decrease / increase global volume; show a temporary level overlay |
| Center of the bar during alarm | Snooze for five minutes |
| Rotary knob click during alarm | Dismiss the alarm |

Settings cycle through `ALARM` → `HOUR` → `MIN` → `VOL` → `BRIGHT`. Changes to alarm time and the knob-edited volume are applied when leaving settings (including the roughly 10-second inactivity timeout); the side volume buttons take effect immediately. An incoming alarm or HTTP alert cancels the unsaved settings draft. The `BRIGHT` menu is a placeholder and does not yet change the hardware brightness.

On a fresh installation, the daily alarm is **disabled**, its configured time is **07:00**, and volume is **3**. Enable and test the alarm explicitly before relying on it. The daily alarm takes priority over HTTP notifications; queued notifications wait until the alarm ends. HTTP notifications currently expire automatically and cannot be dismissed with the knob.

## HTTP API

The HTTP server listens on TCP port `8080` on all IPv4 interfaces. Use it only on a trusted local network.

| Method | Path | Purpose |
| --- | --- | --- |
| `GET` | `/health` | Basic HTTP liveness check (no token required) |
| `POST` | `/api/alert` | Queue an alert (token required) |

`POST /api/alert` accepts a JSON object:

```json
{
  "title": "SLACK",
  "message": "Urgent message",
  "duration": 15,
  "sound": true
}
```

| Field | Type | Default / behavior |
| --- | --- | --- |
| `title` | string | `ALERT`; truncated to 32 bytes |
| `message` | string | Required, nonempty; truncated to 256 bytes |
| `duration` | integer | 10 seconds; clamped to 3–60 seconds |
| `sound` | boolean | `true`; set to `false` for a visual-only alert |

Keep both strings short and preferably ASCII: the 52-pixel display fits far less text than the API accepts, and the pixel font has limited character coverage. The current published source supports text alerts only; there is no icon field or scrolling text feature implemented.

For authenticated requests, send `X-NightPager-Token` with the configured build-time token. The shipped development token is `nightpager-dev`.

| Status | Meaning |
| --- | --- |
| `200` | Health endpoint responding |
| `202` | Alert queued (`{"accepted":true}`) |
| `400` | Malformed request or invalid JSON |
| `401` | Missing or incorrect token |
| `404` | Unknown endpoint |
| `405` | Unsupported method |
| `413` | Request too large |
| `503` | Alert queue full |

The queue holds up to eight pending alerts in RAM. Notifications are processed sequentially. The server expects a bounded request with an ordinary JSON body and Content-Length (not chunked transfer encoding); it does not support persistent connections. Limits are 8 KiB for headers and 4 KiB for the body. `GET /health` checks the HTTP server only, not the clock's accuracy or ability to play audio.

## iPhone integration (Shortcuts)

NightPager does not require a separate iOS application. A compatible iPhone automation can POST directly to the TC002 over Wi-Fi.

1. Open **Shortcuts → Automation** and create a personal automation using a suitable notification trigger, where supported by your iOS version. Select the app (for example Slack or Phone) and filter the notification as needed.
2. Optionally add **Get Current Focus** (or **Get Focus**, depending on iOS) followed by **If**, checking that the current Focus is `Sleep`. Place the following HTTP action inside that condition.
3. Add **Get Contents of URL** with URL `http://192.168.1.50:8080/api/alert` (using your device address).
4. Set **Method** to `POST`, add header `X-NightPager-Token` with your build-time token, and select **Request Body → JSON**.
5. Add `title` and `message` as Text, `duration` as Number, and `sound` as Boolean using the values in the API example above.
6. Select **Run Immediately** if offered by the trigger, permit local-network access when prompted, and test with the phone locked and the chosen Focus active.

Notification triggers/filter availability varies with iOS version and app. The maintainer has tested notification workflows using iOS 27 and a Sleep Focus condition. NightPager does not independently receive phone calls or Slack events and cannot bypass iOS notification or Focus policies. Keep the phone on the same reachable local network.

## Time, storage and network

- Local timezone is currently fixed to `CET-1CEST,M3.5.0/2,M10.5.0/3` (Central Europe). It is applied to the application process rather than changing the firmware's persistent timezone settings.
- Time synchronization runs in a separate worker at startup, retries after failures, and repeats every six hours after a successful sync. It uses a fixed list of external NTP servers on UDP port 123, inherited from the stock implementation. No cloud account is required for local HTTP alerts; NTP is not offline and is not authenticated.
- Snooze and display/alert durations use monotonic time. The daily alarm uses wall-clock time; a large time correction that skips the scheduled minute can miss that alarm. The nonexistent hour at the spring DST transition is similarly skipped. Snooze and the last-triggered occurrence are not persisted across restarts.
- Preferences are saved in `/data/nightpager/config.ini` (current schema version 3). The application bundle itself is volatile. Inspect or reset only NightPager preferences using:

```sh
./scripts/show-config.sh
./scripts/reset-config.sh    # Deletes saved NightPager preferences
# Restart the app to load defaults after a reset
adb shell 'setprop ctl.restart zkswe'
```

## Architecture

```text
HTTP client / iPhone Shortcuts
              |
         TCP :8080
              |
          HttpServer ----> bounded AppEventQueue
                                  |
Physical controls --> InputManager + AppStateManager <--- 1 s UI tick
                              |       |                  |
                              |    AlarmScheduler       TimeManager
                              |                          |
                         rendering + audio          TimeSyncManager
                         52x16 matrix / speaker        (SNTP worker)
                              |
                          ConfigStore (preferences)
```

| Path | Purpose |
| --- | --- |
| [`device/src/app/`](device/src/app/) | Application state, alert queue and configuration model |
| [`device/src/managers/`](device/src/managers/) | Input, audio, HTTP, time, alarm and storage managers |
| [`device/src/pages/`](device/src/pages/) | Clock, alarm, alert, settings and volume rendering |
| [`device/src/utils/`](device/src/utils/) | Pixel surface and drawing primitives |
| [`device/src/mcuProtocol/`](device/src/mcuProtocol/) | MCU communication |
| [`scripts/`](scripts/) | Build, dependency fetching, sideload, recovery and diagnostics |
| [`tests/host/`](tests/host/) | Host-side timezone and NTP protocol tests |

The HTTP worker queues alerts rather than drawing to the matrix directly. The state manager prioritizes alarm ringing over alerts, settings and the idle clock. The application uses the TC002's existing EasyUI loader, Linux input events, SPI/MCU interfaces and vendor audio libraries.

## Development and troubleshooting

Run host-side time tests with a C++11 compiler:

```sh
sh scripts/run-time-tests.sh
```

Verify the runtime after sideloading:

```sh
adb shell 'getprop init.svc.zkswe'
adb shell 'getprop sys.zkapp.state'
adb shell ps | grep zkgui
adb shell date
adb logcat -d | grep NightPager | tail -80
```

Run `ps` again after a few seconds to confirm the `zkgui` PID remains stable. Use one-shot log dumps instead of long `logcat` streams, which have previously stressed ADB on this device. Some commands such as `pidof` and `grep` are unavailable on the device's minimal shell; filter output on the computer instead.

- **ADB: `No route to host` on macOS:** check the device IP and macOS Local Network permission for the terminal or IDE. ADB may work in Terminal.app even when an IDE's terminal is denied local-network access.
- **Black screen:** press the knob once. A black matrix is normal idle behavior. If the application does not respond, inspect the logs or restore stock.
- **No audio / loader failure:** run `./scripts/check-artifact.sh` and confirm `libmi_ao.so`, `libmi_sys.so`, `libmi_common.so` and `libcam_os_wrapper.so` are present in the device runtime. The bundled audio uses the tested MPEG-1 Layer III, 44.1 kHz, stereo, 128 kbps profile.
- **Clock drift:** look for `NightPager NTP sync success` and compare `adb shell date` with the computer's UTC time.

## Safety, security and known limitations

- No persistent firmware flashing or boot modifications are part of NightPager. The development workflow must not write `/res`, MTD partitions or `update.img`; only preferences under `/data/nightpager/` are persistent.
- The current HTTP token is a **public development default**, not a secret. Change `kHttpToken` in [`HttpServer.cpp`](device/src/managers/HttpServer.cpp) to a unique local value before using it beyond initial testing, rebuild and update your clients. Do not commit the replacement token to a public repo.
- HTTP traffic is unencrypted; alert contents and tokens can be observed on the network. Never forward port 8080 or ADB port 5555 to the internet. Prefer a trusted or isolated network. ADB is a powerful debug interface, independent of NightPager's HTTP API.
- There is no remote delivery guarantee, retry storage or acknowledgement API. Alerts are lost if the process or device restarts.
- The green/red power or charge indicator is separate from the white Wi-Fi indicator and is not controlled by NightPager. It may remain lit when the matrix is black.

### Roadmap (proposed)

- [ ] Configurable, per-device HTTP token and HTTP server hardening.
- [ ] Improve clock correction reliability and test alarm behavior around NTP jumps, DST and restarts.
- [ ] Configurable timezone and NTP servers.
- [ ] Notification icons and physical alert acknowledgement.
- [ ] Document supported firmware revisions and debug-access setup; add real-device regression checks.
- [ ] Improve brightness control and evaluate safe startup options without overwriting stock firmware.

## License and acknowledgements

See [LICENSE](LICENSE) for NightPager's MIT license. Third-party components retain their own notices and terms. In particular, the [Tom Thumb font](device/src/Fonts/TomThumb.h) contains a BSD-3-Clause notice; the [EasyUI layout stub](device/ui/README.txt), official Ulanzi TC002 demo-derived code, and community FlyThings build patterns have their own upstream provenance. The FlyThings toolchain and SDK dependencies are downloaded at build time and are not included in this repository. Their redistribution terms and the provenance/license of all imported source files still need to be reviewed before publishing compiled releases.

Thanks to Ulanzi, the FlyThings ecosystem, the TC002 community and the Tom Thumb font contributors for their groundwork. This is an independent community project, not an official Ulanzi product.
