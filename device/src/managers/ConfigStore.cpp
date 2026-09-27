#include "managers/ConfigStore.h"
#include "base/log.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

namespace {
const char kDir[] = "/data/nightpager";
const char kPath[] = "/data/nightpager/config.ini";
const char kTempPath[] = "/data/nightpager/config.ini.tmp";
const int kCurrentVersion = 3;
const int kVersion1 = 1;
const int kVersion2 = 2;

bool parseBool01(const char *text, bool &out) {
	if (strcmp(text, "0") == 0) {
		out = false;
		return true;
	}
	if (strcmp(text, "1") == 0) {
		out = true;
		return true;
	}
	return false;
}

bool parseIntExact(const char *text, int &out) {
	char *end = NULL;
	const long value = strtol(text, &end, 10);
	if (end == text || *end != '\0') {
		return false;
	}
	if (value < -2147483647L || value > 2147483647L) {
		return false;
	}
	out = static_cast<int>(value);
	return true;
}

void trimNewline(char *line) {
	size_t n = strlen(line);
	while (n > 0 && (line[n - 1] == '\n' || line[n - 1] == '\r' || line[n - 1] == ' ')) {
		line[--n] = '\0';
	}
}

bool ensureDirectory() {
	if (mkdir(kDir, 0755) == 0) {
		return true;
	}
	return errno == EEXIST;
}
}

const char *ConfigStore::configPath() {
	return kPath;
}

const char *ConfigStore::tempPath() {
	return kTempPath;
}

const char *ConfigStore::directoryPath() {
	return kDir;
}

bool ConfigStore::load(PersistentConfig &out) {
	FILE *f = fopen(kPath, "r");
	if (!f) {
		LOGI_TRACE("NightPager config missing, using defaults");
		out = PersistentConfig();
		return false;
	}

	PersistentConfig parsed;
	bool haveVersion = false;
	bool haveEnabled = false;
	bool haveHour = false;
	bool haveMinute = false;
	bool haveAlarmVolume = false;
	bool haveSystemVolume = false;
	bool valid = true;
	char line[128];

	while (fgets(line, sizeof(line), f) != NULL) {
		trimNewline(line);
		if (line[0] == '\0' || line[0] == '#') {
			continue;
		}
		char *eq = strchr(line, '=');
		if (!eq) {
			valid = false;
			break;
		}
		*eq = '\0';
		const char *key = line;
		const char *value = eq + 1;
		if (strcmp(key, "version") == 0) {
			valid = parseIntExact(value, parsed.version) &&
					(parsed.version == kVersion1 ||
					 parsed.version == kVersion2 ||
					 parsed.version == kCurrentVersion);
			haveVersion = valid;
		} else if (strcmp(key, "alarm_enabled") == 0) {
			valid = parseBool01(value, parsed.alarm.enabled);
			haveEnabled = valid;
		} else if (strcmp(key, "alarm_hour") == 0) {
			valid = parseIntExact(value, parsed.alarm.hour) &&
					parsed.alarm.hour >= 0 && parsed.alarm.hour <= 23;
			haveHour = valid;
		} else if (strcmp(key, "alarm_minute") == 0) {
			valid = parseIntExact(value, parsed.alarm.minute) &&
					parsed.alarm.minute >= 0 && parsed.alarm.minute <= 59;
			haveMinute = valid;
		} else if (strcmp(key, "alarm_volume") == 0) {
			valid = parseIntExact(value, parsed.alarm.systemVolume) &&
					parsed.alarm.systemVolume >= 1 && parsed.alarm.systemVolume <= 10;
			haveAlarmVolume = valid;
		} else if (strcmp(key, "system_volume") == 0) {
			valid = parseIntExact(value, parsed.alarm.systemVolume) &&
					parsed.alarm.systemVolume >= 1 && parsed.alarm.systemVolume <= 10;
			haveSystemVolume = valid;
		}
		if (!valid) {
			break;
		}
	}
	fclose(f);

	if (!valid || !haveVersion || !haveEnabled || !haveHour || !haveMinute) {
		LOGI_TRACE("NightPager config invalid, using defaults");
		out = PersistentConfig();
		return false;
	}
	if (parsed.version == kVersion2 && !haveAlarmVolume) {
		LOGI_TRACE("NightPager config invalid, using defaults");
		out = PersistentConfig();
		return false;
	}
	if (parsed.version == kCurrentVersion && !haveSystemVolume) {
		LOGI_TRACE("NightPager config invalid, using defaults");
		out = PersistentConfig();
		return false;
	}
	if (parsed.version == kVersion1) {
		parsed.alarm.systemVolume = 3;
	}

	out = parsed;
	LOGI_TRACE("NightPager config loaded");
	return true;
}

bool ConfigStore::save(const PersistentConfig &config) {
	if (!ensureDirectory()) {
		LOGE_TRACE("NightPager config save: cannot create %s", kDir);
		return false;
	}

	FILE *f = fopen(kTempPath, "w");
	if (!f) {
		LOGE_TRACE("NightPager config save: cannot open %s", kTempPath);
		return false;
	}

	const int n = fprintf(f,
			"version=%d\n"
			"alarm_enabled=%d\n"
			"alarm_hour=%d\n"
			"alarm_minute=%d\n"
			"system_volume=%d\n",
			kCurrentVersion,
			config.alarm.enabled ? 1 : 0,
			config.alarm.hour,
			config.alarm.minute,
			config.alarm.systemVolume);
	if (n < 0) {
		fclose(f);
		unlink(kTempPath);
		LOGE_TRACE("NightPager config save: write failed");
		return false;
	}

	fflush(f);
	fsync(fileno(f));
	fclose(f);

	if (rename(kTempPath, kPath) != 0) {
		unlink(kTempPath);
		LOGE_TRACE("NightPager config save: rename failed");
		return false;
	}

	LOGI_TRACE("NightPager config saved");
	return true;
}
