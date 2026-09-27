#ifndef PAGES_SETTINGSPAGE_H_
#define PAGES_SETTINGSPAGE_H_

#include "app/AlarmConfig.h"
#include "pages/PageBase.h"
#include "utils/Surface.h"
#include <vector>

class SettingsPage : public PageBase {
public:
	enum Screen {
		SCREEN_ALARM_ENABLE = 0,
		SCREEN_HOUR,
		SCREEN_MINUTE,
		SCREEN_VOLUME,
		SCREEN_BRIGHT,
		SCREEN_COUNT
	};

	SettingsPage();
	virtual ~SettingsPage();

	virtual void draw();
	virtual void onEnter();
	virtual void onExit();

	void begin();
	void render();
	void adjust(int delta);
	bool advance();
	void syncSystemVolume(int volume);
	AlarmConfig draft() const { return mAlarmDraft; }
	int brightness() const { return mBrightness; }

private:
	void applyRotation(int delta);
	void logDraft() const;
	void drawCentered(const char *label, const char *value);

	Surface mSurface;
	std::vector<uint8_t> mRgb;
	int mScreen;
	int mBrightness;
	AlarmConfig mAlarmDraft;
};

#endif
