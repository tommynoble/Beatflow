#include "SequencerClock.h"

void SequencerClock::prepare (double sr, int /*blockSize*/) noexcept
{
    sampleRate = sr;
    updateTicksPerSample();
}

void SequencerClock::reset() noexcept
{
    ppqnAccumulator = 0.0;
    currentStep     = 0;
    playing         = false;
}

void SequencerClock::updateTicksPerSample() noexcept
{
    // ticks/sample = (PPQN * BPM) / (60 * sampleRate)
    ticksPerSample = (static_cast<double> (PPQN) * bpm) / (60.0 * sampleRate);
}

//==============================================================================
void SequencerClock::processBlock (int                  numSamples,
                                   juce::MidiBuffer&    midiOut,
                                   const StepMatrix&    matrix,
                                   juce::AudioPlayHead* playHead) noexcept
{
    // ── 1. DAW sync ─────────────────────────────────────────────────────────
    if (playHead != nullptr)
    {
        if (auto pos = playHead->getPosition())
        {
            // Sync transport state
            playing = pos->getIsPlaying();

            // Sync BPM from DAW tempo map
            if (auto tempo = pos->getBpm())
            {
                bpm = *tempo;
                updateTicksPerSample();
            }

            // Snap currentStep to DAW ppqPosition (16th-note grid)
            if (auto ppq = pos->getPpqPosition())
            {
                // Each quarter note = 4 steps; entire bar = 16 steps
                double ppqInBar = std::fmod (*ppq, 4.0); // position within a 4/4 bar
                int    snapStep = static_cast<int> (ppqInBar * 4.0) % STEPS_PER_BAR;

                // Only snap if we've drifted by more than one step to avoid jitter
                if (std::abs (snapStep - currentStep) > 1)
                    currentStep = snapStep;

                // Re-derive accumulator from fractional PPQ position
                double fracPPQ  = *ppq - std::floor (*ppq);          // 0..1
                double fracStep = fracPPQ * 4.0;                     // 0..4 steps worth
                ppqnAccumulator = std::fmod (fracStep, 1.0) * TICKS_PER_STEP;
            }
        }
    }

    if (!playing)
        return;

    // ── 2. Per-sample tick accumulation ─────────────────────────────────────
    for (int s = 0; s < numSamples; ++s)
    {
        ppqnAccumulator += ticksPerSample;

        while (ppqnAccumulator >= static_cast<double> (TICKS_PER_STEP))
        {
            ppqnAccumulator -= static_cast<double> (TICKS_PER_STEP);
            fireStep (currentStep, midiOut, s, numSamples, matrix);
            currentStep = (currentStep + 1) % STEPS_PER_BAR;
        }
    }
}

//==============================================================================
void SequencerClock::fireStep (int step, juce::MidiBuffer& midiOut,
                                int sampleOffset, int blockSize,
                                const StepMatrix& matrix) noexcept
{
    // Determine if any lane is soloed — if so, only soloed lanes fire
    bool anySoloed = false;
    for (const auto& l : matrix.lanes)
        if (l.soloed) { anySoloed = true; break; }

    for (int laneIdx = 0; laneIdx < StepMatrix::NUM_LANES; ++laneIdx)
    {
        const auto& lane = matrix.lanes[laneIdx];
        const auto& ev   = lane.steps[step];

        // Mute / Solo gates
        if (lane.muted)  continue;
        if (anySoloed && !lane.soloed) continue;

        if (!ev.active) continue;

        // Probability gate: roll against per-step probability each cycle
        if (ev.probability < 1.0f && rng.nextFloat() >= ev.probability)
            continue;

        // Groove micro-timing: clamp offset to [0, blockSize-1], scaled by matrix.groove
        const int offset = juce::jlimit (0, blockSize - 1,
                                         sampleOffset + juce::roundToInt ((float) ev.grooveOffsetSamples * matrix.groove));

        // Note duration: 1/8 of a block, minimum 20 samples
        const int noteOff = juce::jlimit (offset + 1, blockSize - 1,
                                           offset + juce::jmax (20, blockSize / 8));

        // Apply per-lane volume to MIDI velocity (clamped to 1–127)
        const uint8_t scaledVel = (uint8_t) juce::jlimit (1, 127,
                                      juce::roundToInt (ev.velocity * lane.volume));

        midiOut.addEvent (
            juce::MidiMessage::noteOn  (lane.channel, lane.rootNote, scaledVel),
            offset);

        midiOut.addEvent (
            juce::MidiMessage::noteOff (lane.channel, lane.rootNote, (juce::uint8) 0),
            noteOff);
    }
}
