#ifndef MANAGERS_TIMEMANAGER_H_
#define MANAGERS_TIMEMANAGER_H_

#include <ctime>

class TimeManager {
public:
	// Europe/Paris POSIX TZ: CET UTC+1, CEST UTC+2.
	// Last Sunday of March at 02:00, last Sunday of October at 03:00.
	static const char *posixTz();

	static bool initialize();
	static bool getLocalTime(struct tm &out);
	static bool getLocalTime(time_t utc, struct tm &out);

private:
	TimeManager();
};

#endif
