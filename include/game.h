#pragma once

#include "vec3f.h"

#include <string>
#include <vector>

enum class GameState { Ready, Running, Won, Lost };

struct InputState {
    bool left{false};
    bool right{false};
    bool jump{false};
    bool start{false};
    bool restart{false};
    bool brake{false};
};

struct Ball {
    Vec3f position{0.0f, 0.85f, 5.0f};
    float radius{0.85f};
    float verticalVelocity{0.0f};
    float rollAngle{0.0f};
    bool grounded{true};
};

struct Obstacle {
    Vec3f position; // Centre of the obstacle.
    Vec3f size;     // Full width, height and depth.
    bool active{true};
};

struct Collectible {
    Vec3f position;
    bool collected{false};
};

class Game {
public:
    Game();

    void reset();
    void update(float deltaTime, const InputState& input);

    const Ball& ball() const { return ball_; }
    const std::vector<Obstacle>& obstacles() const { return obstacles_; }
    const std::vector<Collectible>& collectibles() const { return collectibles_; }
    GameState state() const { return state_; }
    int score() const { return score_; }
    int lives() const { return lives_; }
    float distanceTravelled() const { return distanceTravelled_; }
    float currentSpeed() const { return currentSpeed_; }
    bool jumpedThisFrame() const { return jumpedThisFrame_; }
    bool endedThisFrame() const { return endedThisFrame_; }
    int highScore() const { return highScore_; }
    float trackEndZ() const { return kTrackEndZ; }
    float trackLength() const { return kTrackStartZ - kTrackEndZ; }
    void saveHighScore() const;
    std::string statusText() const;

private:
    static constexpr float kLaneX[3] = {-4.0f, 0.0f, 4.0f};
    static constexpr float kTrackStartZ = 5.0f;
    static constexpr float kTrackEndZ = -650.0f;

    Ball ball_{};
    std::vector<Obstacle> obstacles_;
    std::vector<Collectible> collectibles_;
    GameState state_{GameState::Ready};
    int laneIndex_{1};
    int score_{0};
    int highScore_{0};
    int lives_{3};
    int collectedCount_{0};
    float distanceTravelled_{0.0f};
    float currentSpeed_{9.5f};
    bool previousLeft_{false};
    bool previousRight_{false};
    bool previousJump_{false};
    bool previousStart_{false};
    bool previousRestart_{false};
    bool jumpedThisFrame_{false};
    bool endedThisFrame_{false};

    void loadHighScore();

    static bool sphereIntersectsBox(const Vec3f& sphereCenter, float radius,
                                    const Vec3f& boxCenter, const Vec3f& boxSize);
};
