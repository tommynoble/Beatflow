/**
 * @file SynthEngine.h
 * @brief High-fidelity drum synthesizer core in C++ for the BeatFlow JUCE plugin.
 * Mirrors the Web Audio synthesizers with sample-accurate DSP filters and sweeps.
 */

#pragma once

#include <cmath>
#include <random>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// A simple synthesizer voice utility
class DrumSynthVoice {
public:
    DrumSynthVoice() : sampleRate(44100.0) {}
    virtual ~DrumSynthVoice() = default;

    virtual void prepare(double sampleRateHz) {
        sampleRate = sampleRateHz;
    }

    virtual void trigger(float velocity) = 0;
    virtual float processSample() = 0;
    virtual bool isActive() const = 0;

protected:
    double sampleRate;
};

// 1. Kick Drum Voice: Deep pitch sweeps and saturation
class KickSynthVoice : public DrumSynthVoice {
public:
    void trigger(float velocity) override {
        triggerVel = velocity;
        timeInSeconds = 0.0;
        active = true;
    }

    float processSample() override {
        if (!active) return 0.0f;

        // Exponential volume decay over 0.28s
        float ampDecay = std::exp(-timeInSeconds * 12.0f);
        if (ampDecay < 0.001f) {
            active = false;
            return 0.0f;
        }

        // Exponential frequency sweep: start at 160Hz, exponentially drops down to 45Hz
        float freqSweep = 45.0f + (160.0f - 45.0f) * std::exp(-timeInSeconds * 25.0f);

        // Sinusoidal phase accumulate
        phase += (2.0 * M_PI * freqSweep) / sampleRate;
        if (phase > 2.0 * M_PI) {
            phase -= 2.0 * M_PI;
        }

        float cleanSine = std::sin(phase);

        // Saturation / Wave Shaping
        float drive = 2.0f;
        float shaped = std::tanh(cleanSine * drive * triggerVel);

        timeInSeconds += 1.0 / sampleRate;
        return shaped * ampDecay * 0.7f;
    }

    bool isActive() const override { return active; }

private:
    double phase = 0.0;
    double timeInSeconds = 0.0;
    float triggerVel = 1.0f;
    bool active = false;
};

// 2. Snare Drum Voice: Dual Snap (Pitch Sweep Option) + White Noise Sizzle
class SnareSynthVoice : public DrumSynthVoice {
public:
    SnareSynthVoice() : rd(), gen(rd()), dist(-1.0f, 1.0f) {}

    void trigger(float velocity) override {
        triggerVel = velocity;
        timeInSeconds = 0.0;
        active = true;
    }

    float processSample() override {
        if (!active) return 0.0f;

        float snapDecay = std::exp(-timeInSeconds * 30.0f); // Fast snap
        float noiseDecay = std::exp(-timeInSeconds * 16.0f); // Longer sizzle

        if (noiseDecay < 0.001f) {
            active = false;
            return 0.0f;
        }

        // Snap Oscillator
        float snapFreq = 100.0f + (180.0f - 100.0f) * std::exp(-timeInSeconds * 40.0f);
        snapPhase += (2.0 * M_PI * snapFreq) / sampleRate;
        if (snapPhase > 2.0 * M_PI) snapPhase -= 2.0 * M_PI;

        float snapOsc = std::sin(snapPhase) * snapDecay * 0.35f;

        // Noise element
        float randomSample = dist(gen);

        // Simple bandpass filter for sizzle (around 1000 - 1200Hz)
        // biquad implementation
        float sizzle = filterNoise(randomSample) * noiseDecay * 0.45f;

        timeInSeconds += 1.0 / sampleRate;
        return (snapOsc + sizzle) * triggerVel;
    }

    bool isActive() const override { return active; }

private:
    float filterNoise(float input) {
        // High-order simple bandpass coefficient approximation
        float output = (input - prevInput) * 0.4f + prevOutput * 0.85f;
        prevInput = input;
        prevOutput = output;
        return output;
    }

    double snapPhase = 0.0;
    double timeInSeconds = 0.0;
    float triggerVel = 1.0f;
    bool active = false;

    // Random noise generator
    std::random_device rd;
    std::mt19937 gen;
    std::uniform_real_distribution<float> dist;

    float prevInput = 0.0f;
    float prevOutput = 0.0f;
};

// 3. Hi-Hat Voice: High-Passed Metallic White Noise Sizzle
class HiHatSynthVoice : public DrumSynthVoice {
public:
    HiHatSynthVoice() : rd(), gen(rd()), dist(-1.0f, 1.0f) {}

    void trigger(float velocity) override {
        triggerVel = velocity;
        timeInSeconds = 0.0;
        active = true;
    }

    float processSample() override {
        if (!active) return 0.0f;

        // Extremely tight decay (~0.05s)
        float decay = std::exp(-timeInSeconds * 60.0f);
        if (decay < 0.001f) {
            active = false;
            return 0.0f;
        }

        float randomSample = dist(gen);

        // Standard high-pass filter approximation (cutting everything below 7kHz)
        float hpSample = (randomSample - prevInput) * 0.75f;
        prevInput = randomSample;

        timeInSeconds += 1.0 / sampleRate;
        return hpSample * decay * triggerVel * 0.25f;
    }

    bool isActive() const override { return active; }

private:
    double timeInSeconds = 0.0;
    float triggerVel = 1.0f;
    bool active = false;
    float prevInput = 0.0f;

    std::random_device rd;
    std::mt19937 gen;
    std::uniform_real_distribution<float> dist;
};

// 4. Perc Voice: Classic Sine / Rimshot / Conga pitch decayed
class PercSynthVoice : public DrumSynthVoice {
public:
    void trigger(float velocity) override {
        triggerVel = velocity;
        timeInSeconds = 0.0;
        active = true;
    }

    float processSample() override {
        if (!active) return 0.0f;

        float decay = std::exp(-timeInSeconds * 22.0f);
        if (decay < 0.001f) {
            active = false;
            return 0.0f;
        }

        // Drop from 480Hz down to 320Hz quickly
        float freq = 320.0f + (480.0f - 320.0f) * std::exp(-timeInSeconds * 50.0f);
        phase += (2.0 * M_PI * freq) / sampleRate;
        if (phase > 2.0 * M_PI) phase -= 2.0 * M_PI;

        timeInSeconds += 1.0 / sampleRate;
        return std::sin(phase) * decay * triggerVel * 0.38f;
    }

    bool isActive() const override { return active; }

private:
    double phase = 0.0;
    double timeInSeconds = 0.0;
    float triggerVel = 1.0f;
    bool active = false;
};
