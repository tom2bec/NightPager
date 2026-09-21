#include "managers/AlarmScheduler.h"
#include "managers/TimeManager.h"
#include "base/log.h"

namespace {
const bool kDevDefaultNowPlusOne = false;
}

AlarmScheduler::AlarmScheduler()
	: mLastTriggeredOccurrenceKey(0) {
	if (kDevDefaultNowPlusOne) {
		applyDefaultDevTime();
	} else {
		applySafeDefaults();
	}
}

AlarmScheduler::~AlarmScheduler() {
}

AlarmScheduler& AlarmScheduler::getInstance() {
	static AlarmScheduler instance;
	return instance;
}

int AlarmScheduler::clampHour(int hour) {
	if (hour < 0) {
		return 0;
	}
	if (hour > 23) {
		return 23;
	}
	return hour;
}

int AlarmScheduler::clampMinute(int minute) {
	if (minute < 0) {
		return 0;
	}
	if (minute > 59) {
		return 59;
	}
	return minute;
}

long long AlarmScheduler::occurrenceKey(const struct tm &local) {
	const long long year = local.tm_year + 1900;
	const long long month = local.tm_mon + 1;
	const long long day = local.tm_mday;
	const long long hour = local.tm_hour;
	const long long minute = local.tm_min;
	return year * 100000000LL + month * 1000000LL + day * 10000LL +
			hour * 100LL + minute;
}

void AlarmScheduler::applySafeDefaults() {
	mConfig.enabled = false;
	mConfig.hour = 7;
	mConfig.minute = 0;
}

void AlarmScheduler::applyConfig(const AlarmConfig &config) {
	Mutex::Autolock lock(mMutex);
	mConfig.enabled = config.enabled;
	mConfig.hour = clampHour(config.hour);
	mConfig.minute = clampMinute(config.minute);
}

void AlarmScheduler::applyDefaultDevTime() {
	struct tm local;
	if (!TimeManager::getLocalTime(local)) {
		mConfig.enabled = true;
		mConfig.hour = 0;
		mConfig.minute = 1;
		return;
	}

	int hour = local.tm_hour;
	int minute = local.tm_min + 1;
	if (minute > 59) {
		minute = 0;
		hour = (hour + 1) % 24;
	}

	mConfig.enabled = true;
	mConfig.hour = hour;
	mConfig.minute = minute;
}

void AlarmScheduler::setEnabled(bool enabled) {
	Mutex::Autolock lock(mMutex);
	mConfig.enabled = enabled;
	LOGI_TRACE("NightPager alarm enabled=%s", enabled ? "true" : "false");
}

bool AlarmScheduler::isEnabled() const {
	Mutex::Autolock lock(mMutex);
	return mConfig.enabled;
}

void AlarmScheduler::setHour(int hour) {
	Mutex::Autolock lock(mMutex);
	mConfig.hour = clampHour(hour);
	LOGI_TRACE("NightPager alarm time=%02d:%02d", mConfig.hour, mConfig.minute);
}

void AlarmScheduler::setMinute(int minute) {
	Mutex::Autolock lock(mMutex);
	mConfig.minute = clampMinute(minute);
	LOGI_TRACE("NightPager alarm time=%02d:%02d", mConfig.hour, mConfig.minute);
}

int AlarmScheduler::getHour() const {
	Mutex::Autolock lock(mMutex);
	return mConfig.hour;
}

int AlarmScheduler::getMinute() const {
	Mutex::Autolock lock(mMutex);
	return mConfig.minute;
}

AlarmConfig AlarmScheduler::config() const {
	Mutex::Autolock lock(mMutex);
	return mConfig;
}

bool AlarmScheduler::shouldTrigger(const struct tm &local) const {
	Mutex::Autolock lock(mMutex);
	if (!mConfig.enabled) {
		return false;
	}
	if (local.tm_hour != mConfig.hour || local.tm_min != mConfig.minute) {
		return false;
	}
	return occurrenceKey(local) != mLastTriggeredOccurrenceKey;
}

bool AlarmScheduler::tick(const struct tm &local) {
	if (!shouldTrigger(local)) {
		return false;
	}

	Mutex::Autolock lock(mMutex);
	if (!mConfig.enabled ||
			local.tm_hour != mConfig.hour ||
			local.tm_min != mConfig.minute) {
		return false;
	}
	const long long key = occurrenceKey(local);
	if (key == mLastTriggeredOccurrenceKey) {
		return false;
	}
	mLastTriggeredOccurrenceKey = key;
	LOGI_TRACE("NightPager alarm due key=%lld", key);
	return true;
}
