#ifndef PAGES_SETTINGSPAGE_H_
#define PAGES_SETTINGSPAGE_H_

#include "pages/PageBase.h"
#include "utils/Surface.h"
#include <vector>

class SettingsPage : public PageBase {
public:
	SettingsPage();
	virtual ~SettingsPage();

	virtual void draw();
	virtual void onEnter();
	virtual void onExit();

	void render();
	void adjust(int delta);
	int brightness() const { return mBrightness; }

private:
	Surface mSurface;
	std::vector<uint8_t> mRgb;
	int mBrightness;
};

#endif
