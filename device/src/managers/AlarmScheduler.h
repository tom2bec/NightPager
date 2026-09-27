#ifndef MANAGERS_ALARMSCHEDULER_H_
#define MANAGERS_ALARMSCHEDULER_H_

#include "app/AlarmConfig.h"
#include "system/Mutex.h"
#include <ctime>
#include <stdint.h>

class AlarmScheduler {
public:
	static const int kMinVolume = 1;
	static const int kMaxVolume = 10;
	static const int kDefaultVolume = 3;
	static const int kSnoozeMinutes = 5;

	static AlarmScheduler& getInstance();

	void setEnabled(bool enabled);
	bool isEnabled() const;

	void setHour(int hour);
	void setMinute(int minute);
	int getHour() const;
	int getMinute() const;

	void setSystemVolume(int volume);
	int getSystemVolume() const;

	AlarmConfig config() const;
	void applyConfig(const AlarmConfig &config);
	bool shouldTrigger(const struct tm &local) const;
	bool tick(const struct tm &local);

	void snoozeForMinutes(int minutes);
	void cancelSnooze();
	bool hasSnooze() const;

private:
	AlarmScheduler();
	~AlarmScheduler();
	AlarmScheduler(const AlarmScheduler&);
	AlarmScheduler& operator=(const AlarmScheduler&);

	static int clampHour(int hour);
	static int clampMinute(int minute);
	static int clampVolume(int volume);
	static long long occurrenceKey(const struct tm &local);
	static uint64_t monotonicNowMs();
	void applySafeDefaults();
	void applyDefaultDevTime();
	void cancelSnoozeLocked();

	mutable Mutex mMutex;
	AlarmConfig mConfig;
	long long mLastTriggeredOccurrenceKey;
	bool mSnoozeActive;
	uint64_t mSnoozeDeadlineMs;
};

#endif
