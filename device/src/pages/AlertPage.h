#ifndef PAGES_ALERTPAGE_H_
#define PAGES_ALERTPAGE_H_

#include "pages/PageBase.h"
#include "utils/Surface.h"
#include <vector>

class AlertPage : public PageBase {
public:
	AlertPage();
	virtual ~AlertPage();

	virtual void draw();
	virtual void onEnter();
	virtual void onExit();

	void render();

private:
	Surface mSurface;
	std::vector<uint8_t> mRgb;
};

#endif
