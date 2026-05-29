#include "ExportService.h"

juce::File ExportService::exportMIDI (const StepMatrix& matrix, double bpm)
{
    juce::MidiMessageSequence sequence;

    // 1. Add Tempo Meta Event (microseconds per quarter note)
    double micros = 60000000.0 / bpm;
    auto tempoEvent = juce::MidiMessage::tempoMetaEvent ((int)micros);
    sequence.addEvent (tempoEvent, 0.0);

    const int ticksPerQuarter = 96;
    const double stepDurationTicks = ticksPerQuarter / 4.0; // 24 ticks per 16th note

    // Add note-ons and note-offs to the sequence
    for (size_t laneIdx = 0; laneIdx < matrix.lanes.size(); ++laneIdx)
    {
        const auto& lane = matrix.lanes[laneIdx];
        int pitch = lane.rootNote;

        for (size_t stepIdx = 0; stepIdx < lane.steps.size(); ++stepIdx)
        {
            const auto& step = lane.steps[stepIdx];
            if (step.active)
            {
                double absoluteTick = stepIdx * stepDurationTicks;
                int velocity = step.velocity;

                // Note On (Channel 10)
                auto onMsg = juce::MidiMessage::noteOn (lane.channel, pitch, (juce::uint8)velocity);
                sequence.addEvent (onMsg, absoluteTick);

                // Note Off after 12 ticks
                auto offMsg = juce::MidiMessage::noteOff (lane.channel, pitch);
                sequence.addEvent (offMsg, absoluteTick + 12.0);
            }
        }
    }

    sequence.updateMatchedPairs();

    juce::MidiFile midiFile;
    midiFile.setTicksPerQuarterNote (ticksPerQuarter);
    midiFile.addTrack (sequence);

    // Write to a temporary file
    auto tempDir = juce::File::getSpecialLocation (juce::File::tempDirectory);
    auto file = tempDir.getNonexistentChildFile ("Bones_Sequence", ".mid");

    juce::FileOutputStream fileStream (file);
    if (fileStream.openedOk())
    {
        midiFile.writeTo (fileStream);
    }
    return file;
}
