#ifndef MANAGERS_INPUTMANAGER_H_
#define MANAGERS_INPUTMANAGER_H_

#include <stdint.h>

class InputManager {
public:
	static InputManager& getInstance();

	void start();
	void stop();

private:
	InputManager();
	~InputManager();
	InputManager(const InputManager&);
	InputManager& operator=(const InputManager&);

	static void onHardwareKey(int keyCode, int keyStatus);
	void handleHardwareKey(int keyCode, int keyStatus);
	static int64_t nowMs();

	bool mStarted;
	bool mKnobDown;
	int64_t mKnobDownMs;
};

#endif
