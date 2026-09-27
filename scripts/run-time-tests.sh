#!/bin/sh
# Host-side POSIX TZ tests for TimeManager, plus NTP protocol tests.
set -e
cd "$(dirname "$0")/.."

c++ -std=gnu++11 -DNIGHTPAGER_HOST_TEST \
  -Idevice/src \
  tests/host/time_manager_test.cpp \
  device/src/managers/TimeManager.cpp \
  -o /tmp/time_manager_test

/tmp/time_manager_test

c++ -std=gnu++11 -DNIGHTPAGER_HOST_TEST \
  -Idevice/src \
  tests/host/time_sync_test.cpp \
  device/src/managers/TimeSyncManager.cpp \
  -o /tmp/time_sync_test

/tmp/time_sync_test
