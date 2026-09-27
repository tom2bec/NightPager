#ifndef MANAGERS_TIMESYNCMANAGER_H_
#define MANAGERS_TIMESYNCMANAGER_H_

#include <pthread.h>
#include <stddef.h>
#include <stdint.h>
#include <sys/time.h>

// Stock-compatible SNTP helpers (pure, no sockets). Host tests compile these.
namespace NtpProtocol {
const int kPort = 123;
const int kTimeoutMs = 3000;
const int kPacketSize = 48;
const int kPeriodicSyncSec = 21600;
const uint8_t kClientLiVnMode = 0x1B;
const int64_t kNtpUnixDeltaSec = 2208988800LL;
const int64_t kMinUnixSec = 1577836800LL;  // 2020-01-01 UTC
const int64_t kMaxUnixSec = 4102444800LL;  // 2100-01-01 UTC
const int kReceiveStampOffset = 32;
const int kTransmitStampOffset = 40;

void buildClientPacket(uint8_t *packet);
bool timestampIsZero(const uint8_t *be8);
bool decodeTimestamp(const uint8_t *be8, struct timeval *out);
bool extractTimestamp(const uint8_t *packet, size_t len, int offset,
		struct timeval *out);
bool packetLooksValid(const uint8_t *packet, size_t len);
bool estimateNow(const struct timeval &t1, const struct timeval &t4,
		const struct timeval *t2OrNull, const struct timeval &t3,
		struct timeval *nowOut, int64_t *offsetMsOut);
int64_t timevalToUs(const struct timeval &tv);
void usToTimeval(int64_t us, struct timeval *out);
int nextBackoffSec(int previousBackoffSec);
}

class TimeSyncManager {
public:
	static TimeSyncManager& getInstance();

	void start();
	void stop();
	void requestSync();
	// Ready for a future reliable link-up hook. v0.8 does not call this.
	void notifyNetworkConnected();

private:
	TimeSyncManager();
	~TimeSyncManager();
	TimeSyncManager(const TimeSyncManager&);
	TimeSyncManager& operator=(const TimeSyncManager&);

	static void *threadMain(void *self);
	void run();
	void wakeThread();
	void closeUdp();
	void closeWake();
	bool syncOnce();
	bool queryServer(const char *ip, struct timeval *nowOut);
	int64_t monotonicMs() const;
	int waitMs(int timeoutMs);

	pthread_t mThread;
	int mUdpFd;
	int mWakeReadFd;
	int mWakeWriteFd;
	bool mStarted;
	bool mStop;
	bool mRequestSync;
	bool mSyncInProgress;
};

#endif
