#ifndef NIGHTPAGER_APP_APPEVENTQUEUE_H_
#define NIGHTPAGER_APP_APPEVENTQUEUE_H_

#include "app/AlertPayload.h"
#include "system/Mutex.h"

class AppEventQueue {
public:
	static const int kCapacity = 8;

	static AppEventQueue& getInstance();

	bool tryPush(const AlertPayload &payload);
	bool tryPop(AlertPayload &payload);

private:
	AppEventQueue();
	~AppEventQueue();
	AppEventQueue(const AppEventQueue&);
	AppEventQueue& operator=(const AppEventQueue&);

	Mutex mMutex;
	AlertPayload mItems[kCapacity];
	int mHead;
	int mCount;
};

#endif
