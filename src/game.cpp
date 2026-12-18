#include "game.h"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>

namespace {
constexpr float kGravity = 25.0f;
constexpr float kJumpVelocity = 11.5f;
constexpr float kLaneChangeSharpness = 13.0f;
constexpr float kCollectibleRadius = 0.48f;
}

Game::Game() {
    loadHighScore();
    reset();
}

void Game::loadHighScore() {
    std::ifstream input("highscore.txt");
    int savedScore = 0;
    if (input >> savedScore && savedScore >= 0) {
        highScore_ = savedScore;
    }
}

void Game::saveHighScore() const {
    std::ofstream output("highscore.txt", std::ios::trunc);
    if (output) output << highScore_ << '\n';
}

void Game::reset() {
    ball_ = Ball{};
    ball_.position = {0.0f, ball_.radius, 5.0f};
    obstacles_.clear();
    collectibles_.clear();

    // A longer, deterministic 655-unit course. Each row blocks one lane,
    // leaving two alternatives so the route remains fair at higher speeds.
    constexpr int hazardLanes[] = {1, 0, 2, 1, 2, 0};
    constexpr int rowCount = 39;
    constexpr float rowSpacing = 16.0f;
    for (int row = 0; row < rowCount; ++row) {
        const float z = -22.0f - static_cast<float>(row) * rowSpacing;
        const int lane = hazardLanes[row % 6];
        obstacles_.push_back({
            {kLaneX[lane], 0.85f, z},
            {2.15f, 1.7f, 2.0f},
            true
        });

        const int rewardLane = (lane + 1 + (row % 2)) % 3;
        collectibles_.push_back({{kLaneX[rewardLane], 1.35f, z - 2.6f}, false});
    }

    // A final reward cluster gives players a reason to stay alert near the finish.
    collectibles_.push_back({{-4.0f, 1.35f, -640.0f}, false});
    collectibles_.push_back({{ 0.0f, 1.35f, -640.0f}, false});
    collectibles_.push_back({{ 4.0f, 1.35f, -640.0f}, false});

    state_ = GameState::Ready;
    laneIndex_ = 1;
    score_ = 0;
    lives_ = 3;
    collectedCount_ = 0;
    distanceTravelled_ = 0.0f;
    currentSpeed_ = 9.5f;
    previousLeft_ = previousRight_ = previousJump_ = false;
    previousStart_ = previousRestart_ = false;
    jumpedThisFrame_ = false;
    endedThisFrame_ = false;
}

bool Game::sphereIntersectsBox(const Vec3f& sphereCenter, float radius,
                               const Vec3f& boxCenter, const Vec3f& boxSize) {
    const Vec3f half = boxSize * 0.5f;
    const Vec3f closest{
        std::clamp(sphereCenter.x, boxCenter.x - half.x, boxCenter.x + half.x),
        std::clamp(sphereCenter.y, boxCenter.y - half.y, boxCenter.y + half.y),
        std::clamp(sphereCenter.z, boxCenter.z - half.z, boxCenter.z + half.z)
    };
    return (sphereCenter - closest).magnitudeSquared() <= radius * radius;
}

void Game::update(float deltaTime, const InputState& input) {
    // Prevent large physics jumps after a pause, debugger stop or window drag.
    const float dt = std::clamp(deltaTime, 0.0f, 0.05f);
    jumpedThisFrame_ = false;
    endedThisFrame_ = false;
    const GameState stateAtFrameStart = state_;

    const bool leftPressed = input.left && !previousLeft_;
    const bool rightPressed = input.right && !previousRight_;
    const bool jumpPressed = input.jump && !previousJump_;
    const bool startPressed = input.start && !previousStart_;
    const bool restartPressed = input.restart && !previousRestart_;

    previousLeft_ = input.left;
    previousRight_ = input.right;
    previousJump_ = input.jump;
    previousStart_ = input.start;
    previousRestart_ = input.restart;

    if ((state_ == GameState::Won || state_ == GameState::Lost) && restartPressed) {
        reset();
        return;
    }

    if (state_ == GameState::Ready) {
        if (startPressed) state_ = GameState::Running;
        else return;
    }

    if (state_ != GameState::Running || dt <= 0.0f) return;

    if (leftPressed && !rightPressed) laneIndex_ = std::max(0, laneIndex_ - 1);
    if (rightPressed && !leftPressed) laneIndex_ = std::min(2, laneIndex_ + 1);

    const float targetX = kLaneX[laneIndex_];
    const float blend = 1.0f - std::exp(-kLaneChangeSharpness * dt);
    ball_.position.x += (targetX - ball_.position.x) * blend;

    if (jumpPressed && ball_.grounded) {
        ball_.verticalVelocity = kJumpVelocity;
        ball_.grounded = false;
        jumpedThisFrame_ = true;
    }

    if (!ball_.grounded) {
        ball_.position.y += ball_.verticalVelocity * dt;
        ball_.verticalVelocity -= kGravity * dt;
        if (ball_.position.y <= ball_.radius) {
            ball_.position.y = ball_.radius;
            ball_.verticalVelocity = 0.0f;
            ball_.grounded = true;
        }
    }

    const float speedRamp = std::min(distanceTravelled_ * 0.012f, 3.0f);
    currentSpeed_ = (input.brake ? 6.0f : 9.5f + speedRamp);
    ball_.position.z -= currentSpeed_ * dt;
    ball_.rollAngle += (currentSpeed_ * dt) / ball_.radius;
    distanceTravelled_ = std::max(0.0f, 5.0f - ball_.position.z);

    for (Obstacle& obstacle : obstacles_) {
        if (!obstacle.active) continue;
        if (sphereIntersectsBox(ball_.position, ball_.radius, obstacle.position, obstacle.size)) {
            obstacle.active = false; // One impact can only cost one life.
            --lives_;
            if (lives_ <= 0) {
                lives_ = 0;
                state_ = GameState::Lost;
                break;
            }
        }
    }

    if (state_ == GameState::Running) {
        for (Collectible& collectible : collectibles_) {
            if (collectible.collected) continue;
            const float combinedRadius = ball_.radius + kCollectibleRadius;
            if ((ball_.position - collectible.position).magnitudeSquared() <= combinedRadius * combinedRadius) {
                collectible.collected = true;
                ++collectedCount_;
            }
        }
    }

    score_ = static_cast<int>(distanceTravelled_ * 2.0f) + collectedCount_ * 100;
    if (score_ > highScore_) highScore_ = score_;

    if (state_ == GameState::Running && ball_.position.z <= kTrackEndZ) {
        state_ = GameState::Won;
    }

    endedThisFrame_ = (stateAtFrameStart == GameState::Running) &&
                      (state_ == GameState::Won || state_ == GameState::Lost);
    if (endedThisFrame_) saveHighScore();
}

std::string Game::statusText() const {
    std::ostringstream out;
    out << "3D Bounce: Neon Run | Score " << score_ << " | Best " << highScore_ << " | Lives " << lives_;
    switch (state_) {
        case GameState::Ready:   out << " | Enter: start | A/D or arrows: change lane | Space: jump"; break;
        case GameState::Running: out << " | A/D or arrows: change lane | Space: jump | S: brake"; break;
        case GameState::Won:     out << " | COURSE CLEARED! Press R to play again"; break;
        case GameState::Lost:    out << " | GAME OVER - Press R to retry"; break;
    }
    return out.str();
}
