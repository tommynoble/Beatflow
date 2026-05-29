#pragma once
#include <JuceHeader.h>
#include "engine/StepMatrix.h"

/** ExportService — Phase 1 stub.
 *
 *  Phase 4: serialize StepMatrix to Type-1 MIDI and stem audio files.
 */
class ExportService
{
public:
    /** Serialize current StepMatrix to a Type-1 .mid file in the system temp dir.
     *  Returns the file path for the OS drag-and-drop clipboard. */
    juce::File exportMIDI (const StepMatrix& matrix, double bpm);

    /** Offline stem bounce — runs on a background thread. */
    void exportStems (const StepMatrix& matrix, double bpm,
                      std::function<void(juce::Array<juce::File>)> onComplete)
    {
        juce::ignoreUnused (matrix, bpm, onComplete);
        // TODO: Phase 4
    }
};
