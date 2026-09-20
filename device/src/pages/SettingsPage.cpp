#include "pages/SettingsPage.h"
#include "managers/AlarmScheduler.h"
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
	  mScreen(SCREEN_ALARM_ENABLE),
	  mBrightness(5) {
}

SettingsPage::~SettingsPage() {
}

void SettingsPage::draw() {
	render();
}

void SettingsPage::onEnter() {
	begin();
}

void SettingsPage::onExit() {
}

void SettingsPage::begin() {
	mScreen = SCREEN_ALARM_ENABLE;
	render();
}

void SettingsPage::adjust(int delta) {
	applyRotation(delta);
	render();
}

bool SettingsPage::advance() {
	if (mScreen + 1 >= SCREEN_COUNT) {
		return true;
	}
	mScreen += 1;
	render();
	return false;
}

void SettingsPage::applyRotation(int delta) {
	AlarmScheduler &alarm = AlarmScheduler::getInstance();

	switch (mScreen) {
	case SCREEN_ALARM_ENABLE:
		alarm.setEnabled(!alarm.isEnabled());
		break;
	case SCREEN_HOUR: {
		int hour = alarm.getHour() + (delta >= 0 ? 1 : -1);
		if (hour > 23) {
			hour = 0;
		} else if (hour < 0) {
			hour = 23;
		}
		alarm.setHour(hour);
		break;
	}
	case SCREEN_MINUTE: {
		int minute = alarm.getMinute() + (delta >= 0 ? 1 : -1);
		if (minute > 59) {
			minute = 0;
		} else if (minute < 0) {
			minute = 59;
		}
		alarm.setMinute(minute);
		break;
	}
	case SCREEN_BRIGHT: {
		int next = mBrightness + (delta >= 0 ? 1 : -1);
		if (next < kMinBrightness) {
			next = kMinBrightness;
		}
		if (next > kMaxBrightness) {
			next = kMaxBrightness;
		}
		mBrightness = next;
		LOGI_TRACE("NightPager settings brightness=%d", mBrightness);
		break;
	}
	default:
		break;
	}
}

void SettingsPage::drawCentered(const char *label, const char *value) {
	mSurface.clear();
	Painter &painter = Painter::getInstance();
	const int labelWidth = painter.getTextWidth(label);
	const int valueWidth = painter.getTextWidth(value);
	painter.drawText(mSurface, (kWidth - labelWidth) / 2, 6, label, kWhite);
	painter.drawText(mSurface, (kWidth - valueWidth) / 2, 13, value, kWhite);
	mSurface.extractRGB(mRgb);
	sendLedData(mRgb);
}

void SettingsPage::render() {
	AlarmScheduler &alarm = AlarmScheduler::getInstance();
	char value[8];

	switch (mScreen) {
	case SCREEN_ALARM_ENABLE:
		drawCentered("ALARM", alarm.isEnabled() ? "ON" : "OFF");
		break;
	case SCREEN_HOUR:
		snprintf(value, sizeof(value), "%02d", alarm.getHour());
		drawCentered("HOUR", value);
		break;
	case SCREEN_MINUTE:
		snprintf(value, sizeof(value), "%02d", alarm.getMinute());
		drawCentered("MIN", value);
		break;
	case SCREEN_BRIGHT:
		snprintf(value, sizeof(value), "%d", mBrightness);
		drawCentered("BRIGHT", value);
		break;
	default:
		break;
	}
}
