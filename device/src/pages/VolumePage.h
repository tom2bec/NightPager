#ifndef PAGES_VOLUMEPAGE_H_
#define PAGES_VOLUMEPAGE_H_

#include "pages/PageBase.h"
#include "utils/Surface.h"
#include <vector>

class VolumePage : public PageBase {
public:
	VolumePage();
	virtual ~VolumePage();

	virtual void draw();
	virtual void onEnter();
	virtual void onExit();

	void render(int volume);

private:
	Surface mSurface;
	std::vector<uint8_t> mRgb;
};

#endif
