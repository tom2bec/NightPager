#ifndef PAGES_ALARMPAGE_H_
#define PAGES_ALARMPAGE_H_

#include "pages/PageBase.h"
#include "utils/Surface.h"
#include <vector>

class AlarmPage : public PageBase {
public:
	AlarmPage();
	virtual ~AlarmPage();

	virtual void draw();
	virtual void onEnter();
	virtual void onExit();

	void render(int hour, int minute);

private:
	Surface mSurface;
	std::vector<uint8_t> mRgb;
};

#endif
