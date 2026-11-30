#include "audio/AudioEngine.hpp"

#include "utils/Logger.hpp"

#if defined(OVERLOADED_AUDIO)

#define MINIAUDIO_IMPLEMENTATION
#define MA_NO_DECODING
#define MA_NO_ENCODING
#define MA_NO_GENERATION
#include <miniaudio.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>

#include "utils/MathUtils.hpp"

namespace overloaded::audio {

struct AudioState {
    ma_device device{};
    bool deviceReady = false;

    std::atomic<float> intensity{0.0f};
    std::atomic<float> volume{1.0f};
    std::atomic<bool> deathTrigger{false};

    // Audio thread only
    std::uint32_t rngState = 0x1234567u;
    float lowpass = 0.0f;
    float smoothIntensity = 0.0f;
    float dronePhase = 0.0f;
    float deathPhase = 0.0f;
    float deathEnvelope = 0.0f;
};

namespace {

void dataCallback(ma_device *device, void *output, const void *, ma_uint32 frameCount) {
    auto *state = static_cast<AudioState *>(device->pUserData);
    auto *out = static_cast<float *>(output);
    const float sampleRate = static_cast<float>(device->sampleRate);
    const float target = state->intensity.load(std::memory_order_relaxed);
    const float gain = state->volume.load(std::memory_order_relaxed);

    if (state->deathTrigger.exchange(false)) state->deathEnvelope = 1.0f;

    for (ma_uint32 i = 0; i < frameCount; ++i) {
        state->smoothIntensity += (target - state->smoothIntensity) * 0.0002f;
        const float s = state->smoothIntensity;

        // xorshift white noise
        std::uint32_t x = state->rngState;
        x ^= x << 13;
        x ^= x >> 17;
        x ^= x << 5;
        state->rngState = x;
        const float noise = static_cast<float>(x) / 4294967295.0f * 2.0f - 1.0f;

        // Wind: low passed noise that opens up with speed.
        const float coefficient = 0.015f + 0.25f * s;
        state->lowpass += coefficient * (noise - state->lowpass);
        const float wind = state->lowpass * (0.25f + 1.1f * s);

        state->dronePhase += utils::twoPi * (48.0f + 60.0f * s) / sampleRate;
        if (state->dronePhase > utils::twoPi) state->dronePhase -= utils::twoPi;
        const float drone = std::sin(state->dronePhase) * 0.07f * (0.5f + s);

        state->deathEnvelope *= 0.99992f;
        state->deathPhase += utils::twoPi * (25.0f + 70.0f * state->deathEnvelope) / sampleRate;
        if (state->deathPhase > utils::twoPi) state->deathPhase -= utils::twoPi;
        const float env = state->deathEnvelope;
        const float thump = std::sin(state->deathPhase) * env * 0.6f + noise * env * env * 0.25f;

        const float sample = std::clamp((wind + drone + thump) * 0.5f * gain, -1.0f, 1.0f);
        out[i * 2] = sample;
        out[i * 2 + 1] = sample;
    }
}

} // namespace

AudioEngine::AudioEngine() : state_(std::make_unique<AudioState>()) {
    ma_device_config config = ma_device_config_init(ma_device_type_playback);
    config.playback.format = ma_format_f32;
    config.playback.channels = 2;
    config.sampleRate = 48000;
    config.dataCallback = dataCallback;
    config.pUserData = state_.get();

    if (ma_device_init(nullptr, &config, &state_->device) != MA_SUCCESS) {
        OV_LOG_WARN("Audio device unavailable, running silent");
        return;
    }
    if (ma_device_start(&state_->device) != MA_SUCCESS) {
        OV_LOG_WARN("Audio device failed to start, running silent");
        ma_device_uninit(&state_->device);
        return;
    }
    state_->deviceReady = true;
}

AudioEngine::~AudioEngine() {
    if (state_ && state_->deviceReady) ma_device_uninit(&state_->device);
}

bool AudioEngine::isActive() const {
    return state_ && state_->deviceReady;
}

void AudioEngine::setIntensity(float speed01) {
    if (isActive()) state_->intensity.store(utils::saturate(speed01), std::memory_order_relaxed);
}

void AudioEngine::setVolume(float volume) {
    if (isActive()) state_->volume.store(utils::saturate(volume), std::memory_order_relaxed);
}

void AudioEngine::playDeath() {
    if (isActive()) state_->deathTrigger.store(true);
}

} // namespace overloaded::audio

#else // audio disabled at build time

namespace overloaded::audio {

struct AudioState {};

AudioEngine::AudioEngine() {
    OV_LOG_INFO("Audio disabled at build time");
}
AudioEngine::~AudioEngine() = default;
bool AudioEngine::isActive() const {
    return false;
}
void AudioEngine::setIntensity(float) {}
void AudioEngine::setVolume(float) {}
void AudioEngine::playDeath() {}

} // namespace overloaded::audio

#endif
