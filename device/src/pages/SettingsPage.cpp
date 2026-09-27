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
	mAlarmDraft = AlarmScheduler::getInstance().config();
	LOGI_TRACE("NightPager alarm edit begin active=%02d:%02d volume=%d",
			mAlarmDraft.hour, mAlarmDraft.minute, mAlarmDraft.systemVolume);
}

void SettingsPage::adjust(int delta) {
	applyRotation(delta);
}

void SettingsPage::syncSystemVolume(int volume) {
	mAlarmDraft.systemVolume = volume;
}

bool SettingsPage::advance() {
	if (mScreen + 1 >= SCREEN_COUNT) {
		return true;
	}
	mScreen += 1;
	return false;
}

void SettingsPage::logDraft() const {
	LOGI_TRACE("NightPager alarm draft=%02d:%02d volume=%d",
			mAlarmDraft.hour, mAlarmDraft.minute, mAlarmDraft.systemVolume);
}

void SettingsPage::applyRotation(int delta) {
	switch (mScreen) {
	case SCREEN_ALARM_ENABLE:
		mAlarmDraft.enabled = !mAlarmDraft.enabled;
		logDraft();
		break;
	case SCREEN_HOUR: {
		int hour = mAlarmDraft.hour + (delta >= 0 ? 1 : -1);
		if (hour > 23) {
			hour = 0;
		} else if (hour < 0) {
			hour = 23;
		}
		mAlarmDraft.hour = hour;
		logDraft();
		break;
	}
	case SCREEN_MINUTE: {
		int minute = mAlarmDraft.minute + (delta >= 0 ? 1 : -1);
		if (minute > 59) {
			minute = 0;
		} else if (minute < 0) {
			minute = 59;
		}
		mAlarmDraft.minute = minute;
		logDraft();
		break;
	}
	case SCREEN_VOLUME: {
		int volume = mAlarmDraft.systemVolume + (delta >= 0 ? 1 : -1);
		if (volume < 1) {
			volume = 1;
		}
		if (volume > 10) {
			volume = 10;
		}
		mAlarmDraft.systemVolume = volume;
		logDraft();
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
	char value[8];

	switch (mScreen) {
	case SCREEN_ALARM_ENABLE:
		drawCentered("ALARM", mAlarmDraft.enabled ? "ON" : "OFF");
		break;
	case SCREEN_HOUR:
		snprintf(value, sizeof(value), "%02d", mAlarmDraft.hour);
		drawCentered("HOUR", value);
		break;
	case SCREEN_MINUTE:
		snprintf(value, sizeof(value), "%02d", mAlarmDraft.minute);
		drawCentered("MIN", value);
		break;
	case SCREEN_VOLUME:
		snprintf(value, sizeof(value), "%d", mAlarmDraft.systemVolume);
		drawCentered("VOL", value);
		break;
	case SCREEN_BRIGHT:
		snprintf(value, sizeof(value), "%d", mBrightness);
		drawCentered("BRIGHT", value);
		break;
	default:
		break;
	}
}
