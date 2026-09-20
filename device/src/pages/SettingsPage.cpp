#include "pages/SettingsPage.h"
#include "utils/Painter.h"
#include "base/log.h"
#include <cstdio>

namespace {
const int kWidth = 52;
const int kHeight = 16;
const Color kWhite(255, 255, 255);
const int kMinBrightness = 1;
const int kMaxBrightness = 10;
}

SettingsPage::SettingsPage()
	: PageBase("settings"),
	  mSurface(kWidth, kHeight),
	  mBrightness(5) {
}

SettingsPage::~SettingsPage() {
}

void SettingsPage::draw() {
	render();
}

void SettingsPage::onEnter() {
}

void SettingsPage::onExit() {
}

void SettingsPage::adjust(int delta) {
	int next = mBrightness + delta;
	if (next < kMinBrightness) {
		next = kMinBrightness;
	}
	if (next > kMaxBrightness) {
		next = kMaxBrightness;
	}
	mBrightness = next;
	LOGI_TRACE("NightPager settings brightness=%d", mBrightness);
	render();
}

void SettingsPage::render() {
	mSurface.clear();
	Painter &painter = Painter::getInstance();

	const char *label = "BRIGHT";
	char value[8];
	snprintf(value, sizeof(value), "%d", mBrightness);

	const int labelWidth = painter.getTextWidth(label);
	const int valueWidth = painter.getTextWidth(value);
	painter.drawText(mSurface, (kWidth - labelWidth) / 2, 6, label, kWhite);
	painter.drawText(mSurface, (kWidth - valueWidth) / 2, 13, value, kWhite);
	mSurface.extractRGB(mRgb);
	sendLedData(mRgb);
}
