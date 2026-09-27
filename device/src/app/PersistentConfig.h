#ifndef NIGHTPAGER_APP_PERSISTENTCONFIG_H_
#define NIGHTPAGER_APP_PERSISTENTCONFIG_H_

#include "app/AlarmConfig.h"

struct PersistentConfig {
	int version;
	AlarmConfig alarm;

	PersistentConfig()
		: version(1) {
		alarm.enabled = false;
		alarm.hour = 7;
		alarm.minute = 0;
		alarm.systemVolume = 3;
	}
};

#endif
