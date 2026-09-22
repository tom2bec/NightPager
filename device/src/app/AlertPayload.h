#ifndef NIGHTPAGER_APP_ALERTPAYLOAD_H_
#define NIGHTPAGER_APP_ALERTPAYLOAD_H_

#include <string>

struct AlertPayload {
	std::string title;
	std::string message;
	int durationSeconds;
	bool sound;

	AlertPayload()
		: title("ALERT"),
		  message(),
		  durationSeconds(10),
		  sound(true) {
	}
};

#endif
