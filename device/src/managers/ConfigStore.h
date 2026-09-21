#ifndef MANAGERS_CONFIGSTORE_H_
#define MANAGERS_CONFIGSTORE_H_

#include "app/PersistentConfig.h"

class ConfigStore {
public:
	static const char *configPath();
	static const char *tempPath();
	static const char *directoryPath();

	static bool load(PersistentConfig &out);
	static bool save(const PersistentConfig &config);

private:
	ConfigStore();
};

#endif
