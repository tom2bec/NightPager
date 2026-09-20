#ifndef NIGHTPAGER_APP_ALARMCONFIG_H_
#define NIGHTPAGER_APP_ALARMCONFIG_H_

struct AlarmConfig {
	bool enabled;
	int hour;
	int minute;

	AlarmConfig()
		: enabled(false),
		  hour(0),
		  minute(0) {
	}
};

#endif
