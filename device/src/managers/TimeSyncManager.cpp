#include "managers/TimeSyncManager.h"

#include <string.h>

namespace {

const int kBackoffSteps[] = { 5, 15, 60, 300 };
const int kBackoffStepCount = 4;

}

int64_t NtpProtocol::timevalToUs(const struct timeval &tv) {
	return static_cast<int64_t>(tv.tv_sec) * 1000000LL +
			static_cast<int64_t>(tv.tv_usec);
}

void NtpProtocol::usToTimeval(int64_t us, struct timeval *out) {
	int64_t sec = us / 1000000LL;
	int64_t rem = us % 1000000LL;
	if (rem < 0) {
		sec -= 1;
		rem += 1000000LL;
	}
	out->tv_sec = static_cast<time_t>(sec);
	out->tv_usec = static_cast<suseconds_t>(rem);
}

void NtpProtocol::buildClientPacket(uint8_t *packet) {
	memset(packet, 0, kPacketSize);
	packet[0] = kClientLiVnMode;
}

bool NtpProtocol::timestampIsZero(const uint8_t *be8) {
	for (int i = 0; i < 8; ++i) {
		if (be8[i] != 0) {
			return false;
		}
	}
	return true;
}

bool NtpProtocol::decodeTimestamp(const uint8_t *be8, struct timeval *out) {
	if (timestampIsZero(be8)) {
		return false;
	}

	const uint32_t ntpSec =
			(static_cast<uint32_t>(be8[0]) << 24) |
			(static_cast<uint32_t>(be8[1]) << 16) |
			(static_cast<uint32_t>(be8[2]) << 8) |
			static_cast<uint32_t>(be8[3]);
	const uint32_t ntpFrac =
			(static_cast<uint32_t>(be8[4]) << 24) |
			(static_cast<uint32_t>(be8[5]) << 16) |
			(static_cast<uint32_t>(be8[6]) << 8) |
			static_cast<uint32_t>(be8[7]);

	const int64_t unixSec = static_cast<int64_t>(ntpSec) - kNtpUnixDeltaSec;
	if (unixSec < kMinUnixSec || unixSec > kMaxUnixSec) {
		return false;
	}

	const int64_t usec =
			static_cast<int64_t>((static_cast<uint64_t>(ntpFrac) * 1000000ULL) >> 32);
	out->tv_sec = static_cast<time_t>(unixSec);
	out->tv_usec = static_cast<suseconds_t>(usec);
	return true;
}

bool NtpProtocol::extractTimestamp(const uint8_t *packet, size_t len, int offset,
		struct timeval *out) {
	if (packet == NULL || out == NULL) {
		return false;
	}
	if (len < static_cast<size_t>(offset + 8)) {
		return false;
	}
	return decodeTimestamp(packet + offset, out);
}

bool NtpProtocol::packetLooksValid(const uint8_t *packet, size_t len) {
	struct timeval tx;
	return extractTimestamp(packet, len, kTransmitStampOffset, &tx);
}

bool NtpProtocol::estimateNow(const struct timeval &t1, const struct timeval &t4,
		const struct timeval *t2OrNull, const struct timeval &t3,
		struct timeval *nowOut, int64_t *offsetMsOut) {
	if (nowOut == NULL) {
		return false;
	}

	const int64_t t1Us = timevalToUs(t1);
	const int64_t t4Us = timevalToUs(t4);
	const int64_t t3Us = timevalToUs(t3);
	int64_t nowUs;
	if (t2OrNull != NULL) {
		const int64_t t2Us = timevalToUs(*t2OrNull);
		const int64_t offsetUs = ((t2Us - t1Us) + (t3Us - t4Us)) / 2;
		nowUs = t4Us + offsetUs;
	} else {
		int64_t rttUs = t4Us - t1Us;
		if (rttUs < 0) {
			rttUs = 0;
		}
		nowUs = t3Us + (rttUs / 2);
	}

	usToTimeval(nowUs, nowOut);
	if (offsetMsOut != NULL) {
		*offsetMsOut = (nowUs - t4Us) / 1000;
	}
	return true;
}

int NtpProtocol::nextBackoffSec(int previousBackoffSec) {
	if (previousBackoffSec < kBackoffSteps[0]) {
		return kBackoffSteps[0];
	}
	for (int i = 0; i < kBackoffStepCount - 1; ++i) {
		if (previousBackoffSec < kBackoffSteps[i + 1]) {
			return kBackoffSteps[i + 1];
		}
	}
	return kBackoffSteps[kBackoffStepCount - 1];
}

