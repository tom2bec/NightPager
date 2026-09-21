#!/bin/sh
# Read-only dump of the NightPager persistent config.
# Does not write /res, /tmp, or stock /data files.

set -e

if ! command -v adb >/dev/null 2>&1; then
	echo "error: adb not found" >&2
	exit 1
fi

adb shell 'if [ -f /data/nightpager/config.ini ]; then cat /data/nightpager/config.ini; else echo "NightPager config missing"; fi'
