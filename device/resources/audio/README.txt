ding.mp3 is a short Z21-compatible MPEG-1 Layer III tone
(44100 Hz, stereo, CBR 128 kbps, ~700 ms, 880 Hz fade-out).

At runtime the app only reads these tmpfs paths, never /res:

  /tmp/ui/audio/ding.mp3
  /tmp/ui/ding.mp3
  /tmp/ding.mp3

Do not copy this file onto the device flash.
