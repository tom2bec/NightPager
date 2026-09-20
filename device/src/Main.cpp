#include "entry/EasyUIContext.h"
#include "uart/UartContext.h"

#ifdef __cplusplus
extern "C" {
#endif

void onEasyUIInit(EasyUIContext *pContext) {
	(void)pContext;
}

void onEasyUIDeinit(EasyUIContext *pContext) {
	(void)pContext;
	UARTCONTEXT->closeUart();
}

const char* onStartupApp(EasyUIContext *pContext) {
	(void)pContext;
	return "mainActivity";
}

#ifdef __cplusplus
}
#endif
