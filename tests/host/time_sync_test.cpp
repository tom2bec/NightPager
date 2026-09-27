#define NIGHTPAGER_HOST_TEST 1

#include "managers/TimeSyncManager.h"

#include <stdio.h>
#include <string.h>

namespace {

int gFailures = 0;

void expectTrue(const char *name, bool ok) {
	if (ok) {
		printf("OK   %s\n", name);
		return;
	}
	printf("FAIL %s\n", name);
	gFailures++;
}

void expectInt(const char *name, int got, int want) {
	if (got == want) {
		printf("OK   %s → %d\n", name, got);
		return;
	}
	printf("FAIL %s: got %d, expected %d\n", name, got, want);
	gFailures++;
}

void expectI64(const char *name, int64_t got, int64_t want) {
	if (got == want) {
		printf("OK   %s → %lld\n", name, static_cast<long long>(got));
		return;
	}
	printf("FAIL %s: got %lld, expected %lld\n",
			name, static_cast<long long>(got), static_cast<long long>(want));
	gFailures++;
}

void writeBe32(uint8_t *out, uint32_t value) {
	out[0] = static_cast<uint8_t>((value >> 24) & 0xFF);
	out[1] = static_cast<uint8_t>((value >> 16) & 0xFF);
	out[2] = static_cast<uint8_t>((value >> 8) & 0xFF);
	out[3] = static_cast<uint8_t>(value & 0xFF);
}

}

int main() {
	expectInt("packet size", NtpProtocol::kPacketSize, 48);
	expectInt("ntp port", NtpProtocol::kPort, 123);
	expectInt("timeout ms", NtpProtocol::kTimeoutMs, 3000);
	expectInt("periodic sec", NtpProtocol::kPeriodicSyncSec, 21600);

	uint8_t packet[NtpProtocol::kPacketSize];
	NtpProtocol::buildClientPacket(packet);
	expectInt("client byte0", packet[0], 0x1B);
	int nonzero = 0;
	for (int i = 1; i < NtpProtocol::kPacketSize; ++i) {
		nonzero += packet[i] != 0 ? 1 : 0;
	}
	expectInt("client rest zero", nonzero, 0);

	// Unix 1700000000 (2023-11-14 22:13:20 UTC) + 0.5s
	const uint32_t ntpSec = static_cast<uint32_t>(
			1700000000LL + NtpProtocol::kNtpUnixDeltaSec);
	uint8_t stamp[8];
	writeBe32(stamp, ntpSec);
	writeBe32(stamp + 4, 0x80000000u);

	struct timeval decoded;
	expectTrue("decode 32.32", NtpProtocol::decodeTimestamp(stamp, &decoded));
	expectI64("unix sec", static_cast<int64_t>(decoded.tv_sec), 1700000000LL);
	expectI64("unix usec 0.5", static_cast<int64_t>(decoded.tv_usec), 500000LL);

	const uint8_t zeroStamp[8] = { 0 };
	expectTrue("zero timestamp rejected",
			!NtpProtocol::decodeTimestamp(zeroStamp, &decoded));

	uint8_t oldStamp[8];
	writeBe32(oldStamp, 1);
	writeBe32(oldStamp + 4, 0);
	expectTrue("pre-2020 timestamp rejected",
			!NtpProtocol::decodeTimestamp(oldStamp, &decoded));

	expectTrue("short packet rejected",
			!NtpProtocol::packetLooksValid(packet, 16));

	uint8_t reply[NtpProtocol::kPacketSize];
	memset(reply, 0, sizeof(reply));
	expectTrue("zero transmit rejected",
			!NtpProtocol::packetLooksValid(reply, sizeof(reply)));

	memcpy(reply + NtpProtocol::kTransmitStampOffset, stamp, 8);
	expectTrue("valid transmit accepted",
			NtpProtocol::packetLooksValid(reply, sizeof(reply)));

	struct timeval tx;
	expectTrue("extract transmit",
			NtpProtocol::extractTimestamp(reply, sizeof(reply),
					NtpProtocol::kTransmitStampOffset, &tx));
	expectI64("extract sec", static_cast<int64_t>(tx.tv_sec), 1700000000LL);

	struct timeval t1;
	struct timeval t2;
	struct timeval t3;
	struct timeval t4;
	struct timeval now;
	int64_t offsetMs = 0;
	t1.tv_sec = 100;
	t1.tv_usec = 0;
	t2.tv_sec = 200;
	t2.tv_usec = 0;
	t3.tv_sec = 200;
	t3.tv_usec = 10000;
	t4.tv_sec = 100;
	t4.tv_usec = 20000;
	expectTrue("sntp offset",
			NtpProtocol::estimateNow(t1, t4, &t2, t3, &now, &offsetMs));
	// offset = ((200-100) + (200.010-100.020)) / 2 = 99.995s
	expectI64("offset ms", offsetMs, 99995);
	expectI64("corrected sec", static_cast<int64_t>(now.tv_sec), 200);
	expectI64("corrected usec", static_cast<int64_t>(now.tv_usec), 15000);

	struct timeval nowRtt;
	int64_t offsetRtt = 0;
	expectTrue("transmit-only rtt/2",
			NtpProtocol::estimateNow(t1, t4, NULL, t3, &nowRtt, &offsetRtt));
	// T3 + RTT/2 = 200.010 + 0.010 = 200.020; offset vs local t4 is +100s
	expectI64("rtt/2 offset ms", offsetRtt, 100000);
	expectI64("rtt/2 sec", static_cast<int64_t>(nowRtt.tv_sec), 200);
	expectI64("rtt/2 usec", static_cast<int64_t>(nowRtt.tv_usec), 20000);

	expectInt("backoff 0", NtpProtocol::nextBackoffSec(0), 5);
	expectInt("backoff 5", NtpProtocol::nextBackoffSec(5), 15);
	expectInt("backoff 15", NtpProtocol::nextBackoffSec(15), 60);
	expectInt("backoff 60", NtpProtocol::nextBackoffSec(60), 300);
	expectInt("backoff 300", NtpProtocol::nextBackoffSec(300), 300);

	if (gFailures != 0) {
		printf("%d failure(s)\n", gFailures);
		return 1;
	}
	printf("all ntp protocol tests passed\n");
	return 0;
}
