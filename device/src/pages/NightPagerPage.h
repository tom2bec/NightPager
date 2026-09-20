#ifndef PAGES_NIGHTPAGERPAGE_H_
#define PAGES_NIGHTPAGERPAGE_H_

#include "pages/PageBase.h"

class NightPagerPage : public PageBase {
public:
	NightPagerPage();
	virtual ~NightPagerPage();

	virtual void draw();
	virtual void onEnter();
	virtual void onExit();

	void showBlack();
	void showBanner();

private:
	enum BannerState {
		STATE_BLACK,
		STATE_BANNER
	};

	void playDing();
	void stopDing();

	BannerState mState;
};

#endif
