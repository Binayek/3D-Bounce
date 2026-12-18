#include "game.h"

#include <cassert>

int main() {
    Game game;
    assert(game.state() == GameState::Ready);
    assert(game.lives() == 3);
    assert(game.trackLength() > 600.0f);
    assert(game.trackEndZ() < -600.0f);
    assert(game.obstacles().size() >= 39);
    assert(game.collectibles().size() >= 39);

    InputState input;
    game.update(1.0f / 60.0f, input);
    assert(game.state() == GameState::Ready);
    assert(!game.endedThisFrame());

    input.start = true;
    game.update(1.0f / 60.0f, input);
    assert(game.state() == GameState::Running);

    input.start = false;
    for (int i = 0; i < 20; ++i) game.update(1.0f / 60.0f, input);
    assert(game.ball().position.z < 5.0f);
    assert(game.score() > 0);
    assert(game.highScore() >= game.score());

    input.jump = true;
    game.update(1.0f / 60.0f, input);
    assert(game.jumpedThisFrame());
    assert(!game.ball().grounded);
    game.saveHighScore();

    // Staying in the center lane hits three center-lane hazards and ends the run.
    Game collisionGame;
    InputState collisionInput;
    collisionInput.start = true;
    collisionGame.update(1.0f / 60.0f, collisionInput);
    collisionInput.start = false;
    int endEvents = 0;
    for (int i = 0; i < 3000 && collisionGame.state() == GameState::Running; ++i) {
        collisionGame.update(0.05f, collisionInput);
        if (collisionGame.endedThisFrame()) ++endEvents;
    }
    assert(collisionGame.state() == GameState::Lost);
    assert(collisionGame.lives() == 0);
    assert(endEvents == 1);

    // Restart restores the three hearts but retains the best score.
    const int bestBeforeRestart = collisionGame.highScore();
    collisionInput.restart = true;
    collisionGame.update(1.0f / 60.0f, collisionInput);
    assert(collisionGame.state() == GameState::Ready);
    assert(collisionGame.lives() == 3);
    assert(collisionGame.highScore() >= bestBeforeRestart);

    // A new Game instance reads the saved best score from disk.
    collisionGame.saveHighScore();
    Game reloaded;
    assert(reloaded.highScore() >= collisionGame.highScore());
    return 0;
}
