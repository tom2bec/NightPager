#include "app/AppStateManager.h"
#include "app/AppEventQueue.h"
#include "app/TimerId.h"
#include "app/PersistentConfig.h"
#include "managers/AlarmScheduler.h"
#include "managers/AudioManager.h"
#include "managers/ConfigStore.h"
#include "managers/TimeManager.h"
#include <utils/GpioHelper.h>
#include "base/log.h"
#include <ctime>
#include <time.h>

namespace {
const bool kEnableDemoAlert = false;
const int kClockRefreshMs = 1000;
const int kDemoAlertMs = 3000;
const uint64_t kSettingsTimeoutMs = 10000;
const uint64_t kDisplaySleepMs = 10000;
const int kAlarmRepeatMs = 6000;
const uint64_t kAlertSoundRepeatMs = 1000;
const uint64_t kVolumeOverlayMs = 1500;
const uint64_t kVolumeSaveDebounceMs = 1500;
const char kDingPath[] = "/tmp/ui/audio/ding.mp3";
const char kAlarmPath[] = "/tmp/ui/audio/alarm.mp3";

const char *stateName(AppState state) {
	switch (state) {
	case AppState::IDLE_CLOCK:
		return "IDLE_CLOCK";
	case AppState::ALERT_ACTIVE:
		return "ALERT_ACTIVE";
	case AppState::SETTINGS:
		return "SETTINGS";
	case AppState::ALARM_RINGING:
		return "ALARM_RINGING";
	}
	return "?";
}

void setWifiIndicator(bool on) {
	if (GpioHelper::output("GPIO_06", on ? 1 : 0) != 0) {
		LOGE_TRACE("NightPager wifi indicator %s failed", on ? "on" : "off");
		return;
	}
	LOGI_TRACE("NightPager wifi indicator %s", on ? "on" : "off");
}
}

AppStateManager::AppStateManager()
	: mRegisterTimer(NULL),
	  mUnregisterTimer(NULL),
	  mState(AppState::IDLE_CLOCK),
	  mReady(false),
	  mDemoPending(kEnableDemoAlert),
	  mSettingsCommitOnExit(true),
	  mDisplaySleeping(false),
	  mAlertSound(true),
	  mVolumeDirty(false),
	  mSettingsLastActivityMs(0),
	  mLastUserActivityMs(0),
	  mAlertDeadlineMs(0),
	  mNextAlertSoundMs(0),
	  mVolumeOverlayUntilMs(0),
	  mLastVolumeChangeMs(0) {
}

AppStateManager::~AppStateManager() {
}

AppStateManager& AppStateManager::getInstance() {
	static AppStateManager instance;
	return instance;
}

uint64_t AppStateManager::monotonicNowMs() {
	struct timespec ts;
	if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) {
		return 0;
	}
	return static_cast<uint64_t>(ts.tv_sec) * 1000ULL +
			static_cast<uint64_t>(ts.tv_nsec) / 1000000ULL;
}

void AppStateManager::bindTimers(RegisterTimerFn registerTimer, UnregisterTimerFn unregisterTimer) {
	Mutex::Autolock lock(mMutex);
	mRegisterTimer = registerTimer;
	mUnregisterTimer = unregisterTimer;
}

void AppStateManager::start() {
	PersistentConfig persisted;
	const bool loaded = ConfigStore::load(persisted);

	PendingWork work;
	{
		Mutex::Autolock lock(mMutex);
		if (mReady) {
			exitState(mState, work);
			mReady = false;
		}
		work.cancelDemo = true;
		work.cancelAlert = true;
		work.cancelAlarmRepeat = true;

		if (loaded) {
			AlarmScheduler::getInstance().applyConfig(persisted.alarm);
		}
		const AlarmConfig alarm = AlarmScheduler::getInstance().config();
		LOGI_TRACE("NightPager alarm config: enabled=%s time=%02d:%02d volume=%d",
				alarm.enabled ? "true" : "false", alarm.hour, alarm.minute, alarm.systemVolume);

		setStateLocked(AppState::IDLE_CLOCK, work);
		work.applySystemVolume = true;
		work.systemVolume = alarm.systemVolume;
		work.scheduleClock = true;
		if (kEnableDemoAlert && mDemoPending) {
			work.scheduleDemo = true;
		}
	}
	flushWork(work);
}

