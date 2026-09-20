#ifndef NIGHTPAGER_APP_APPSTATEMANAGER_H_
#define NIGHTPAGER_APP_APPSTATEMANAGER_H_

#include "app/AppState.h"
#include "app/AppEvent.h"
#include "app/InputEvent.h"
#include "pages/ClockPage.h"
#include "pages/AlertPage.h"
#include "pages/SettingsPage.h"
#include "pages/AlarmPage.h"
#include "system/Mutex.h"

class AppStateManager {
public:
	typedef void (*RegisterTimerFn)(int id, int timeMs);
	typedef void (*UnregisterTimerFn)(int id);

	static AppStateManager& getInstance();

	void bindTimers(RegisterTimerFn registerTimer, UnregisterTimerFn unregisterTimer);
	void start();
	void stop();

	void setState(AppState next);
	AppState getState() const;
	void handleInput(InputEvent event);
	void handleEvent(AppEvent event);
	bool onTimer(int id);

private:
	AppStateManager();
	~AppStateManager();
	AppStateManager(const AppStateManager&);
	AppStateManager& operator=(const AppStateManager&);

	void setStateLocked(AppState next);
	void enterState(AppState state);
	void exitState(AppState state);
	void handleInputLocked(InputEvent event);
	void handleEventLocked(AppEvent event);
	void tickAlarmLocked();
	void playAlarmLocked();
	void stopAlarmAudio();
	void scheduleTimer(int id, int timeMs);
	void cancelTimer(int id);

	mutable Mutex mMutex;
	RegisterTimerFn mRegisterTimer;
	UnregisterTimerFn mUnregisterTimer;
	AppState mState;
	bool mReady;
	bool mDemoPending;
	ClockPage mClock;
	AlertPage mAlert;
	SettingsPage mSettings;
	AlarmPage mAlarm;
};

#endif
