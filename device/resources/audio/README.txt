Audio assets are Z21-compatible MPEG-1 Layer III
(44100 Hz, stereo, CBR 128 kbps, no ID3).

  ding.mp3   ~700 ms 880 Hz fade-out (alert demo)
  alarm.mp3  ~5 s 784 Hz beep pattern (daily alarm)

At runtime the app only reads these tmpfs paths, never /res:

  /tmp/ui/audio/ding.mp3
  /tmp/ui/audio/alarm.mp3

Do not copy these files onto the device flash.
