#include "pages/AlertPage.h"
#include "utils/Painter.h"

namespace {
const int kWidth = 52;
const int kHeight = 16;
const Color kWhite(255, 255, 255);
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

std::string AlertPage::fitLine(const std::string &text) {
	Painter &painter = Painter::getInstance();
	if (painter.getTextWidth(text) <= kWidth) {
		return text;
	}

	std::string fitted;
	size_t i = 0;
	while (i < text.size()) {
		size_t next = i + 1;
		const unsigned char lead = static_cast<unsigned char>(text[i]);
		if ((lead & 0x80) == 0) {
			next = i + 1;
		} else if ((lead & 0xE0) == 0xC0) {
			next = i + 2;
		} else if ((lead & 0xF0) == 0xE0) {
			next = i + 3;
		} else if ((lead & 0xF8) == 0xF0) {
			next = i + 4;
		}
		if (next > text.size()) {
			next = text.size();
		}
		const std::string candidate = fitted + text.substr(i, next - i);
		if (painter.getTextWidth(candidate) > kWidth) {
			break;
		}
		fitted = candidate;
		i = next;
	}
	return fitted;
}

void AlertPage::render() {
	render("ALERT", "NIGHTPAGER");
}

void AlertPage::render(const std::string &title, const std::string &message) {
	const std::string titleLine = fitLine(title.empty() ? "ALERT" : title);
	const std::string messageLine = fitLine(message);

	mSurface.clear();
	Painter &painter = Painter::getInstance();
	const int titleWidth = painter.getTextWidth(titleLine);
	const int messageWidth = painter.getTextWidth(messageLine);
	painter.drawText(mSurface, (kWidth - titleWidth) / 2, 6, titleLine, kWhite);
	painter.drawText(mSurface, (kWidth - messageWidth) / 2, 13, messageLine, kWhite);
	mSurface.extractRGB(mRgb);
	sendLedData(mRgb);
}
