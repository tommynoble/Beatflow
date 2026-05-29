#pragma once
#include <JuceHeader.h>
#include "StepMatrix.h"

//==============================================================================
/**
 * SequencerClock
 *
 * Drives the step sequencer from two clock sources:
 *   1. Hosted (DAW): reads ppqPosition + bpm from AudioPlayHead — sample-accurate,
 *      tempo-map-aware, transport-locked. Latches to the nearest 16th-note grid.
 *   2. Standalone: internal PPQN accumulator driven by sampleRate + bpm.
 *
 * Called exclusively from the Audio Thread inside processBlock().
 * NO heap allocation, NO mutex, NO MessageManager calls permitted.
 */
class SequencerClock
{
public:
    static constexpr int PPQN          = 960;  // Pulses Per Quarter Note
    static constexpr int STEPS_PER_BAR = 16;
    static constexpr int TICKS_PER_STEP = PPQN / 4; // 240 ticks per 16th note

    void prepare (double sampleRate, int blockSize) noexcept;
    void reset()  noexcept;

    /**
     * Advance the clock by `numSamples` samples.
     *
     * If `playHead` is non-null (hosted mode), tempo and transport position
     * are read from the DAW and internal state is synced accordingly.
     *
     * For each step that fires within this block, writes NoteOn/NoteOff pairs
     * into `midiOut` at the correct sample offset, respecting StepMatrix data
     * (active flag, velocity, groove offset, probability roll).
     */
    void processBlock (int                    numSamples,
                       juce::MidiBuffer&      midiOut,
                       const StepMatrix&      matrix,
                       juce::AudioPlayHead*   playHead = nullptr) noexcept;

    int    getCurrentStep() const noexcept { return currentStep; }
    double getBpm()         const noexcept { return bpm; }

    /** Override BPM in standalone mode (ignored when a DAW playhead is active). */
    void setBpm (double newBpm) noexcept { bpm = newBpm; updateTicksPerSample(); }

    /** Returns true if the transport is rolling (DAW is playing, or standalone is started). */
    bool isPlaying() const noexcept { return playing; }

    /** Start / stop the standalone internal transport. */
    void setPlaying (bool shouldPlay) noexcept { playing = shouldPlay; }

private:
    void updateTicksPerSample() noexcept;

    /** Fire all active lanes for `step` into midiOut at `sampleOffset`. */
    void fireStep (int step, juce::MidiBuffer& midiOut,
                   int sampleOffset, int blockSize,
                   const StepMatrix& matrix) noexcept;

    double sampleRate      = 44100.0;
    double bpm             = 120.0;
    double ticksPerSample  = 0.0;   // PPQN ticks per audio sample
    double ppqnAccumulator = 0.0;   // fractional tick accumulator
    int    currentStep     = 0;
    bool   playing         = false;

    // Probability RNG — one per clock instance, seeded from clock time
    juce::Random rng { juce::Time::currentTimeMillis() };
};
