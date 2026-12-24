#include "OtaUpdater.h"
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <HTTPUpdate.h>
#include <ArduinoJson.h>
#include <esp_ota_ops.h>

OtaUpdater::OtaUpdater(const char* currentVersion, const char* versionJsonUrl)
    : _currentVersion(currentVersion), _versionJsonUrl(versionJsonUrl) {}

void OtaUpdater::checkAndUpdate(ProgressCallback onProgress) {
    const esp_partition_t* running = esp_ota_get_running_partition();
    Serial.printf("[OTA] Current FW: v%s | Active Partition: %s\n", _currentVersion, running->label);

    WiFiClientSecure client;
    client.setInsecure();

    HTTPClient http;
    Serial.println("[OTA] Checking GitHub version.json...");

    if (!http.begin(client, _versionJsonUrl)) {
        Serial.println("[OTA] HTTP client init failed.");
        return;
    }

    if(onProgress){
        onProgress("Checking Github...", -1);
    }

    int httpCode = http.GET();
    if (httpCode != HTTP_CODE_OK) {
        Serial.printf("[OTA] HTTP GET error: %d\n", httpCode);
        http.end();
        return;
    }

    String payload = http.getString();
    http.end();

    JsonDocument doc;
    if (deserializeJson(doc, payload)) {
        Serial.println("[OTA] Failed to parse JSON.");
        return;
    }

    String remoteVersion = doc["version"].as<String>();
    String binUrl        = doc["url"].as<String>();
    Serial.printf("[OTA] Remote FW: v%s\n", remoteVersion.c_str());

    if (remoteVersion == _currentVersion || binUrl.isEmpty()) {
        Serial.println("[OTA] Already on latest version.");
        return;
    }

    Serial.println("[OTA] Flashing new firmware to inactive A/B slot...");
    // 1. Use a clean WiFiClientSecure instance with a longer timeout for the binary download
    WiFiClientSecure otaClient;
    otaClient.setInsecure();
    otaClient.setTimeout(30000); // 30s timeout for slow Wokwi/TLS chunks

    httpUpdate.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);

    // 2. Throttle progress updates to every 5% so OLED I2C / Serial writes don't block TCP reads
    int lastPct = -1;
    httpUpdate.onProgress([&](int cur, int total) {
        if (total > 0) {
            int pct = (cur * 100) / total;
            if (pct != lastPct && (pct % 5 == 0 || pct == 100)) {
                lastPct = pct;
                Serial.printf("[OTA] Progress: %d%% (%d / %d bytes)\n", pct, cur, total);
                if (onProgress) {
                    onProgress("Updating v" + remoteVersion, pct);
                }
            }
        }
    });

    t_httpUpdate_return ret = httpUpdate.update(otaClient, binUrl);
    Serial.println();

    if (ret == HTTP_UPDATE_FAILED) {
        Serial.printf("[OTA] Failed (%d): %s\n", httpUpdate.getLastError(), httpUpdate.getLastErrorString().c_str());
    }
}
