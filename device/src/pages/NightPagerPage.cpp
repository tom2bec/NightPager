#include "pages/NightPagerPage.h"
#include "utils/Surface.h"
#include "utils/Painter.h"
#include "managers/AudioManager.h"
#include <base/base.h>
#include <manager/ConfigManager.h>
#include <utils/Log.h>

namespace {

const int kDisplayWidth = 52;
const int kDisplayHeight = 16;
const Color kBlack(0, 0, 0);
const Color kWhite(255, 255, 255);
const char kBannerText[] = "NIGHTPAGER";
const int kVolume = 3;

bool pathIsTmp(const std::string& path) {
	return path.compare(0, 5, "/tmp/") == 0;
}

std::string dingPath() {
	static const char* kCandidates[] = {
		"/tmp/ui/audio/ding.mp3",
		"/tmp/ui/ding.mp3",
		"/tmp/ding.mp3"
	};

	for (size_t i = 0; i < sizeof(kCandidates) / sizeof(kCandidates[0]); ++i) {
		if (base::exists(kCandidates[i])) {
			return kCandidates[i];
		}
	}

	std::string viaCfg = CONFIGMANAGER->getResFilePath("ding.mp3");
	if (pathIsTmp(viaCfg) && base::exists(viaCfg)) {
		return viaCfg;
	}

	viaCfg = CONFIGMANAGER->getResFilePath("audio/ding.mp3");
	if (pathIsTmp(viaCfg) && base::exists(viaCfg)) {
		return viaCfg;
	}

	return "/tmp/ui/audio/ding.mp3";
}

}  // namespace

NightPagerPage::NightPagerPage()
	: PageBase("NightPager"),
	  mState(STATE_BLACK) {
}

NightPagerPage::~NightPagerPage() {
}

void NightPagerPage::onEnter() {
	showBlack();
}

void NightPagerPage::onExit() {
	stopDing();
	showBlack();
}

void NightPagerPage::showBlack() {
	mState = STATE_BLACK;
	stopDing();
	draw();
}

void NightPagerPage::showBanner() {
	mState = STATE_BANNER;
	draw();
	playDing();
}

void NightPagerPage::draw() {
	Surface surface(kDisplayWidth, kDisplayHeight, kBlack);

	if (mState == STATE_BANNER) {
		Painter& painter = Painter::getInstance();
		const int textWidth = painter.getTextWidth(kBannerText);
		const int x = (kDisplayWidth - textWidth) / 2;
		const int y = 10;
		painter.drawText(surface, x, y, kBannerText, kWhite);
	}

	std::vector<uint8_t> data;
	surface.extractRGB(data);
	sendLedData(data);
}

void NightPagerPage::playDing() {
	const std::string path = dingPath();
	if (!base::exists(path)) {
		LOGE_TRACE("NightPager: ding.mp3 missing at %s", path.c_str());
		return;
	}

	awtrix::AudioManager& audio = awtrix::AudioManager::getInstance();
	audio.setVolume(kVolume);
	audio.playAudio(path);
}

void NightPagerPage::stopDing() {
	awtrix::AudioManager::getInstance().stopAudio();
}
