#ifndef __MAINACTIVITY_H__
#define __MAINACTIVITY_H__

#include "app/Activity.h"
#include "entry/EasyUIContext.h"
#include "uart/ProtocolData.h"
#include "uart/ProtocolParser.h"
#include "utils/Log.h"

class mainActivity : public Activity {
public:
	mainActivity();
	virtual ~mainActivity();

	void registerUserTimer(int id, int time);
	void unregisterUserTimer(int id);
	void resetUserTimer(int id, int time);

protected:
	virtual const char* getAppName() const;
	virtual void onCreate();
	virtual void onResume();
	virtual void onPause();
	virtual void onIntent(const Intent *intentPtr);
	virtual bool onTimer(int id);

private:
	void registerActivityTimers();
};

#endif
