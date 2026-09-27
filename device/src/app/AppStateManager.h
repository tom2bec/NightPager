#ifndef NIGHTPAGER_APP_APPSTATEMANAGER_H_
#define NIGHTPAGER_APP_APPSTATEMANAGER_H_

#include "app/AppState.h"
#include "app/AppEvent.h"
#include "app/AlertPayload.h"
#include "app/InputEvent.h"
#include "pages/ClockPage.h"
#include "pages/AlertPage.h"
#include "pages/SettingsPage.h"
#include "pages/AlarmPage.h"
#include "pages/VolumePage.h"
#include "system/Mutex.h"
#include <stdint.h>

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
	void handleAlert(const AlertPayload &payload);
	bool onTimer(int id);

private:
	enum RenderRequest {
		RENDER_NONE = 0,
		RENDER_CLOCK_FORCE,
		RENDER_CLOCK_TICK,
		RENDER_ALERT,
		RENDER_SETTINGS,
		RENDER_ALARM,
		RENDER_VOLUME,
		RENDER_BLACK
	};

	enum WifiIndicatorRequest {
		WIFI_INDICATOR_NONE = 0,
		WIFI_INDICATOR_OFF,
		WIFI_INDICATOR_ON
	};

	struct PendingWork {
		bool saveConfig;
		bool playDing;
		bool playAlarm;
		bool stopAlarm;
		bool stopAlertSound;
		bool applySystemVolume;
		int systemVolume;
		bool cancelDemo;
		bool cancelAlert;
		bool cancelAlarmRepeat;
		bool scheduleClock;
		bool scheduleDemo;
		bool scheduleAlarmRepeat;
		RenderRequest render;
		WifiIndicatorRequest wifiIndicator;

		PendingWork()
			: saveConfig(false),
			  playDing(false),
			  playAlarm(false),
			  stopAlarm(false),
			  stopAlertSound(false),
			  applySystemVolume(false),
			  systemVolume(3),
			  cancelDemo(false),
			  cancelAlert(false),
			  cancelAlarmRepeat(false),
			  scheduleClock(false),
			  scheduleDemo(false),
			  scheduleAlarmRepeat(false),
			  render(RENDER_NONE),
			  wifiIndicator(WIFI_INDICATOR_NONE) {
		}
	};

	AppStateManager();
	~AppStateManager();
	AppStateManager(const AppStateManager&);
	AppStateManager& operator=(const AppStateManager&);

	static uint64_t monotonicNowMs();
	void setStateLocked(AppState next, PendingWork &work);
	void enterState(AppState state, PendingWork &work);
	void exitState(AppState state, PendingWork &work);
	void handleInputLocked(InputEvent event, PendingWork &work);
	void handleEventLocked(AppEvent event, PendingWork &work);
	void handleAlertLocked(const AlertPayload &payload, PendingWork &work);
	void drainAlertQueueLocked(PendingWork &work);
	void adjustSystemVolumeLocked(int delta, PendingWork &work);
	void restoreRenderAfterVolumeOverlayLocked(PendingWork &work);
	void tickAlarmLocked(PendingWork &work);
	void pokeSettingsActivityLocked();
	void pokeUserActivityLocked();
	void setDisplaySleepingLocked(bool sleeping, PendingWork &work);
	void wakeDisplayLocked(PendingWork &work);
	void flushWork(const PendingWork &work);

	mutable Mutex mMutex;
	RegisterTimerFn mRegisterTimer;
	UnregisterTimerFn mUnregisterTimer;
	AppState mState;
	bool mReady;
	bool mDemoPending;
	bool mSettingsCommitOnExit;
	bool mDisplaySleeping;
	bool mAlertSound;
	bool mVolumeDirty;
	uint64_t mSettingsLastActivityMs;
	uint64_t mLastUserActivityMs;
	uint64_t mAlertDeadlineMs;
	uint64_t mNextAlertSoundMs;
	uint64_t mVolumeOverlayUntilMs;
	uint64_t mLastVolumeChangeMs;
	AlertPayload mAlertPayload;
	ClockPage mClock;
	AlertPage mAlert;
	SettingsPage mSettings;
	AlarmPage mAlarm;
	VolumePage mVolume;
};

#endif