void AppStateManager::stop() {
	PendingWork work;
	{
		Mutex::Autolock lock(mMutex);
		if (mReady) {
			exitState(mState, work);
			mReady = false;
		}
		work.cancelDemo = true;
		work.cancelAlert = true;
		work.cancelAlarmRepeat = true;
	}
	flushWork(work);
	if (mUnregisterTimer) {
		mUnregisterTimer(TIMER_CLOCK_REFRESH);
	}
}

void AppStateManager::setState(AppState next) {
	PendingWork work;
	{
		Mutex::Autolock lock(mMutex);
		setStateLocked(next, work);
	}
	flushWork(work);
}

AppState AppStateManager::getState() const {
	Mutex::Autolock lock(mMutex);
	return mState;
}

void AppStateManager::handleInput(InputEvent event) {
	PendingWork work;
	{
		Mutex::Autolock lock(mMutex);
		handleInputLocked(event, work);
	}
	flushWork(work);
}

void AppStateManager::handleEvent(AppEvent event) {
	PendingWork work;
	{
		Mutex::Autolock lock(mMutex);
		handleEventLocked(event, work);
	}
	flushWork(work);
}

void AppStateManager::handleAlert(const AlertPayload &payload) {
	PendingWork work;
	{
		Mutex::Autolock lock(mMutex);
		handleAlertLocked(payload, work);
	}
	flushWork(work);
}

bool AppStateManager::onTimer(int id) {
	PendingWork work;
	bool keep = true;
	{
		Mutex::Autolock lock(mMutex);
		switch (id) {
		case TIMER_CLOCK_REFRESH:
			tickAlarmLocked(work);
			if (mState == AppState::SETTINGS && mReady) {
				const uint64_t now = monotonicNowMs();
				if (now >= mSettingsLastActivityMs &&
						(now - mSettingsLastActivityMs) >= kSettingsTimeoutMs) {
					LOGI_TRACE("NightPager settings timeout");
					setStateLocked(AppState::IDLE_CLOCK, work);
				}
			}
			if (mState == AppState::ALERT_ACTIVE && mReady) {
				const uint64_t now = monotonicNowMs();
				if (now >= mAlertDeadlineMs) {
					setStateLocked(AppState::IDLE_CLOCK, work);
				} else if (mAlertSound && mNextAlertSoundMs != 0 &&
						now >= mNextAlertSoundMs) {
					work.playDing = true;
					mNextAlertSoundMs = now + kAlertSoundRepeatMs;
					LOGI_TRACE("NightPager alert sound repeat");
				}
			}
			drainAlertQueueLocked(work);
			{
				const uint64_t now = monotonicNowMs();
				if (mVolumeOverlayUntilMs != 0 && now >= mVolumeOverlayUntilMs) {
					mVolumeOverlayUntilMs = 0;
					if (work.render == RENDER_NONE) {
						restoreRenderAfterVolumeOverlayLocked(work);
					}
				}
				if (mVolumeDirty &&
						now >= mLastVolumeChangeMs &&
						(now - mLastVolumeChangeMs) >= kVolumeSaveDebounceMs) {
					work.saveConfig = true;
					mVolumeDirty = false;
				}
			}
			if (mVolumeOverlayUntilMs == 0 &&
					mState == AppState::IDLE_CLOCK && mReady && !mDisplaySleeping) {
				const uint64_t now = monotonicNowMs();
				if (now >= mLastUserActivityMs &&
						(now - mLastUserActivityMs) >= kDisplaySleepMs) {
					setDisplaySleepingLocked(true, work);
					work.render = RENDER_BLACK;
					LOGI_TRACE("NightPager display sleep");
				} else if (work.render == RENDER_NONE) {
					work.render = RENDER_CLOCK_TICK;
				}
			}
			keep = true;
			break;
		case TIMER_DEMO_ALERT:
			if (mDemoPending) {
				mDemoPending = false;
				handleEventLocked(AppEvent::DEMO_ALERT, work);
			}
			keep = false;
			break;
		case TIMER_ALERT_TIMEOUT:
			if (mState == AppState::ALERT_ACTIVE) {
				setStateLocked(AppState::IDLE_CLOCK, work);
			}
			keep = false;
			break;
		case TIMER_ALARM_REPEAT:
			if (mState == AppState::ALARM_RINGING) {
				work.playAlarm = true;
				keep = true;
			} else {
				keep = false;
			}
			break;
		default:
			keep = true;
			break;
		}
	}
	flushWork(work);
	return keep;
}

