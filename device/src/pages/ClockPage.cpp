#include "pages/ClockPage.h"
#include "managers/TimeManager.h"
#include "utils/Painter.h"
#include <cstdio>

namespace {
const int kWidth = 52;
const int kHeight = 16;
const Color kWhite(255, 255, 255);
}

ClockPage::ClockPage()
	: PageBase("clock"),
	  mSurface(kWidth, kHeight),
	  mLastHour(-1),
	  mLastMinute(-1) {
}

ClockPage::~ClockPage() {
}

void ClockPage::draw() {
	render(true);
}

void ClockPage::onEnter() {
}

void ClockPage::onExit() {
}

void ClockPage::render(bool force) {
	struct tm local;
	if (!TimeManager::getLocalTime(local)) {
		return;
	}

	if (!force && local.tm_hour == mLastHour && local.tm_min == mLastMinute) {
		return;
	}

	mLastHour = local.tm_hour;
	mLastMinute = local.tm_min;

	char text[8];
	snprintf(text, sizeof(text), "%02d:%02d", local.tm_hour, local.tm_min);

	mSurface.clear();
	Painter &painter = Painter::getInstance();
	const int textWidth = painter.getTextWidth(text);
	const int x = (kWidth - textWidth) / 2;
	painter.drawText(mSurface, x, 10, text, kWhite);
	mSurface.extractRGB(mRgb);
	sendLedData(mRgb);
}

void ClockPage::showBlack() {
	mLastHour = -1;
	mLastMinute = -1;
	mSurface.clear();
	mSurface.extractRGB(mRgb);
	sendLedData(mRgb);
}
