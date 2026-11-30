#include "TestSupport.hpp"
#include "game/GameSession.hpp"

using namespace overloaded::game;

OV_TEST(sessionStartsPlayingAtTheTop) {
    GameSession session(5);
    OV_CHECK(session.state() == GameSession::State::Playing);
    OV_CHECK(session.depth() == 0.0f);
}

OV_TEST(sessionFallsAndEventuallyDies) {
    GameSession session(5);
    PlayerInput idle;  // no steering, the player drops straight down the center hub line
    for (int i = 0; i < 60 * 120 && session.state() == GameSession::State::Playing; ++i) {
        session.update(1.0f / 60.0f, idle, false);
    }
    // Falling dead center hits the first hub, so the run must end.
    OV_CHECK(session.state() == GameSession::State::Dead);
    OV_CHECK(session.depth() > 0.0f);
    OV_CHECK(session.consumeDeathEvent());
    OV_CHECK(!session.consumeDeathEvent());
}

OV_TEST(sessionRestartsAfterDeath) {
    GameSession session(5);
    PlayerInput idle;
    for (int i = 0; i < 60 * 120 && session.state() == GameSession::State::Playing; ++i) {
        session.update(1.0f / 60.0f, idle, false);
    }
    // The restart request is only honoured after the short death delay, so hold
    // it down until the session comes back to life and stop there. Extra frames
    // would just fall away from the top again and make the depth check meaningless.
    for (int i = 0; i < 120 && session.state() == GameSession::State::Dead; ++i) {
        session.update(1.0f / 60.0f, idle, true);
    }
    OV_CHECK(session.state() == GameSession::State::Playing);
    OV_CHECK(session.depth() < 5.0f);
    OV_CHECK(session.bestDepth() > 0.0f);
    OV_CHECK(!session.consumeDeathEvent());
}
