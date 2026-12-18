#pragma once

#include "game.h"

#include <memory>
#include <string>

// OpenGL 3.3 renderer. The lowercase class name is retained from the original
// project to make the replacement easy to map to the old drawing class.
class drawing {
public:
    drawing();
    ~drawing();

    drawing(const drawing&) = delete;
    drawing& operator=(const drawing&) = delete;

    bool initialize(std::string& error);
    void draw(const Game& game, int framebufferWidth, int framebufferHeight);
    void shutdown();

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
