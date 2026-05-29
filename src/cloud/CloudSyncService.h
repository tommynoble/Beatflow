#pragma once
#include <JuceHeader.h>

/** CloudSyncService — Phase 1 stub.
 *
 *  In Phase 3 this will:
 *    - Fetch genre-specific pattern JSON from the AWS Lambda endpoint
 *    - Parse the payload and push StepMatrix updates via IPCBridge
 *    - Cache patterns locally using juce::File
 */
class CloudSyncService : private juce::Thread
{
public:
    CloudSyncService() : juce::Thread ("CloudSync") {}
    ~CloudSyncService() override { stopThread (2000); }

    /** Call from the Message Thread to trigger a genre pattern fetch. */
    void fetchPattern (const juce::String& genre,
                       std::function<void(juce::String json)> onResult)
    {
        juce::ignoreUnused (genre, onResult);
        // TODO: Phase 3 — HTTP fetch via juce::URL
    }

    /** Returns the most recently fetched pattern JSON, or empty string. */
    juce::String getLatestPatternJSON() const { return {}; }

private:
    void run() override {} // TODO: Phase 3 — background HTTP polling loop

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CloudSyncService)
};