#ifndef NIGHTPAGER_HOST_TEST

#include "base/log.h"

#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>

namespace {
const char *kNtpServers[] = {
	"203.107.6.88",
	"182.92.12.11",
	"120.25.115.20",
	"103.11.143.248",
	"202.73.57.107",
	"158.69.48.97",
	"216.218.254.202",
};
const int kNtpServerCount = 7;
}

TimeSyncManager::TimeSyncManager()
	: mThread(0),
	  mUdpFd(-1),
	  mWakeReadFd(-1),
	  mWakeWriteFd(-1),
	  mStarted(false),
	  mStop(false),
	  mRequestSync(false),
	  mSyncInProgress(false) {
}

TimeSyncManager::~TimeSyncManager() {
	stop();
}

TimeSyncManager& TimeSyncManager::getInstance() {
	static TimeSyncManager instance;
	return instance;
}

int64_t TimeSyncManager::monotonicMs() const {
	struct timespec ts;
	if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) {
		return 0;
	}
	return static_cast<int64_t>(ts.tv_sec) * 1000LL +
			static_cast<int64_t>(ts.tv_nsec) / 1000000LL;
}

void TimeSyncManager::wakeThread() {
	if (mWakeWriteFd >= 0) {
		const char byte = 1;
		const ssize_t n = write(mWakeWriteFd, &byte, 1);
		(void)n;
	}
}

void TimeSyncManager::closeUdp() {
	if (mUdpFd >= 0) {
		close(mUdpFd);
		mUdpFd = -1;
	}
}

void TimeSyncManager::closeWake() {
	if (mWakeReadFd >= 0) {
		close(mWakeReadFd);
		mWakeReadFd = -1;
	}
	if (mWakeWriteFd >= 0) {
		close(mWakeWriteFd);
		mWakeWriteFd = -1;
	}
}

int TimeSyncManager::waitMs(int timeoutMs) {
	if (timeoutMs < 0) {
		timeoutMs = 0;
	}
	if (mWakeReadFd < 0) {
		return -1;
	}

	struct pollfd fd;
	memset(&fd, 0, sizeof(fd));
	fd.fd = mWakeReadFd;
	fd.events = POLLIN;

	const int ready = poll(&fd, 1, timeoutMs);
	if (ready < 0) {
		return (errno == EINTR) ? 0 : -1;
	}
	if (ready == 0) {
		return 0;
	}
	if (fd.revents & POLLIN) {
		char drain[32];
		const ssize_t n = read(mWakeReadFd, drain, sizeof(drain));
		(void)n;
		return 1;
	}
	return 0;
}

bool TimeSyncManager::queryServer(const char *ip, struct timeval *nowOut) {
	int fd = socket(AF_INET, SOCK_DGRAM, 0);
	if (fd < 0) {
		return false;
	}
	mUdpFd = fd;

	struct sockaddr_in addr;
	memset(&addr, 0, sizeof(addr));
	addr.sin_family = AF_INET;
	addr.sin_port = htons(static_cast<uint16_t>(NtpProtocol::kPort));
	if (inet_pton(AF_INET, ip, &addr.sin_addr) != 1) {
		closeUdp();
		return false;
	}

	uint8_t packet[NtpProtocol::kPacketSize];
	NtpProtocol::buildClientPacket(packet);

	struct timeval t1;
	gettimeofday(&t1, NULL);

	const ssize_t sent = sendto(fd, packet, NtpProtocol::kPacketSize, 0,
			reinterpret_cast<struct sockaddr *>(&addr), sizeof(addr));
	if (sent != NtpProtocol::kPacketSize) {
		closeUdp();
		return false;
	}

	struct pollfd fds[2];
	memset(fds, 0, sizeof(fds));
	fds[0].fd = fd;
	fds[0].events = POLLIN;
	int nfds = 1;
	if (mWakeReadFd >= 0) {
		fds[1].fd = mWakeReadFd;
		fds[1].events = POLLIN;
		nfds = 2;
	}

	const int ready = poll(fds, nfds, NtpProtocol::kTimeoutMs);
	if (mStop || ready <= 0 || !(fds[0].revents & POLLIN)) {
		closeUdp();
		return false;
	}

	uint8_t reply[NtpProtocol::kPacketSize];
	struct sockaddr_in from;
	socklen_t fromLen = sizeof(from);
	const ssize_t recvd = recvfrom(fd, reply, sizeof(reply), 0,
			reinterpret_cast<struct sockaddr *>(&from), &fromLen);

	struct timeval t4;
	gettimeofday(&t4, NULL);
	closeUdp();

	if (recvd < NtpProtocol::kPacketSize) {
		return false;
	}
	if (!NtpProtocol::packetLooksValid(reply, static_cast<size_t>(recvd))) {
		return false;
	}

	struct timeval t3;
	if (!NtpProtocol::extractTimestamp(reply, static_cast<size_t>(recvd),
			NtpProtocol::kTransmitStampOffset, &t3)) {
		return false;
	}

	struct timeval t2;
	const struct timeval *t2Ptr = NULL;
	if (NtpProtocol::extractTimestamp(reply, static_cast<size_t>(recvd),
			NtpProtocol::kReceiveStampOffset, &t2)) {
		t2Ptr = &t2;
	}

	return NtpProtocol::estimateNow(t1, t4, t2Ptr, t3, nowOut, NULL);
}

