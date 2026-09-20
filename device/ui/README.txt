main.ftu is the EasyUI layout file zkswe opens after registerActivity.

NightPager paints the LED via Surface/Painter, so this is the official empty
window stub — not a widget tree. Every TC002 sideload in the references uses
the same 162-byte file under a different name:

  references/ulanzi-official/Z21_TC002_Demo/ui/main.ftu
  references/ulanzi-official/Z21_TC002_Demo/ui/{rgb,audio,btn,wifi}Test.ftu
  references/ulanzi-official/apps/flythings/pixel-pet-display/ui/petAnimation.ftu
  references/tc002-community/device/tc002-os/app/ui/os.ftu
  references/tc002-community/device/tc002-lyrics-player/app/ui/lyrics.ftu

All of those files are byte-identical (sha256
cfd891aba792ab2b73681a78a5fa09d69bf7c5a54857ec038493dd3958a6d799).

Format: ZKSW … zlib JSON … ZKSW. The payload is an empty 800x480 window
with no controls. getAppName() returns "main.ftu"; EasyUI.cfg resPath is
/tmp/ui/, so the sideload must place this file at /tmp/ui/main.ftu.

Do not point resPath at /res/ui/. Do not write this file onto the device
flash. Community sideload copies the app ui/ tree to /tmp/ui (see
tc002-os/sideload/os and lyrics-player README).
