#pragma once
#include <JuceHeader.h>
#include <array>

//==============================================================================
/**
 * StepMatrix — the central audio-thread-safe state store.
 *
 * Written ONLY via IPCBridge (after drainToAudioThread()).
 * Read by SequencerClock::processBlock() and ProbabilityEngine.
 *
 * Plain data — no virtuals, no heap allocation, safe for lock-free use.
 */

enum class LaneID : uint8_t { Kick=0, Snare, HiHat, Perc, Count };
static constexpr int NUM_STEPS = 16;

struct StepEvent
{
    bool    active              = false;
    uint8_t velocity            = 85;     // 0–127
    float   probability         = 1.0f;   // 0.0–1.0 (evaluated per cycle)
    int32_t grooveOffsetSamples = 0;      // micro-timing, range ±120 samples
};

struct LaneGrid
{
    LaneID  id       = LaneID::Kick;
    uint8_t rootNote = 36;   // MIDI note (C2 = kick)
    uint8_t channel  = 10;   // GM percussion channel
    float   volume   = 1.0f; // per-lane gain 0.0–1.0
    bool    muted    = false; // silences this lane entirely
    bool    soloed   = false; // when any lane is soloed, only soloed lanes fire
    std::array<StepEvent, NUM_STEPS> steps{};
};

struct StepMatrix
{
    static constexpr int NUM_LANES = static_cast<int>(LaneID::Count);

    std::array<LaneGrid, NUM_LANES> lanes;
    float    complexity  = 0.5f;  // 0.0–1.0
    float    groove      = 0.5f;  // 0.0–1.0
    uint32_t stepCount   = 16;
    uint32_t currentStep = 0;     // written by clock, read by UI

    StepMatrix()
    {
        // Default root notes (GM drum map)
        lanes[0].id = LaneID::Kick;  lanes[0].rootNote = 36;
        lanes[1].id = LaneID::Snare; lanes[1].rootNote = 38;
        lanes[2].id = LaneID::HiHat; lanes[2].rootNote = 42;
        lanes[3].id = LaneID::Perc;  lanes[3].rootNote = 60;
        for (auto& l : lanes) l.channel = 10;
    }
};