bool TimeSyncManager::syncOnce() {
	LOGI_TRACE("NightPager NTP sync start");
	mSyncInProgress = true;

	for (int i = 0; i < kNtpServerCount && !mStop; ++i) {
		const char *server = kNtpServers[i];
		LOGI_TRACE("NightPager NTP trying server=%s", server);

		struct timeval now;
		if (!queryServer(server, &now)) {
			continue;
		}

		struct timeval before;
		gettimeofday(&before, NULL);
		if (settimeofday(&now, NULL) != 0) {
			LOGE_TRACE("NightPager NTP settimeofday failed");
			continue;
		}

		const int64_t offsetMs =
				(NtpProtocol::timevalToUs(now) - NtpProtocol::timevalToUs(before)) / 1000;
		LOGI_TRACE("NightPager NTP sync success server=%s offset=%lldms",
				server, static_cast<long long>(offsetMs));
		mSyncInProgress = false;
		return true;
	}

	if (!mStop) {
		LOGE_TRACE("NightPager NTP sync failed");
	}
	mSyncInProgress = false;
	return false;
}

void TimeSyncManager::run() {
	int backoffSec = 0;
	int64_t nextDeadlineMs = monotonicMs();

	while (!mStop) {
		const int64_t nowMs = monotonicMs();
		const bool due = mRequestSync || nowMs >= nextDeadlineMs;
		if (due && !mSyncInProgress) {
			mRequestSync = false;
			if (syncOnce()) {
				backoffSec = 0;
				nextDeadlineMs = monotonicMs() +
						static_cast<int64_t>(NtpProtocol::kPeriodicSyncSec) * 1000LL;
				LOGI_TRACE("NightPager NTP next sync in %ds",
						NtpProtocol::kPeriodicSyncSec);
			} else if (!mStop) {
				backoffSec = NtpProtocol::nextBackoffSec(backoffSec);
				nextDeadlineMs = monotonicMs() +
						static_cast<int64_t>(backoffSec) * 1000LL;
				LOGI_TRACE("NightPager NTP retry in %ds", backoffSec);
			}
		}

		if (mStop) {
			break;
		}

		int wait = static_cast<int>(nextDeadlineMs - monotonicMs());
		if (wait < 0) {
			wait = 0;
		}
		waitMs(wait);
	}
}

void TimeSyncManager::start() {
	if (mStarted) {
		return;
	}

	int wake[2];
	if (pipe(wake) != 0) {
		LOGE_TRACE("NightPager NTP pipe failed");
		return;
	}
	mWakeReadFd = wake[0];
	mWakeWriteFd = wake[1];

	mStop = false;
	mRequestSync = true;
	if (pthread_create(&mThread, NULL, threadMain, this) != 0) {
		LOGE_TRACE("NightPager NTP thread failed");
		closeWake();
		return;
	}

	mStarted = true;
}

void TimeSyncManager::stop() {
	mStop = true;
	wakeThread();
	closeUdp();
	if (mStarted) {
		pthread_join(mThread, NULL);
		mThread = 0;
		mStarted = false;
		mSyncInProgress = false;
		LOGI_TRACE("NightPager NTP stopped");
	}
	closeWake();
}

void TimeSyncManager::requestSync() {
	if (!mStarted || mSyncInProgress) {
		return;
	}
	mRequestSync = true;
	wakeThread();
}

void TimeSyncManager::notifyNetworkConnected() {
	requestSync();
}

void *TimeSyncManager::threadMain(void *self) {
	static_cast<TimeSyncManager *>(self)->run();
	return NULL;
}

#endif
