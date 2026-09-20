#include "app/AppStateManager.h"
#include "app/TimerId.h"
#include "managers/AudioManager.h"
#include "base/log.h"

namespace {
const int kClockRefreshMs = 1000;
const int kDemoAlertMs = 3000;
const int kAlertTimeoutMs = 5000;
const int kSettingsTimeoutMs = 10000;
const char kDingPath[] = "/tmp/ui/audio/ding.mp3";

const char *stateName(AppState state) {
	switch (state) {
	case AppState::IDLE_CLOCK:
		return "IDLE_CLOCK";
	case AppState::ALERT_ACTIVE:
		return "ALERT_ACTIVE";
	case AppState::SETTINGS:
		return "SETTINGS";
	}
	return "?";
}
}

AppStateManager::AppStateManager()
	: mRegisterTimer(NULL),
	  mUnregisterTimer(NULL),
	  mState(AppState::IDLE_CLOCK),
	  mReady(false),
	  mDemoPending(true) {
}

AppStateManager::~AppStateManager() {
}

AppStateManager& AppStateManager::getInstance() {
	static AppStateManager instance;
	return instance;
}

void AppStateManager::bindTimers(RegisterTimerFn registerTimer, UnregisterTimerFn unregisterTimer) {
	Mutex::Autolock lock(mMutex);
	mRegisterTimer = registerTimer;
	mUnregisterTimer = unregisterTimer;
}

void AppStateManager::start() {
	Mutex::Autolock lock(mMutex);
	if (mReady) {
		exitState(mState);
		mReady = false;
	}
	setStateLocked(AppState::IDLE_CLOCK);
	if (mDemoPending) {
		scheduleTimer(TIMER_DEMO_ALERT, kDemoAlertMs);
	}
}

void AppStateManager::stop() {
	Mutex::Autolock lock(mMutex);
	if (mReady) {
		exitState(mState);
		mReady = false;
	}
	cancelTimer(TIMER_CLOCK_REFRESH);
	cancelTimer(TIMER_DEMO_ALERT);
	cancelTimer(TIMER_ALERT_TIMEOUT);
	cancelTimer(TIMER_SETTINGS_TIMEOUT);
}

void AppStateManager::setState(AppState next) {
	Mutex::Autolock lock(mMutex);
	setStateLocked(next);
}

AppState AppStateManager::getState() const {
	Mutex::Autolock lock(mMutex);
	return mState;
}

void AppStateManager::handleInput(InputEvent event) {
	Mutex::Autolock lock(mMutex);
	handleInputLocked(event);
}

bool AppStateManager::onTimer(int id) {
	Mutex::Autolock lock(mMutex);
	switch (id) {
	case TIMER_CLOCK_REFRESH:
		if (mState == AppState::IDLE_CLOCK && mReady) {
			mClock.render(false);
			return true;
		}
		return false;
	case TIMER_DEMO_ALERT:
		if (mDemoPending && mState == AppState::IDLE_CLOCK && mReady) {
			mDemoPending = false;
			LOGI_TRACE("NightPager alert demo");
			setStateLocked(AppState::ALERT_ACTIVE);
		} else {
			mDemoPending = false;
		}
		return false;
	case TIMER_ALERT_TIMEOUT:
		if (mState == AppState::ALERT_ACTIVE) {
			setStateLocked(AppState::IDLE_CLOCK);
		}
		return false;
	case TIMER_SETTINGS_TIMEOUT:
		if (mState == AppState::SETTINGS) {
			setStateLocked(AppState::IDLE_CLOCK);
		}
		return false;
	default:
		return true;
	}
}

void AppStateManager::setStateLocked(AppState next) {
	if (mReady && mState == next) {
		return;
	}
	if (mReady) {
		exitState(mState);
	}
	mState = next;
	mReady = true;
	enterState(mState);
}

void AppStateManager::enterState(AppState state) {
	LOGI_TRACE("NightPager state: %s", stateName(state));
	switch (state) {
	case AppState::IDLE_CLOCK:
		mClock.render(true);
		scheduleTimer(TIMER_CLOCK_REFRESH, kClockRefreshMs);
		break;
	case AppState::ALERT_ACTIVE:
		mAlert.render();
		awtrix::AudioManager::getInstance().playAudio(kDingPath);
		scheduleTimer(TIMER_ALERT_TIMEOUT, kAlertTimeoutMs);
		break;
	case AppState::SETTINGS:
		mSettings.render();
		scheduleTimer(TIMER_SETTINGS_TIMEOUT, kSettingsTimeoutMs);
		break;
	}
}

void AppStateManager::exitState(AppState state) {
	switch (state) {
	case AppState::IDLE_CLOCK:
		cancelTimer(TIMER_CLOCK_REFRESH);
		cancelTimer(TIMER_DEMO_ALERT);
		break;
	case AppState::ALERT_ACTIVE:
		cancelTimer(TIMER_ALERT_TIMEOUT);
		break;
	case AppState::SETTINGS:
		cancelTimer(TIMER_SETTINGS_TIMEOUT);
		break;
	}
}

void AppStateManager::handleInputLocked(InputEvent event) {
	if (!mReady) {
		return;
	}

	switch (mState) {
	case AppState::IDLE_CLOCK:
		switch (event) {
		case InputEvent::ROTATE_LEFT:
		case InputEvent::ROTATE_RIGHT:
		case InputEvent::CLICK:
		case InputEvent::LONG_PRESS:
			setStateLocked(AppState::SETTINGS);
			break;
		}
		break;
	case AppState::ALERT_ACTIVE:
		break;
	case AppState::SETTINGS:
		switch (event) {
		case InputEvent::ROTATE_LEFT:
			mSettings.adjust(-1);
			cancelTimer(TIMER_SETTINGS_TIMEOUT);
			scheduleTimer(TIMER_SETTINGS_TIMEOUT, kSettingsTimeoutMs);
			break;
		case InputEvent::ROTATE_RIGHT:
			mSettings.adjust(1);
			cancelTimer(TIMER_SETTINGS_TIMEOUT);
			scheduleTimer(TIMER_SETTINGS_TIMEOUT, kSettingsTimeoutMs);
			break;
		case InputEvent::CLICK:
		case InputEvent::LONG_PRESS:
			setStateLocked(AppState::IDLE_CLOCK);
			break;
		}
		break;
	}
}

void AppStateManager::scheduleTimer(int id, int timeMs) {
	if (mRegisterTimer) {
		mRegisterTimer(id, timeMs);
	}
}

void AppStateManager::cancelTimer(int id) {
	if (mUnregisterTimer) {
		mUnregisterTimer(id);
	}
}
