#include "pages/AlertPage.h"
#include "utils/Painter.h"

namespace {
const int kWidth = 52;
const int kHeight = 16;
const Color kWhite(255, 255, 255);
const char kBannerText[] = "NIGHTPAGER";
}

AlertPage::AlertPage()
	: PageBase("alert"),
	  mSurface(kWidth, kHeight) {
}

AlertPage::~AlertPage() {
}

void AlertPage::draw() {
	render();
}

void AlertPage::onEnter() {
}

void AlertPage::onExit() {
}

void AlertPage::render() {
	mSurface.clear();
	Painter &painter = Painter::getInstance();
	const int textWidth = painter.getTextWidth(kBannerText);
	const int x = (kWidth - textWidth) / 2;
	painter.drawText(mSurface, x, 10, kBannerText, kWhite);
	mSurface.extractRGB(mRgb);
	sendLedData(mRgb);
}
