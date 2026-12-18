#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include "audio.h"
#include "drawing.h"
#include "game.h"

#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <string>

namespace {
void glfwErrorCallback(int code, const char* description) {
    std::cerr << "GLFW error " << code << ": " << description << '\n';
}

bool keyDown(GLFWwindow* window, int key) {
    return glfwGetKey(window, key) == GLFW_PRESS;
}

InputState readInput(GLFWwindow* window) {
    InputState input;
    input.left = keyDown(window, GLFW_KEY_LEFT) || keyDown(window, GLFW_KEY_A);
    input.right = keyDown(window, GLFW_KEY_RIGHT) || keyDown(window, GLFW_KEY_D);
    input.jump = keyDown(window, GLFW_KEY_SPACE);
    input.start = keyDown(window, GLFW_KEY_ENTER) || keyDown(window, GLFW_KEY_KP_ENTER);
    input.restart = keyDown(window, GLFW_KEY_R);
    input.brake = keyDown(window, GLFW_KEY_DOWN) || keyDown(window, GLFW_KEY_S);
    return input;
}
}

int main() {
    glfwSetErrorCallback(glfwErrorCallback);
    if (glfwInit() != GLFW_TRUE) {
        std::cerr << "Could not initialize GLFW. Check your graphics drivers and GLFW installation.\n";
        return EXIT_FAILURE;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
#endif
    glfwWindowHint(GLFW_SAMPLES, 4);

    GLFWwindow* window = glfwCreateWindow(1280, 800, "3D Bounce: Neon Run", nullptr, nullptr);
    if (!window) {
        std::cerr << "Could not create an OpenGL 3.3 window.\n";
        glfwTerminate();
        return EXIT_FAILURE;
    }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1); // V-sync; avoids an unrestricted busy render loop.

    glewExperimental = GL_TRUE;
    const GLenum glewStatus = glewInit();
    if (glewStatus != GLEW_OK) {
        std::cerr << "Could not initialize GLEW: "
                  << reinterpret_cast<const char*>(glewGetErrorString(glewStatus)) << '\n';
        glfwDestroyWindow(window);
        glfwTerminate();
        return EXIT_FAILURE;
    }
    // Some GLEW builds leave a harmless GL_INVALID_ENUM after core-profile init.
    while (glGetError() != GL_NO_ERROR) {}

    std::cout << "OpenGL renderer: " << glGetString(GL_RENDERER) << '\n';
    std::cout << "OpenGL version:  " << glGetString(GL_VERSION) << '\n';

    drawing renderer;
    std::string rendererError;
    if (!renderer.initialize(rendererError)) {
        std::cerr << rendererError << '\n';
        renderer.shutdown();
        glfwDestroyWindow(window);
        glfwTerminate();
        return EXIT_FAILURE;
    }

    Audio audio;
    audio.initialize("assets/jump.wav", "assets/over.wav"); // Both WAV effects are optional.

    Game game;
    double previousTime = glfwGetTime();
    double titleUpdateTime = previousTime;

    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();
        if (keyDown(window, GLFW_KEY_ESCAPE)) {
            glfwSetWindowShouldClose(window, GLFW_TRUE);
        }

        const double now = glfwGetTime();
        const float deltaTime = static_cast<float>(now - previousTime);
        previousTime = now;

        game.update(deltaTime, readInput(window));
        if (game.jumpedThisFrame()) audio.playJump();
        if (game.endedThisFrame()) audio.playEnd();

        int framebufferWidth = 0;
        int framebufferHeight = 0;
        glfwGetFramebufferSize(window, &framebufferWidth, &framebufferHeight);
        renderer.draw(game, framebufferWidth, framebufferHeight);
        glfwSwapBuffers(window);

        if (now - titleUpdateTime > 0.20) {
            const std::string title = game.statusText();
            glfwSetWindowTitle(window, title.c_str());
            titleUpdateTime = now;
        }
    }

    // Keep a new record even if the player closes the game before finishing.
    game.saveHighScore();

    // OpenGL resources must be released while the context is still current.
    renderer.shutdown();
    audio.shutdown();
    glfwDestroyWindow(window);
    glfwTerminate();
    std::cout << "3D Bounce closed cleanly.\n";
    return EXIT_SUCCESS;
}