void AppStateManager::setStateLocked(AppState next, PendingWork &work) {
	if (mReady && mState == next) {
		return;
	}
	mVolumeOverlayUntilMs = 0;
	if (mReady) {
		exitState(mState, work);
	}
	mState = next;
	mReady = true;
	enterState(mState, work);
}

void AppStateManager::enterState(AppState state, PendingWork &work) {
	LOGI_TRACE("NightPager state: %s", stateName(state));
	switch (state) {
	case AppState::IDLE_CLOCK:
		setDisplaySleepingLocked(false, work);
		pokeUserActivityLocked();
		work.render = RENDER_CLOCK_FORCE;
		break;
	case AppState::ALERT_ACTIVE: {
		setDisplaySleepingLocked(false, work);
		work.render = RENDER_ALERT;
		const uint64_t now = monotonicNowMs();
		mAlertDeadlineMs = now +
				static_cast<uint64_t>(mAlertPayload.durationSeconds) * 1000ULL;
		if (mAlertSound) {
			work.playDing = true;
			mNextAlertSoundMs = now + kAlertSoundRepeatMs;
		} else {
			mNextAlertSoundMs = 0;
		}
		break;
	}
	case AppState::SETTINGS:
		setDisplaySleepingLocked(false, work);
		mSettingsCommitOnExit = true;
		mSettings.begin();
		pokeSettingsActivityLocked();
		work.render = RENDER_SETTINGS;
		break;
	case AppState::ALARM_RINGING:
		AlarmScheduler::getInstance().cancelSnooze();
		setDisplaySleepingLocked(false, work);
		work.render = RENDER_ALARM;
		work.playAlarm = true;
		work.scheduleAlarmRepeat = true;
		work.applySystemVolume = true;
		work.systemVolume = AlarmScheduler::getInstance().getSystemVolume();
		break;
	}
}

void AppStateManager::exitState(AppState state, PendingWork &work) {
	switch (state) {
	case AppState::IDLE_CLOCK:
		work.cancelDemo = true;
		break;
	case AppState::ALERT_ACTIVE:
		work.cancelAlert = true;
		work.stopAlertSound = true;
		mAlertDeadlineMs = 0;
		mNextAlertSoundMs = 0;
		if (mAlertSound) {
			LOGI_TRACE("NightPager alert sound stopped");
		}
		break;
	case AppState::SETTINGS:
		if (mSettingsCommitOnExit) {
			const AlarmConfig draft = mSettings.draft();
			AlarmScheduler::getInstance().applyConfig(draft);
			work.saveConfig = true;
			work.applySystemVolume = true;
			work.systemVolume = draft.systemVolume;
			mVolumeDirty = false;
			LOGI_TRACE("NightPager alarm edit commit=%02d:%02d volume=%d",
					draft.hour, draft.minute, draft.systemVolume);
		} else {
			LOGI_TRACE("NightPager alarm edit cancelled");
		}
		break;
	case AppState::ALARM_RINGING:
		work.cancelAlarmRepeat = true;
		work.stopAlarm = true;
		LOGI_TRACE("NightPager alarm stopped");
		break;
	}
}

void AppStateManager::handleInputLocked(InputEvent event, PendingWork &work) {
	if (!mReady) {
		return;
	}

	if (event == InputEvent::LEFT_BUTTON) {
		adjustSystemVolumeLocked(-1, work);
		return;
	}
	if (event == InputEvent::RIGHT_BUTTON) {
		adjustSystemVolumeLocked(1, work);
		return;
	}

	switch (mState) {
	case AppState::IDLE_CLOCK:
		if (mDisplaySleeping) {
			if (event == InputEvent::CLICK) {
				wakeDisplayLocked(work);
			}
			break;
		}
		switch (event) {
		case InputEvent::ROTATE_LEFT:
		case InputEvent::ROTATE_RIGHT:
		case InputEvent::CLICK:
		case InputEvent::LONG_PRESS:
			pokeUserActivityLocked();
			setStateLocked(AppState::SETTINGS, work);
			break;
		case InputEvent::CENTER_BUTTON:
		case InputEvent::LEFT_BUTTON:
		case InputEvent::RIGHT_BUTTON:
			break;
		}
		break;
	case AppState::ALERT_ACTIVE:
		break;
	case AppState::SETTINGS:
		switch (event) {
		case InputEvent::ROTATE_LEFT:
			mSettings.adjust(-1);
			pokeSettingsActivityLocked();
			work.render = RENDER_SETTINGS;
			break;
		case InputEvent::ROTATE_RIGHT:
			mSettings.adjust(1);
			pokeSettingsActivityLocked();
			work.render = RENDER_SETTINGS;
			break;
		case InputEvent::CLICK:
		case InputEvent::LONG_PRESS:
			if (mSettings.advance()) {
				setStateLocked(AppState::IDLE_CLOCK, work);
			} else {
				pokeSettingsActivityLocked();
				work.render = RENDER_SETTINGS;
			}
			break;
		case InputEvent::CENTER_BUTTON:
		case InputEvent::LEFT_BUTTON:
		case InputEvent::RIGHT_BUTTON:
			break;
		}
		break;
	case AppState::ALARM_RINGING:
		switch (event) {
		case InputEvent::CLICK:
		case InputEvent::LONG_PRESS:
			setStateLocked(AppState::IDLE_CLOCK, work);
			break;
		case InputEvent::CENTER_BUTTON:
			AlarmScheduler::getInstance().snoozeForMinutes(
					AlarmScheduler::kSnoozeMinutes);
			setStateLocked(AppState::IDLE_CLOCK, work);
			break;
		case InputEvent::LEFT_BUTTON:
		case InputEvent::RIGHT_BUTTON:
		case InputEvent::ROTATE_LEFT:
		case InputEvent::ROTATE_RIGHT:
			break;
		}
		break;
	}
}

