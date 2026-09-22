#include "app/AppEventQueue.h"

AppEventQueue::AppEventQueue()
	: mHead(0),
	  mCount(0) {
}

AppEventQueue::~AppEventQueue() {
}

AppEventQueue& AppEventQueue::getInstance() {
	static AppEventQueue instance;
	return instance;
}

bool AppEventQueue::tryPush(const AlertPayload &payload) {
	Mutex::Autolock lock(mMutex);
	if (mCount >= kCapacity) {
		return false;
	}
	const int index = (mHead + mCount) % kCapacity;
	mItems[index] = payload;
	mCount += 1;
	return true;
}

bool AppEventQueue::tryPop(AlertPayload &payload) {
	Mutex::Autolock lock(mMutex);
	if (mCount <= 0) {
		return false;
	}
	payload = mItems[mHead];
	mHead = (mHead + 1) % kCapacity;
	mCount -= 1;
	return true;
}
