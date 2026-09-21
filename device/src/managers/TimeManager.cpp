#include "managers/TimeManager.h"

#ifndef NIGHTPAGER_HOST_TEST
#include "base/log.h"
#else
#include <stdio.h>
#define LOGI_TRACE(fmt, ...) printf(fmt "\n", ##__VA_ARGS__)
#define LOGE_TRACE(fmt, ...) printf(fmt "\n", ##__VA_ARGS__)
#endif

#include <cstdlib>

namespace {
const char kPosixTz[] = "CET-1CEST,M3.5.0/2,M10.5.0/3";
}

const char *TimeManager::posixTz() {
	return kPosixTz;
}

bool TimeManager::initialize() {
	if (setenv("TZ", kPosixTz, 1) != 0) {
		LOGE_TRACE("NightPager timezone init failed");
		return false;
	}
	tzset();

	LOGI_TRACE("NightPager timezone initialized: CET/CEST");

	struct tm local;
	if (getLocalTime(local)) {
		LOGI_TRACE("NightPager local time: %04d-%02d-%02d %02d:%02d",
				local.tm_year + 1900, local.tm_mon + 1, local.tm_mday,
				local.tm_hour, local.tm_min);
	}
	return true;
}

bool TimeManager::getLocalTime(struct tm &out) {
	return getLocalTime(time(NULL), out);
}

bool TimeManager::getLocalTime(time_t utc, struct tm &out) {
	return localtime_r(&utc, &out) != NULL;
}
