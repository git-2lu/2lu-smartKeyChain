#pragma once
#include <Arduino.h>
#include <LittleFS.h>
#include <vector>
#include "core/DisplayManager.h"

struct AnimEntry {
    String name;           // Clean name without path or ".kgif"
    String filePath;       // e.g., "/gifs/upi_qr.kgif"
    uint8_t width;
    uint8_t height;
    uint8_t frameCount;
    uint16_t frameDelayMs;
    size_t frameByteSize;
};

class AnimationEngine {
public:
    bool begin();
    void reload();
    void end();

    // Playback controls
    void update(DisplayManager& oled);
    void next();
    void prev();
    void select(size_t index);
    bool selectByName(const String& name);

    // Metadata getters
    size_t count() const { return _playlist.size(); }
    size_t currentIndex() const { return _currentIdx; }
    const char* getName(size_t index) const;
    bool isStaticCard(size_t index) const;

    // Runtime Storage & BLE Upload/Delete APIs
    bool deleteGif(const String& name);
    bool beginUpload(const String& name, size_t expectedBytes);
    bool writeUploadChunk(const uint8_t* data, size_t len);
    bool finishUpload();
    void abortUpload();

    size_t getTotalBytes() const { return LittleFS.totalBytes(); }
    size_t getFreeBytes() const { return LittleFS.totalBytes() - LittleFS.usedBytes(); }

private:
    std::vector<AnimEntry> _playlist;
    size_t _currentIdx = 0;
    size_t _frameIdx = 0;
    uint32_t _lastFrameMs = 0;
    bool _staticDrawn = false;

    File _uploadFile;
    String _uploadTempPath;
    String _uploadFinalPath;
    uint8_t _frameBuffer[1024]; // Max 128x64 monochrome frame

    void scanLittleFsGifs();
    void drawEmptyFallback(DisplayManager& oled);
};
