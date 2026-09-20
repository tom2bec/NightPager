#include "managers/InputManager.h"
#include "managers/KeyManager.h"
#include "app/AppStateManager.h"
#include "app/InputEvent.h"
#include "base/log.h"
#include <sys/time.h>

namespace {
const int64_t kLongPressMs = 1100;
}

InputManager::InputManager()
	: mStarted(false),
	  mKnobDown(false),
	  mKnobDownMs(0) {
}

InputManager::~InputManager() {
	stop();
}

InputManager& InputManager::getInstance() {
	static InputManager instance;
	return instance;
}

int64_t InputManager::nowMs() {
	struct timeval tv;
	gettimeofday(&tv, NULL);
	return static_cast<int64_t>(tv.tv_sec) * 1000 + tv.tv_usec / 1000;
}

void InputManager::start() {
	if (mStarted) {
		return;
	}
	mStarted = true;
	mKnobDown = false;
	KeyManager::getInstance().addKeyEventCallback(onHardwareKey);
}

void InputManager::stop() {
	if (!mStarted) {
		return;
	}
	KeyManager::getInstance().removeKeyEventCallback(onHardwareKey);
	mStarted = false;
	mKnobDown = false;
}

void InputManager::onHardwareKey(int keyCode, int keyStatus) {
	InputManager::getInstance().handleHardwareKey(keyCode, keyStatus);
}

void InputManager::handleHardwareKey(int keyCode, int keyStatus) {
	AppStateManager &app = AppStateManager::getInstance();

	switch (keyCode) {
	case E_KEYCODE_CLOCKWISE:
		LOGI_TRACE("NightPager input: ROTATE_RIGHT");
		app.handleInput(InputEvent::ROTATE_RIGHT);
		break;
	case E_KEYCODE_ANTI_CLOCKWISE:
		LOGI_TRACE("NightPager input: ROTATE_LEFT");
		app.handleInput(InputEvent::ROTATE_LEFT);
		break;
	case E_KEYCODE_KNOB_BUTTON:
	case E_KEYCODE_MIDDLE_BUTTON:
		if (keyStatus == 1) {
			mKnobDown = true;
			mKnobDownMs = nowMs();
			return;
		}
		if (keyStatus == 0) {
			const int64_t held = mKnobDown ? (nowMs() - mKnobDownMs) : 0;
			mKnobDown = false;
			if (held >= kLongPressMs) {
				LOGI_TRACE("NightPager input: LONG_PRESS");
				app.handleInput(InputEvent::LONG_PRESS);
			} else {
				LOGI_TRACE("NightPager input: CLICK");
				app.handleInput(InputEvent::CLICK);
			}
		}
		break;
	default:
		break;
	}
}
