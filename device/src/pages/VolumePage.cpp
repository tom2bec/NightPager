#include "pages/VolumePage.h"
#include "utils/Painter.h"
#include <cstdio>

namespace {
const int kWidth = 52;
const int kHeight = 16;
const Color kWhite(255, 255, 255);
}

VolumePage::VolumePage()
	: PageBase("volume"),
	  mSurface(kWidth, kHeight) {
}

VolumePage::~VolumePage() {
}

void VolumePage::draw() {
}

void VolumePage::onEnter() {
}

void VolumePage::onExit() {
}

void VolumePage::render(int volume) {
	char value[8];
	snprintf(value, sizeof(value), "%d", volume);

	mSurface.clear();
	Painter &painter = Painter::getInstance();
	const char *label = "VOL";
	const int labelWidth = painter.getTextWidth(label);
	const int valueWidth = painter.getTextWidth(value);
	painter.drawText(mSurface, (kWidth - labelWidth) / 2, 6, label, kWhite);
	painter.drawText(mSurface, (kWidth - valueWidth) / 2, 13, value, kWhite);
	mSurface.extractRGB(mRgb);
	sendLedData(mRgb);
}
