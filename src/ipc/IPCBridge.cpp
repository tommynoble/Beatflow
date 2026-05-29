#include "IPCBridge.h"
#include "../engine/ProbabilityEngine.h"

IPCBridge::IPCBridge() {}

//==============================================================================
// Message Thread → Engine
void IPCBridge::postFromUI (const juce::String& jsonPayload)
{
    // Called on Message Thread — non-blocking write
    const auto bytes = jsonPayload.toRawUTF8();
    const int  len   = (int) jsonPayload.getNumBytesAsUTF8();
    if (len >= (int) sizeof (Slot::data)) { jassertfalse; return; }

    int start1, size1, start2, size2;
    toEngineFifo.prepareToWrite (1, start1, size1, start2, size2);
    if (size1 > 0)
    {
        std::memcpy (toEngineSlots[start1].data, bytes, (size_t) len);
        toEngineSlots[start1].len = len;
        toEngineFifo.finishedWrite (1);
    }
}

//==============================================================================
// Audio Thread: apply queued messages to StepMatrix
void IPCBridge::drainToAudioThread (StepMatrix& matrix, ProbabilityEngine& prob)
{
    int start1, size1, start2, size2;
    toEngineFifo.prepareToRead (toEngineFifo.getNumReady(),
                                 start1, size1, start2, size2);

    auto process = [&] (int idx) {
        const auto& slot = toEngineSlots[idx];
        juce::String json (slot.data, (size_t) slot.len);
        // TODO: parse JSON and dispatch to matrix / probEngine
        // Example: { "type":"SET_COMPLEXITY", "value":0.7 }
        // var obj = juce::JSON::parse(json);
        // if (obj["type"] == "SET_COMPLEXITY") matrix.complexity = (float)obj["value"];
        juce::ignoreUnused (json, matrix, prob);
    };

    for (int i = 0; i < size1; ++i) process (start1 + i);
    for (int i = 0; i < size2; ++i) process (start2 + i);
    toEngineFifo.finishedRead (size1 + size2);
}

//==============================================================================
// Audio Thread: push state snapshot to UI queue
void IPCBridge::pushStateToUI (const StepMatrix& matrix, uint32_t currentStep)
{
    // Build a minimal JSON tick payload — no heap alloc (fixed-size buffer)
    char buf[64];
    const int len = std::snprintf (buf, sizeof(buf),
        R"({"type":"CLOCK_TICK","step":%u})", currentStep);

    int start1, size1, start2, size2;
    toUIFifo.prepareToWrite (1, start1, size1, start2, size2);
    if (size1 > 0)
    {
        std::memcpy (toUISlots[start1].data, buf, (size_t) len);
        toUISlots[start1].len = len;
        toUIFifo.finishedWrite (1);
    }
    juce::ignoreUnused (matrix);
}

//==============================================================================
// Message Thread: drain UI-bound queue and fire callback
void IPCBridge::drainToUIThread (std::function<void(const juce::String&)> callback)
{
    int start1, size1, start2, size2;
    toUIFifo.prepareToRead (toUIFifo.getNumReady(),
                             start1, size1, start2, size2);

    auto fire = [&] (int idx) {
        const auto& slot = toUISlots[idx];
        callback (juce::String (slot.data, (size_t) slot.len));
    };

    for (int i = 0; i < size1; ++i) fire (start1 + i);
    for (int i = 0; i < size2; ++i) fire (start2 + i);
    toUIFifo.finishedRead (size1 + size2);
}
