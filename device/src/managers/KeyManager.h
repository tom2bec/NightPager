/*
 * Official Z21 / TC002 KeyManager (Ulanzi Z21_TC002_Demo).
 * Reads /dev/input/event67 and event68.
 */
#ifndef MANAGERS_KEYMANAGER_H_
#define MANAGERS_KEYMANAGER_H_

#include <stdint.h>

enum EKeyCode {
	E_KEYCODE_CLOCKWISE,
	E_KEYCODE_ANTI_CLOCKWISE,
	E_KEYCODE_KNOB_BUTTON = 0x67,
	E_KEYCODE_LEFT_BUTTON = 0x6C,
	E_KEYCODE_MIDDLE_BUTTON = 0x69,
	E_KEYCODE_RIGHT_BUTTON = 0x6A,
};

typedef void (*on_key_event_cb)(int keyCode, int keyStatus);

class KeyManager {
public:
	static KeyManager& getInstance();

	bool start();
	void stop();

	void addKeyEventCallback(on_key_event_cb cb);
	void removeKeyEventCallback(on_key_event_cb cb);

private:
	struct Impl;
	class EventThread;
	KeyManager();
	virtual ~KeyManager();

	bool eventThreadLoop();
	void notifyKeyEvent(int keyCode, int keyStatus);

	KeyManager(const KeyManager&);
	KeyManager& operator=(const KeyManager&);

	Impl* m_impl;
};

#endif
