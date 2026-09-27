#ifndef NIGHTPAGER_APP_ALARMCONFIG_H_
#define NIGHTPAGER_APP_ALARMCONFIG_H_

struct AlarmConfig {
	bool enabled;
	int hour;
	int minute;
	int systemVolume;

	AlarmConfig()
		: enabled(false),
		  hour(0),
		  minute(0),
		  systemVolume(3) {
	}
};

#endif
