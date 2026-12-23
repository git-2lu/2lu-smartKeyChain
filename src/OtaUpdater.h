#pragma once
#include <Arduino.h>

class OtaUpdater {
public:
    using ProgressCallback = std::function<void(const String& status, int percent)>;

    OtaUpdater(const char* currentVersion, const char* versionJsonUrl);
    void checkAndUpdate(ProgressCallback onProgress = nullptr);

private:
    const char* _currentVersion;
    const char* _versionJsonUrl;
};
