#ifndef PAGES_CLOCKPAGE_H_
#define PAGES_CLOCKPAGE_H_

#include "pages/PageBase.h"
#include "utils/Surface.h"
#include <vector>

class ClockPage : public PageBase {
public:
	ClockPage();
	virtual ~ClockPage();

	virtual void draw();
	virtual void onEnter();
	virtual void onExit();

	void render(bool force);
	void showBlack();

private:
	Surface mSurface;
	std::vector<uint8_t> mRgb;
	int mLastHour;
	int mLastMinute;
};

#endif
