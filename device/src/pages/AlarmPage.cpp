#include "pages/AlarmPage.h"
#include "utils/Painter.h"
#include <cstdio>

namespace {
const int kWidth = 52;
const int kHeight = 16;
const Color kWhite(255, 255, 255);
}

AlarmPage::AlarmPage()
	: PageBase("alarm"),
	  mSurface(kWidth, kHeight) {
}

AlarmPage::~AlarmPage() {
}

void AlarmPage::draw() {
}

void AlarmPage::onEnter() {
}

void AlarmPage::onExit() {
}

void AlarmPage::render(int hour, int minute) {
	char timeText[8];
	snprintf(timeText, sizeof(timeText), "%02d:%02d", hour, minute);

	mSurface.clear();
	Painter &painter = Painter::getInstance();
	const char *label = "WAKE";
	const int labelWidth = painter.getTextWidth(label);
	const int timeWidth = painter.getTextWidth(timeText);
	painter.drawText(mSurface, (kWidth - labelWidth) / 2, 6, label, kWhite);
	painter.drawText(mSurface, (kWidth - timeWidth) / 2, 13, timeText, kWhite);
	mSurface.extractRGB(mRgb);
	sendLedData(mRgb);
}