void AppStateManager::handleEventLocked(AppEvent event, PendingWork &work) {
	switch (event) {
	case AppEvent::ALARM_DUE:
		if (mState == AppState::SETTINGS) {
			mSettingsCommitOnExit = false;
		}
		if (mState != AppState::ALARM_RINGING) {
			setStateLocked(AppState::ALARM_RINGING, work);
		}
		break;
	case AppEvent::DEMO_ALERT: {
		if (mState == AppState::ALARM_RINGING) {
			return;
		}
		if (mState == AppState::IDLE_CLOCK && mReady) {
			AlertPayload demo;
			demo.title = "ALERT";
			demo.message = "NIGHTPAGER";
			demo.durationSeconds = 5;
			demo.sound = true;
			handleAlertLocked(demo, work);
		}
		break;
	}
	case AppEvent::ALERT_RECEIVED:
		break;
	}
}

void AppStateManager::handleAlertLocked(const AlertPayload &payload, PendingWork &work) {
	if (!mReady || mState == AppState::ALARM_RINGING) {
		return;
	}
	mAlertPayload = payload;
	mAlertSound = payload.sound;
	LOGI_TRACE("NightPager alert title=%s duration=%d sound=%s",
			payload.title.c_str(),
			payload.durationSeconds,
			payload.sound ? "true" : "false");
	if (mState == AppState::SETTINGS) {
		mSettingsCommitOnExit = false;
	}
	setStateLocked(AppState::ALERT_ACTIVE, work);
}

void AppStateManager::drainAlertQueueLocked(PendingWork &work) {
	if (!mReady) {
		return;
	}
	if (mState == AppState::ALARM_RINGING || mState == AppState::ALERT_ACTIVE) {
		return;
	}
	AlertPayload incoming;
	if (AppEventQueue::getInstance().tryPop(incoming)) {
		handleAlertLocked(incoming, work);
	}
}

void AppStateManager::adjustSystemVolumeLocked(int delta, PendingWork &work) {
	if (mDisplaySleeping) {
		setDisplaySleepingLocked(false, work);
		pokeUserActivityLocked();
	} else if (mState == AppState::IDLE_CLOCK) {
		pokeUserActivityLocked();
	} else if (mState == AppState::SETTINGS) {
		pokeSettingsActivityLocked();
	}

	AlarmScheduler &scheduler = AlarmScheduler::getInstance();
	scheduler.setSystemVolume(scheduler.getSystemVolume() + delta);
	const int volume = scheduler.getSystemVolume();
	if (mState == AppState::SETTINGS) {
		mSettings.syncSystemVolume(volume);
	}

	work.applySystemVolume = true;
	work.systemVolume = volume;
	work.render = RENDER_VOLUME;
	mVolumeOverlayUntilMs = monotonicNowMs() + kVolumeOverlayMs;
	mVolumeDirty = true;
	mLastVolumeChangeMs = monotonicNowMs();
	LOGI_TRACE("NightPager volume=%d", volume);
}

