#include "mainActivity.h"

static mainActivity* mActivityPtr;

REGISTER_ACTIVITY(mainActivity);

typedef struct {
	int id;
	int time;
} S_ACTIVITY_TIMEER;

#include "logic/mainLogic.cc"

mainActivity::mainActivity() {
}

mainActivity::~mainActivity() {
	unregisterProtocolDataUpdateListener(onProtocolDataUpdate);
	onUI_quit();
	mActivityPtr = NULL;
}

const char* mainActivity::getAppName() const {
	return "main.ftu";
}

void mainActivity::onCreate() {
	Activity::onCreate();
	mActivityPtr = this;
	onUI_init();
	registerProtocolDataUpdateListener(onProtocolDataUpdate);
	registerActivityTimers();
}

void mainActivity::onResume() {
	Activity::onResume();
	onUI_show();
}

void mainActivity::onPause() {
	Activity::onPause();
	onUI_hide();
}

void mainActivity::onIntent(const Intent *intentPtr) {
	Activity::onIntent(intentPtr);
	onUI_intent(intentPtr);
}

bool mainActivity::onTimer(int id) {
	return onUI_Timer(id);
}

void mainActivity::registerActivityTimers() {
	int tablen = sizeof(REGISTER_ACTIVITY_TIMER_TAB) / sizeof(S_ACTIVITY_TIMEER);
	for (int i = 0; i < tablen; ++i) {
		S_ACTIVITY_TIMEER temp = REGISTER_ACTIVITY_TIMER_TAB[i];
		registerTimer(temp.id, temp.time);
	}
}

void mainActivity::registerUserTimer(int id, int time) {
	registerTimer(id, time);
}

void mainActivity::unregisterUserTimer(int id) {
	unregisterTimer(id);
}

void mainActivity::resetUserTimer(int id, int time) {
	resetTimer(id, time);
}
