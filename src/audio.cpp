#include "audio.h"

#include <iostream>

#ifdef BOUNCE_WITH_SDL_MIXER
#include <SDL2/SDL.h>
#include <SDL2/SDL_mixer.h>
#endif

Audio::~Audio() {
    shutdown();
}

bool Audio::initialize(const std::string& jumpSoundPath,
                       const std::string& endSoundPath) {
    shutdown();
#ifdef BOUNCE_WITH_SDL_MIXER
    if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) {
        std::cerr << "Audio disabled: " << SDL_GetError() << '\n';
        return false;
    }
    initialized_ = true;
    if (Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 2048) != 0) {
        std::cerr << "Audio mixer unavailable: " << Mix_GetError() << '\n';
        shutdown();
        return false;
    }
    mixerOpened_ = true;

    jumpChunk_ = Mix_LoadWAV(jumpSoundPath.c_str());
    if (jumpChunk_ == nullptr) {
        std::cerr << "Jump sound not loaded (optional): " << Mix_GetError() << '\n';
    }
    endChunk_ = Mix_LoadWAV(endSoundPath.c_str());
    if (endChunk_ == nullptr) {
        std::cerr << "End-game sound not loaded (optional): " << Mix_GetError() << '\n';
    }
    return jumpChunk_ != nullptr || endChunk_ != nullptr;
#else
    (void)jumpSoundPath;
    (void)endSoundPath;
    std::cout << "SDL2_mixer not found at build time; audio is disabled.\n";
    return false;
#endif
}

void Audio::playJump() {
#ifdef BOUNCE_WITH_SDL_MIXER
    if (jumpChunk_ != nullptr) {
        Mix_PlayChannel(-1, static_cast<Mix_Chunk*>(jumpChunk_), 0);
    }
#endif
}

void Audio::playEnd() {
#ifdef BOUNCE_WITH_SDL_MIXER
    if (endChunk_ != nullptr) {
        Mix_PlayChannel(-1, static_cast<Mix_Chunk*>(endChunk_), 0);
    }
#endif
}

void Audio::shutdown() {
#ifdef BOUNCE_WITH_SDL_MIXER
    if (jumpChunk_ != nullptr) {
        Mix_FreeChunk(static_cast<Mix_Chunk*>(jumpChunk_));
        jumpChunk_ = nullptr;
    }
    if (endChunk_ != nullptr) {
        Mix_FreeChunk(static_cast<Mix_Chunk*>(endChunk_));
        endChunk_ = nullptr;
    }
    if (mixerOpened_) {
        Mix_CloseAudio();
        mixerOpened_ = false;
    }
    if (initialized_) {
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
        initialized_ = false;
    }
#else
    initialized_ = false;
    mixerOpened_ = false;
    jumpChunk_ = nullptr;
    endChunk_ = nullptr;
#endif
}
