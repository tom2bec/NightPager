#define NIGHTPAGER_HOST_TEST 1

#include "managers/TimeManager.h"

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

namespace {

int gFailures = 0;

time_t utc(int year, int month, int day, int hour, int minute) {
	struct tm t;
	t.tm_year = year - 1900;
	t.tm_mon = month - 1;
	t.tm_mday = day;
	t.tm_hour = hour;
	t.tm_min = minute;
	t.tm_sec = 0;
	t.tm_isdst = 0;
	return timegm(&t);
}

void expectLocal(const char *name, time_t when, int hour, int minute, int isdst) {
	struct tm local;
	if (!TimeManager::getLocalTime(when, local)) {
		printf("FAIL %s: getLocalTime returned false\n", name);
		gFailures++;
		return;
	}
	const int okHour = local.tm_hour == hour;
	const int okMin = local.tm_min == minute;
	const int okDst = local.tm_isdst == isdst;
	if (okHour && okMin && okDst) {
		printf("OK   %s → %02d:%02d isdst=%d\n", name, local.tm_hour, local.tm_min, local.tm_isdst);
		return;
	}
	printf("FAIL %s: got %02d:%02d isdst=%d, expected %02d:%02d isdst=%d\n",
			name, local.tm_hour, local.tm_min, local.tm_isdst, hour, minute, isdst);
	gFailures++;
}

}

int main() {
	if (!TimeManager::initialize()) {
		printf("FAIL initialize\n");
		return 1;
	}
	printf("TZ=%s\n", TimeManager::posixTz());

	// Winter: CET = UTC+1, isdst=0
	expectLocal("2026-01-15 07:00 UTC", utc(2026, 1, 15, 7, 0), 8, 0, 0);
	// Summer: CEST = UTC+2, isdst=1
	expectLocal("2026-07-15 07:00 UTC", utc(2026, 7, 15, 7, 0), 9, 0, 1);

	// Last Sunday of March 2026 is 29 March. 02:00 local is skipped.
	expectLocal("2026-03-29 00:59 UTC (before spring)", utc(2026, 3, 29, 0, 59), 1, 59, 0);
	expectLocal("2026-03-29 01:00 UTC (after spring)", utc(2026, 3, 29, 1, 0), 3, 0, 1);

	// Last Sunday of October 2026 is 25 October. 02:00-02:59 occurs twice.
	expectLocal("2026-10-25 00:59 UTC (first 02:59 CEST)", utc(2026, 10, 25, 0, 59), 2, 59, 1);
	expectLocal("2026-10-25 01:00 UTC (second 02:00 CET)", utc(2026, 10, 25, 1, 0), 2, 0, 0);

	if (gFailures != 0) {
		printf("%d failure(s)\n", gFailures);
		return 1;
	}
	printf("all timezone tests passed\n");
	return 0;
}
