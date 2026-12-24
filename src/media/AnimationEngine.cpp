#include "media/AnimationEngine.h"
#include "config/Config.h"
#include <algorithm>

static constexpr size_t KGIF_HEADER_SIZE = 10;
static constexpr size_t MAX_FRAME_BYTES  = 1024; // 128 * 64 / 8

bool AnimationEngine::begin() {
    if (!LittleFS.begin(true)) {
        Serial.println("[Anim] LittleFS mount failed!");
        return false;
    }
    if (!LittleFS.exists("/gifs")) {
        LittleFS.mkdir("/gifs");
    }
    reload();
    return true;
}

void AnimationEngine::reload() {
    _playlist.clear();
    scanLittleFsGifs();

    std::sort(_playlist.begin(), _playlist.end(), [](const AnimEntry& a, const AnimEntry& b) {
        return a.name.compareTo(b.name) < 0;
    });

    if (_playlist.empty()) {
        _currentIdx = 0;
        _staticDrawn = false;
        return;
    }
    if (_currentIdx >= _playlist.size()) {
        _currentIdx = 0;
    }
    select(_currentIdx);
}

void AnimationEngine::end() {
    abortUpload();
    LittleFS.end();
}

void AnimationEngine::scanLittleFsGifs() {
    File root = LittleFS.open("/gifs");
    if (!root || !root.isDirectory()) {
        if (root) root.close();
        return;
    }

    File file = root.openNextFile();
    while (file) {
        if (!file.isDirectory()) {
            String fname = String(file.name());
            int lastSlash = fname.lastIndexOf('/');
            String baseName = (lastSlash >= 0) ? fname.substring(lastSlash + 1) : fname;
            String fullPath = "/gifs/" + baseName;

            if (baseName.endsWith(".kgif") && file.size() > KGIF_HEADER_SIZE) {
                uint8_t hdr[KGIF_HEADER_SIZE];
                if (file.read(hdr, KGIF_HEADER_SIZE) == KGIF_HEADER_SIZE &&
                    hdr[0] == 'K' && hdr[1] == 'G' && hdr[2] == 'I' && hdr[3] == 'F') {

                    uint8_t w = hdr[4];
                    uint8_t h = hdr[5];
                    uint8_t frames = hdr[6];
                    uint16_t delayMs = static_cast<uint16_t>(hdr[7]) |
                                       (static_cast<uint16_t>(hdr[8]) << 8);

                    size_t rowBytes = (w + 7) / 8;
                    size_t singleFrameBytes = rowBytes * h;

                    if (w > 0 && w <= 128 && h > 0 && h <= 64 &&
                        frames > 0 && singleFrameBytes <= MAX_FRAME_BYTES &&
                        file.size() >= (KGIF_HEADER_SIZE + singleFrameBytes * frames)) {

                        String cleanName = baseName;
                        cleanName.replace(".kgif", "");

                        AnimEntry entry;
                        entry.name = cleanName;
                        entry.filePath = fullPath;
                        entry.width = w;
                        entry.height = h;
                        entry.frameCount = frames;
                        entry.frameDelayMs = (delayMs > 0) ? delayMs : 80;
                        entry.frameByteSize = singleFrameBytes;
                        _playlist.push_back(entry);
                    }
                }
            }
        }
        file.close(); // Explicitly close each scanned file!
        file = root.openNextFile();
    }
    root.close(); // Explicitly close directory handle!
}


