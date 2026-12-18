#pragma once

#include <string>

// Audio is optional. The game remains playable when SDL2_mixer or the
// optional WAV files are unavailable.
class Audio {
public:
    Audio() = default;
    ~Audio();
    Audio(const Audio&) = delete;
    Audio& operator=(const Audio&) = delete;

    bool initialize(const std::string& jumpSoundPath,
                    const std::string& endSoundPath);
    void playJump();
    void playEnd();
    void shutdown();

private:
    bool initialized_{false};
    bool mixerOpened_{false};
    void* jumpChunk_{nullptr};
    void* endChunk_{nullptr};
};
