#!/bin/sh
# Push the NightPager dist/ bundle onto the TC002 tmpfs, then restart zkswe.
# Writes only:
#   /tmp/libzkgui.so
#   /tmp/EasyUI.cfg
#   /tmp/ui/main.ftu
#   /tmp/ui/audio/ding.mp3
#   /tmp/ui/audio/alarm.mp3
# Never writes /res, MTD partitions, update.img, or persistent NightPager boot.
#
# Inverse: scripts/restore-stock.sh
# Power-cycle also returns to stock because /tmp is volatile.

set -e
cd "$(dirname "$0")/.."

SO="dist/libzkgui.so"
CFG="dist/EasyUI.cfg"
FTU="dist/ui/main.ftu"
DING="dist/ui/audio/ding.mp3"
ALARM="dist/ui/audio/alarm.mp3"

if ! command -v adb >/dev/null 2>&1; then
	echo "error: adb not found" >&2
	exit 1
fi

missing=0
for f in "$SO" "$CFG" "$FTU" "$DING" "$ALARM"; do
	if [ ! -f "$f" ]; then
		echo "error: missing $f (run ./scripts/build.sh first)" >&2
		missing=1
	fi
done
if [ "$missing" -ne 0 ]; then
	exit 1
fi

if ! adb get-state >/dev/null 2>&1; then
	echo "error: no ADB device (connect the TC002 first)" >&2
	exit 1
fi

echo "NightPager sideload: writing /tmp only, then restarting zkswe"

adb push "$SO" /tmp/libzkgui.so
adb push "$CFG" /tmp/EasyUI.cfg
adb shell 'mkdir -p /tmp/ui/audio'
adb push "$FTU" /tmp/ui/main.ftu
adb push "$DING" /tmp/ui/audio/ding.mp3
adb push "$ALARM" /tmp/ui/audio/alarm.mp3
adb shell 'setprop ctl.restart zkswe'

echo "NightPager sideloaded to /tmp; zkswe restarted."
