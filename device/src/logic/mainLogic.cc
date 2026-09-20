#include "managers/McuManager.h"
#include "managers/AudioManager.h"
#include "mcuProtocol/mcuProtoParse.h"
#include "pages/PageBase.h"
#include "utils/Surface.h"
#include "utils/Painter.h"
#include "base/log.h"
#include <os/SystemProperties.h>
#include <vector>

#define TIMER_SHOW_BANNER 1
#define TIMER_HIDE_BANNER 2

static S_ACTIVITY_TIMEER REGISTER_ACTIVITY_TIMER_TAB[] = {
};

namespace {

const int kDisplayWidth = 52;
const int kDisplayHeight = 16;
const Color kBlack(0, 0, 0);
const Color kWhite(255, 255, 255);
const char kBannerText[] = "NIGHTPAGER";

class OfficialLedSender : public PageBase {
public:
	OfficialLedSender() : PageBase("diagLed") {}
	virtual void draw() {}
	virtual void onEnter() {}
	virtual void onExit() {}
	void send(const std::vector<uint8_t> &rgbData) {
		sendLedData(rgbData);
	}
};

OfficialLedSender sLedSender;

void sendBlackFrame() {
	Surface surface(kDisplayWidth, kDisplayHeight, kBlack);
	std::vector<uint8_t> rgbData;
	surface.extractRGB(rgbData);
	sLedSender.send(rgbData);
}

void sendBannerFrame() {
	Surface surface(kDisplayWidth, kDisplayHeight, kBlack);
	Painter &painter = Painter::getInstance();
	const int textWidth = painter.getTextWidth(kBannerText);
	const int x = (kDisplayWidth - textWidth) / 2;
	const int y = 10;
	painter.drawText(surface, x, y, kBannerText, kWhite);
	std::vector<uint8_t> rgbData;
	surface.extractRGB(rgbData);
	sLedSender.send(rgbData);
}

void playBannerDing() {
	awtrix::AudioManager::getInstance().playAudio("/tmp/ui/audio/ding.mp3");
}

void cancelVisualTimers() {
	if (!mActivityPtr) {
		return;
	}
	mActivityPtr->unregisterUserTimer(TIMER_SHOW_BANNER);
	mActivityPtr->unregisterUserTimer(TIMER_HIDE_BANNER);
}

}  // namespace

static void onUI_init() {
	static bool initialized = false;
	if (initialized) {
		return;
	}
	initialized = true;

	SystemProperties::setString("sys.zkapp.state", "running");

	McuManager::getInstance().initialize(
		new PixelMcuProto::McuParse("/dev/ttyS1", 1500000));

	std::string mcuVer;
	McuManager::getInstance().queryMcuVersion(mcuVer);
	LOGI_TRACE("NightPager: mcuVer [%s]", mcuVer.c_str());

	awtrix::AudioManager &audio = awtrix::AudioManager::getInstance();
	audio.setVolume(3);
}

static void onUI_intent(const Intent *intentPtr) {
	(void)intentPtr;
}

static void onUI_show() {
	sendBlackFrame();
	cancelVisualTimers();
	if (mActivityPtr) {
		mActivityPtr->registerUserTimer(TIMER_SHOW_BANNER, 3000);
	}
}

static void onUI_hide() {
	cancelVisualTimers();
}

static void onUI_quit() {
	cancelVisualTimers();
}

static void onProtocolDataUpdate(const SProtocolData &data) {
	(void)data;
}

static bool onUI_Timer(int id) {
	switch (id) {
	case TIMER_SHOW_BANNER:
		sendBannerFrame();
		playBannerDing();
		if (mActivityPtr) {
			mActivityPtr->registerUserTimer(TIMER_HIDE_BANNER, 5000);
		}
		return false;
	case TIMER_HIDE_BANNER:
		sendBlackFrame();
		return false;
	default:
		return true;
	}
}
