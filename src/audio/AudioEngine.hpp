#pragma once

#include <memory>

namespace overloaded::audio {

struct AudioState;

// Fully procedural audio: a wind rush that rises with fall speed and a low
// thump on death. No sound files. If audio is disabled at build time, or the
// device cannot be opened, every call is a harmless no-op.
class AudioEngine {
  public:
    AudioEngine();
    ~AudioEngine();

    AudioEngine(const AudioEngine &) = delete;
    AudioEngine &operator=(const AudioEngine &) = delete;

    bool isActive() const;
    void setIntensity(float speed01);
    // Master gain, 0 .. 1. Applied on the audio thread.
    void setVolume(float volume);
    void playDeath();

  private:
    std::unique_ptr<AudioState> state_;
};

} // namespace overloaded::audio
