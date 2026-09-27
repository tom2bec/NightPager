#include "managers/McuManager.h"
#include "managers/AudioManager.h"
#include "managers/KeyManager.h"
#include "managers/InputManager.h"
#include "managers/TimeManager.h"
#include "managers/TimeSyncManager.h"
#include "managers/HttpServer.h"
#include "app/AppStateManager.h"
#include "mcuProtocol/mcuProtoParse.h"
#include "base/log.h"
#include <os/SystemProperties.h>
#include <string>

static S_ACTIVITY_TIMEER REGISTER_ACTIVITY_TIMER_TAB[] = {
};

namespace {

void registerAppTimer(int id, int timeMs) {
	if (mActivityPtr) {
		mActivityPtr->registerUserTimer(id, timeMs);
	}
}

void unregisterAppTimer(int id) {
	if (mActivityPtr) {
		mActivityPtr->unregisterUserTimer(id);
	}
}

}

static void onUI_init() {
	static bool initialized = false;
	if (initialized) {
		return;
	}
	initialized = true;

	SystemProperties::setString("sys.zkapp.state", "running");

	TimeManager::initialize();
	TimeSyncManager::getInstance().start();

	McuManager::getInstance().initialize(
		new PixelMcuProto::McuParse("/dev/ttyS1", 1500000));

	std::string mcuVer;
	McuManager::getInstance().queryMcuVersion(mcuVer);
	LOGI_TRACE("NightPager: mcuVer [%s]", mcuVer.c_str());

	awtrix::AudioManager &audio = awtrix::AudioManager::getInstance();
	audio.setVolume(3);

	AppStateManager::getInstance().bindTimers(registerAppTimer, unregisterAppTimer);
	KeyManager::getInstance().start();
	HttpServer::getInstance().start();
}

static void onUI_intent(const Intent *intentPtr) {
	(void)intentPtr;
}

static void onUI_show() {
	InputManager::getInstance().start();
	AppStateManager::getInstance().start();
}

static void onUI_hide() {
	AppStateManager::getInstance().stop();
	InputManager::getInstance().stop();
}

static void onUI_quit() {
	HttpServer::getInstance().stop();
	TimeSyncManager::getInstance().stop();
	AppStateManager::getInstance().stop();
	InputManager::getInstance().stop();
}

static void onProtocolDataUpdate(const SProtocolData &data) {
	(void)data;
}

static bool onUI_Timer(int id) {
	return AppStateManager::getInstance().onTimer(id);
}
