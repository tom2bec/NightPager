#ifndef MANAGERS_ALARMSCHEDULER_H_
#define MANAGERS_ALARMSCHEDULER_H_

#include "app/AlarmConfig.h"
#include "system/Mutex.h"
#include <ctime>

class AlarmScheduler {
public:
	static AlarmScheduler& getInstance();

	void setEnabled(bool enabled);
	bool isEnabled() const;

	void setHour(int hour);
	void setMinute(int minute);
	int getHour() const;
	int getMinute() const;

	AlarmConfig config() const;
	void applyConfig(const AlarmConfig &config);
	bool shouldTrigger(const struct tm &local) const;
	bool tick(const struct tm &local);

private:
	AlarmScheduler();
	~AlarmScheduler();
	AlarmScheduler(const AlarmScheduler&);
	AlarmScheduler& operator=(const AlarmScheduler&);

	static int clampHour(int hour);
	static int clampMinute(int minute);
	static long long occurrenceKey(const struct tm &local);
	void applySafeDefaults();
	void applyDefaultDevTime();

	mutable Mutex mMutex;
	AlarmConfig mConfig;
	long long mLastTriggeredOccurrenceKey;
};

#endif
