#pragma once
#include <JuceHeader.h>
#include "engine/StepMatrix.h"


//==============================================================================
/**
 * IPCBridge — the lock-free highway between Message Thread and Audio Thread.
 *
 * Uses two juce::AbstractFifo-backed SPSC queues:
 *   toEngine : UI → Audio (SET_COMPLEXITY, TOGGLE_STEP, etc.)
 *   toUI     : Audio → UI (GRID_STATE, CLOCK_TICK, EXPORT_READY)
 *
 * All methods are annotated with their legal calling thread.
 */
class IPCBridge
{
public:
    static constexpr int QUEUE_SIZE = 256; // power-of-2

    IPCBridge();

    // ── Message Thread calls ──────────────────────────────────────────────
    /** Post a raw JSON string from the WebView into the engine queue. */
    void postFromUI (const juce::String& jsonPayload);

    /** Drain the UI-bound queue; calls `callback` for each pending message. */
    void drainToUIThread (std::function<void(const juce::String&)> callback);

    // ── Audio Thread calls ────────────────────────────────────────────────
    /** Consume all pending UI messages and apply them to StepMatrix/Engine. */
    void drainToAudioThread (StepMatrix& matrix, class ProbabilityEngine& prob);

    /** Push updated grid + clock state back to the UI queue. */
    void pushStateToUI (const StepMatrix& matrix, uint32_t currentStep);

private:
    struct Slot { char data[512] = {}; int len = 0; };

    // to-engine: written by Message Thread, read by Audio Thread
    juce::AbstractFifo  toEngineFifo  { QUEUE_SIZE };
    std::array<Slot, QUEUE_SIZE> toEngineSlots;

    // to-UI: written by Audio Thread, read by Message Thread
    juce::AbstractFifo  toUIFifo      { QUEUE_SIZE };
    std::array<Slot, QUEUE_SIZE> toUISlots;
};