void AnimationEngine::update(DisplayManager& oled) {
    if (_playlist.empty()) {
        if (!_staticDrawn) {
            drawEmptyFallback(oled);
            _staticDrawn = true;
        }
        return;
    }

    const AnimEntry& gif = _playlist[_currentIdx];
    if (gif.frameCount == 1 && _staticDrawn) {
        return;
    }

    uint32_t now = millis();
    if (_lastFrameMs == 0 || (now - _lastFrameMs >= gif.frameDelayMs)) {
        _lastFrameMs = now;

        File f = LittleFS.open(gif.filePath, "r");
        if (f) {
            size_t offset = KGIF_HEADER_SIZE + (_frameIdx * gif.frameByteSize);
            if (f.seek(offset) && f.read(_frameBuffer, gif.frameByteSize) == gif.frameByteSize) {
                auto& gfx = oled.canvas();
                gfx.clearDisplay();

                int16_t x = (SCREEN_WIDTH - gif.width) / 2;
                int16_t y = (SCREEN_HEIGHT - gif.height) / 2;

                gfx.drawBitmap(x, y, _frameBuffer, gif.width, gif.height, SSD1306_WHITE);
                gfx.display();
            }
            f.close();
        }

        if (gif.frameCount == 1) {
            _staticDrawn = true;
        } else {
            _frameIdx = (_frameIdx + 1) % gif.frameCount;
        }
    }
}

void AnimationEngine::next() {
    if (_playlist.empty()) return;
    select((_currentIdx + 1) % _playlist.size());
}

void AnimationEngine::prev() {
    if (_playlist.empty()) return;
    select((_currentIdx + _playlist.size() - 1) % _playlist.size());
}

void AnimationEngine::select(size_t index) {
    if (index < _playlist.size()) {
        _currentIdx = index;
        _frameIdx = 0;
        _lastFrameMs = 0;
        _staticDrawn = false;
    }
}

bool AnimationEngine::selectByName(const String& name) {
    for (size_t i = 0; i < _playlist.size(); i++) {
        if (_playlist[i].name == name) {
            select(i);
            return true;
        }
    }
    return false;
}

const char* AnimationEngine::getName(size_t index) const {
    if (_playlist.empty()) return "No GIFs";
    return (index < _playlist.size()) ? _playlist[index].name.c_str() : "";
}

bool AnimationEngine::isStaticCard(size_t index) const {
    return (index < _playlist.size()) ? (_playlist[index].frameCount == 1) : false;
}

bool AnimationEngine::deleteGif(const String& name) {
    String path = "/gifs/" + name + ".kgif";
    if (LittleFS.remove(path)) {
        reload();
        return true;
    }
    return false;
}

// Atomic BLE upload pipeline: writes to .tmp first, then renames to .kgif on completion
bool AnimationEngine::beginUpload(const String& name, size_t expectedBytes) {
    abortUpload();
    if (expectedBytes > getFreeBytes()) {
        return false; // Not enough LittleFS space
    }
    _uploadTempPath  = "/gifs/" + name + ".tmp";
    _uploadFinalPath = "/gifs/" + name + ".kgif";
    _uploadFile = LittleFS.open(_uploadTempPath, "w");
    return static_cast<bool>(_uploadFile);
}

bool AnimationEngine::writeUploadChunk(const uint8_t* data, size_t len) {
    if (!_uploadFile) return false;
    return _uploadFile.write(data, len) == len;
}

bool AnimationEngine::finishUpload() {
    if (!_uploadFile) return false;
    _uploadFile.close();

    // Remove existing file if overwriting an updated card (e.g., upi_qr or emergency)
    if (LittleFS.exists(_uploadFinalPath)) {
        LittleFS.remove(_uploadFinalPath);
    }

    if (LittleFS.rename(_uploadTempPath, _uploadFinalPath)) {
        _uploadTempPath = "";
        _uploadFinalPath = "";
        reload();
        return true;
    }
    return false;
}

void AnimationEngine::abortUpload() {
    if (_uploadFile) {
        _uploadFile.close();
    }
    if (_uploadTempPath.length() > 0 && LittleFS.exists(_uploadTempPath)) {
        LittleFS.remove(_uploadTempPath);
    }
    _uploadTempPath = "";
    _uploadFinalPath = "";
}

void AnimationEngine::drawEmptyFallback(DisplayManager& oled) {
    auto& gfx = oled.canvas();
    gfx.clearDisplay();
    gfx.setTextSize(1);
    gfx.setTextColor(SSD1306_WHITE);
    gfx.setCursor(16, 22);
    gfx.println("No GIFs Found!");
    gfx.setCursor(10, 36);
    gfx.println("Upload via App");
    gfx.display();
}