void AppStateManager::restoreRenderAfterVolumeOverlayLocked(PendingWork &work) {
	if (!mReady) {
		return;
	}
	switch (mState) {
	case AppState::IDLE_CLOCK:
		if (mDisplaySleeping) {
			work.render = RENDER_BLACK;
		} else {
			work.render = RENDER_CLOCK_FORCE;
		}
		break;
	case AppState::ALERT_ACTIVE:
		work.render = RENDER_ALERT;
		break;
	case AppState::SETTINGS:
		work.render = RENDER_SETTINGS;
		break;
	case AppState::ALARM_RINGING:
		work.render = RENDER_ALARM;
		break;
	}
}

void AppStateManager::tickAlarmLocked(PendingWork &work) {
	struct tm local;
	if (!TimeManager::getLocalTime(local)) {
		return;
	}
	if (AlarmScheduler::getInstance().tick(local)) {
		LOGI_TRACE("NightPager alarm due");
		handleEventLocked(AppEvent::ALARM_DUE, work);
	}
}

void AppStateManager::pokeSettingsActivityLocked() {
	mSettingsLastActivityMs = monotonicNowMs();
	LOGI_TRACE("NightPager settings activity");
}

void AppStateManager::pokeUserActivityLocked() {
	mLastUserActivityMs = monotonicNowMs();
}

void AppStateManager::setDisplaySleepingLocked(bool sleeping, PendingWork &work) {
	if (mDisplaySleeping == sleeping) {
		return;
	}
	mDisplaySleeping = sleeping;
	work.wifiIndicator = sleeping ? WIFI_INDICATOR_OFF : WIFI_INDICATOR_ON;
}

void AppStateManager::wakeDisplayLocked(PendingWork &work) {
	setDisplaySleepingLocked(false, work);
	pokeUserActivityLocked();
	work.render = RENDER_CLOCK_FORCE;
	LOGI_TRACE("NightPager display wake");
}

void AppStateManager::flushWork(const PendingWork &work) {
	if (work.cancelDemo && mUnregisterTimer) {
		mUnregisterTimer(TIMER_DEMO_ALERT);
	}
	if (work.cancelAlert && mUnregisterTimer) {
		mUnregisterTimer(TIMER_ALERT_TIMEOUT);
	}
	if (work.cancelAlarmRepeat && mUnregisterTimer) {
		mUnregisterTimer(TIMER_ALARM_REPEAT);
	}
	if (work.scheduleClock && mRegisterTimer) {
		mRegisterTimer(TIMER_CLOCK_REFRESH, kClockRefreshMs);
	}
	if (work.scheduleDemo && mRegisterTimer) {
		mRegisterTimer(TIMER_DEMO_ALERT, kDemoAlertMs);
	}
	if (work.scheduleAlarmRepeat && mRegisterTimer) {
		mRegisterTimer(TIMER_ALARM_REPEAT, kAlarmRepeatMs);
	}

	if (work.saveConfig) {
		PersistentConfig persisted;
		persisted.version = 3;
		persisted.alarm = AlarmScheduler::getInstance().config();
		if (ConfigStore::save(persisted)) {
			mVolumeDirty = false;
			LOGI_TRACE("NightPager volume saved=%d", persisted.alarm.systemVolume);
		}
	}

	if (work.applySystemVolume) {
		awtrix::AudioManager::getInstance().setVolume(work.systemVolume);
	}
	if (work.stopAlarm || work.stopAlertSound) {
		awtrix::AudioManager::getInstance().stopAudio();
	}
	if (work.playDing) {
		awtrix::AudioManager::getInstance().playAudio(kDingPath);
	}
	if (work.playAlarm) {
		awtrix::AudioManager::getInstance().playAudio(kAlarmPath);
	}

	if (work.wifiIndicator == WIFI_INDICATOR_ON) {
		setWifiIndicator(true);
	}

	switch (work.render) {
	case RENDER_CLOCK_FORCE:
		mClock.render(true);
		break;
	case RENDER_CLOCK_TICK:
		mClock.render(false);
		break;
	case RENDER_ALERT:
		mAlert.render(mAlertPayload.title, mAlertPayload.message);
		break;
	case RENDER_SETTINGS:
		mSettings.render();
		break;
	case RENDER_ALARM:
		mAlarm.render(AlarmScheduler::getInstance().getHour(),
				AlarmScheduler::getInstance().getMinute());
		break;
	case RENDER_VOLUME:
		mVolume.render(work.systemVolume);
		break;
	case RENDER_BLACK:
		mClock.showBlack();
		break;
	case RENDER_NONE:
		break;
	}

	if (work.wifiIndicator == WIFI_INDICATOR_OFF) {
		setWifiIndicator(false);
	}
}
