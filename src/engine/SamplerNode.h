#pragma once
#include <JuceHeader.h>
#include "StepMatrix.h"

//==============================================================================
/**
 * SamplerNode — Synthesised percussion voices.
 *
 * Responds to MIDI NoteOn events fired by SequencerClock:
 *   Note 36 → Kick  : sine oscillator with exponential pitch-sweep (808-style)
 *   Note 38 → Snare : white noise + resonant body sine (crack + sizzle)
 *   Note 42 → HiHat : high-frequency noise burst with very short decay
 *   Note 60 → Perc  : sine pluck with second harmonic
 *
 * Up to NUM_VOICES simultaneous voices. Decay coefficients are pre-computed
 * from sample rate in prepare() — no heap allocation in processBlock().
 *
 * Called exclusively from the Audio Thread.
 */
class SamplerNode
{
public:
    //==========================================================================
    void prepare (double sampleRate, int /*blockSize*/) noexcept
    {
        sr = sampleRate;

        //  decay = 0.001 ^ (1 / (T_seconds * sampleRate))
        //  → amplitude reaches -60dB (effectively silent) after T seconds
        kickAmpDecay    = std::pow (0.001, 1.0 / (0.50 * sampleRate)); // 500 ms
        kickPitchDecay  = std::pow (0.001, 1.0 / (0.07 * sampleRate)); //  70 ms pitch sweep
        snareNoiseDecay = std::pow (0.001, 1.0 / (0.12 * sampleRate)); // 120 ms noise tail
        snareCrackDecay = std::pow (0.001, 1.0 / (0.05 * sampleRate)); //  50 ms crack body
        hihatDecay      = std::pow (0.001, 1.0 / (0.03 * sampleRate)); //  30 ms closed hat
        percDecay       = std::pow (0.001, 1.0 / (0.18 * sampleRate)); // 180 ms pluck

        for (auto& v : voices)
            v.active = false;
    }

    //==========================================================================
    void processBlock (juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi) noexcept
    {
        // Determine if any lane is currently soloed (passed via MidiBuffer metadata via note number)
        // We store laneVolume/mute/solo state from the last matrix snapshot
        // Trigger voices from every NoteOn in this block
        for (const auto meta : midi)
        {
            const auto msg = meta.getMessage();
            if (msg.isNoteOn())
                triggerVoice (msg.getNoteNumber(), msg.getVelocity());
        }

        // Render audio
        auto* L = buf.getWritePointer (0);
        auto* R = buf.getNumChannels() > 1 ? buf.getWritePointer (1) : nullptr;

        for (int i = 0; i < buf.getNumSamples(); ++i)
        {
            const float s = renderOneSample();
            L[i] += s;
            if (R) R[i] += s;
        }
    }

    /** Called from processBlock in PluginProcessor so the sampler knows lane state. */
    void updateLaneState (const StepMatrix& matrix) noexcept
    {
        bool anySoloed = false;
        for (const auto& l : matrix.lanes) if (l.soloed) { anySoloed = true; break; }

        for (int i = 0; i < StepMatrix::NUM_LANES; ++i)
        {
            const auto& l = matrix.lanes[i];
            laneActive[i] = !l.muted && (!anySoloed || l.soloed);
            laneVolume[i] = l.volume;
        }
    }

private:
    //==========================================================================
    double sr = 44100.0;
    bool laneActive[StepMatrix::NUM_LANES] = { true, true, true, true };
    float laneVolume[StepMatrix::NUM_LANES] = { 1.0f, 1.0f, 1.0f, 1.0f };

    // Pre-computed decay coefficients (set in prepare)
    double kickAmpDecay    = 0.9992;
    double kickPitchDecay  = 0.9970;
    double snareNoiseDecay = 0.9960;
    double snareCrackDecay = 0.9940;
    double hihatDecay      = 0.9900;
    double percDecay       = 0.9975;

    //==========================================================================
    struct Voice
    {
        bool   active   = false;
        int    type     = -1;   // 0=kick 1=snare 2=hihat 3=perc
        float  vel      = 1.0f;
        double ampEnv   = 0.0;  // primary amplitude envelope
        double ampEnv2  = 0.0;  // secondary envelope (snare crack / kick click)
        double pitchEnv = 0.0;  // pitch envelope (kick sweep)
        double phase    = 0.0;  // oscillator phase [0, 1)
    };

    static constexpr int NUM_VOICES = 8;
    Voice voices[NUM_VOICES];

    juce::Random rng { juce::Time::currentTimeMillis() };

    //==========================================================================
    void triggerVoice (int note, int vel) noexcept
    {
        int type = -1;
        if      (note == 36) type = 0; // kick
        else if (note == 38) type = 1; // snare
        else if (note == 42) type = 2; // hihat
        else if (note == 60) type = 3; // perc
        else return;

        // Honour mute / solo from last matrix snapshot
        if (type >= 0 && type < StepMatrix::NUM_LANES && !laneActive[type])
            return;

        // Scale velocity by lane volume
        const float scaledVel = (type >= 0 && type < StepMatrix::NUM_LANES)
                              ? juce::jlimit (0.0f, 1.0f, (vel / 127.0f) * laneVolume[type])
                              : (vel / 127.0f);

        // Prefer a free voice; if none, steal the quietest active voice of same type
        Voice* target = nullptr;

        for (auto& v : voices)
        {
            if (!v.active) { target = &v; break; }
        }

        if (target == nullptr)
        {
            // Steal: find same-type voice with smallest amplitude (nearest silence)
            double minAmp = 2.0;
            for (auto& v : voices)
            {
                if (v.type == type && v.ampEnv < minAmp)
                {
                    minAmp = v.ampEnv;
                    target = &v;
                }
            }
            // Final fallback: steal voice 0
            if (target == nullptr) target = &voices[0];
        }

        target->active   = true;
        target->type     = type;
        target->vel      = scaledVel;
        target->ampEnv   = 1.0;
        target->ampEnv2  = 1.0;
        target->pitchEnv = 1.0;
        target->phase    = 0.0;
    }

    //==========================================================================
    //==========================================================================
    float renderOneSample() noexcept
    {
        float out = 0.0f;

        const juce::ScopedTryLock sl (sampleLock);
        const bool hasLock = sl.isLocked();

        for (auto& v : voices)
        {
            if (!v.active) continue;

            float s = 0.0f;

            // Check if we have a custom sample loaded and use it
            if (v.type >= 0 && v.type < 4 && sampleLoaded[v.type] && hasLock)
            {
                const auto& buf = sampleBuffers[v.type];
                const int numSamps = buf.getNumSamples();
                if (numSamps > 0)
                {
                    double speed = sampleOriginalSampleRate[v.type] / sr;
                    int pos = (int)v.phase;
                    
                    if (pos < numSamps)
                    {
                        int nextPos = pos + 1;
                        float frac = (float)(v.phase - pos);
                        float s1 = buf.getSample (0, pos);
                        float s2 = (nextPos < numSamps) ? buf.getSample (0, nextPos) : 0.0f;
                        s = s1 + frac * (s2 - s1);
                        v.phase += speed;
                    }
                    else
                    {
                        v.active = false;
                    }
                }
                else
                {
                    v.active = false;
                }
            }
            else
            {
                switch (v.type)
                {
                    // ── Kick ──────────────────────────────────────────────────────
                    case 0:
                    {
                        // Pitch sweeps from 150 Hz → 50 Hz over ~70ms
                        const double hz = 50.0 + v.pitchEnv * 100.0;
                        v.phase = std::fmod (v.phase + hz / sr, 1.0);

                        const float sine = (float)std::sin (v.phase * juce::MathConstants<double>::twoPi);

                        // Add a short punchy transient click at the very start
                        const float click = (float)(v.pitchEnv * 0.25 * (rng.nextFloat() * 2.0f - 1.0f));

                        s = (sine + click) * (float)v.ampEnv;

                        v.pitchEnv *= kickPitchDecay;
                        v.ampEnv   *= kickAmpDecay;
                        break;
                    }

                    // ── Snare ─────────────────────────────────────────────────────
                    case 1:
                    {
                        // Sizzle: white noise with medium decay
                        const float noise = rng.nextFloat() * 2.0f - 1.0f;

                        // Body: resonant sine at ~200 Hz with fast crack decay
                        v.phase = std::fmod (v.phase + 200.0 / sr, 1.0);
                        const float body = (float)std::sin (v.phase * juce::MathConstants<double>::twoPi);

                        s = noise * (float)v.ampEnv * 0.65f
                          + body  * (float)v.ampEnv2 * 0.35f;

                        v.ampEnv  *= snareNoiseDecay;
                        v.ampEnv2 *= snareCrackDecay;
                        break;
                    }

                    // ── HiHat ─────────────────────────────────────────────────────
                    case 2:
                    {
                        // Very short bright noise burst
                        const float noise = rng.nextFloat() * 2.0f - 1.0f;
                        s = noise * (float)v.ampEnv;
                        v.ampEnv *= hihatDecay;
                        break;
                    }

                    // ── Perc ──────────────────────────────────────────────────────
                    case 3:
                    {
                        // Sine pluck at 350 Hz + second harmonic for colour
                        v.phase = std::fmod (v.phase + 350.0 / sr, 1.0);
                        const float fundamental = (float)std::sin (v.phase * juce::MathConstants<double>::twoPi);
                        const float harmonic    = (float)std::sin (v.phase * juce::MathConstants<double>::twoPi * 2.0) * 0.25f;
                        s = (fundamental + harmonic) * (float)v.ampEnv;
                        v.ampEnv *= percDecay;
                        break;
                    }

                    default: break;
                }

                if (v.ampEnv < 0.0001)
                    v.active = false;
            }

            out += s * v.vel * 0.30f; // per-voice gain + velocity scaling
        }

        // Soft clip via tanh to prevent harsh digital clipping on dense patterns
        return (float)std::tanh ((double)out);
    }

public:
    // Thread-safe sample loading
    bool loadSample (int laneIndex, const juce::File& file)
    {
        if (!file.existsAsFile())
            return false;

        juce::AudioFormatManager formatManager;
        formatManager.registerBasicFormats();

        std::unique_ptr<juce::AudioFormatReader> reader (formatManager.createReaderFor (file));
        if (reader == nullptr)
            return false;

        const int numSamples = static_cast<int> (reader->lengthInSamples);
        if (numSamples <= 0)
            return false;

        juce::AudioBuffer<float> tempBuffer (1, numSamples);
        reader->read (&tempBuffer, 0, numSamples, 0, true, false);

        const juce::ScopedLock sl (sampleLock);
        sampleBuffers[laneIndex].makeCopyOf (tempBuffer);
        sampleOriginalSampleRate[laneIndex] = reader->sampleRate;
        sampleNames[laneIndex] = file.getFileNameWithoutExtension();
        sampleLoaded[laneIndex] = true;
        return true;
    }

    juce::String getSampleName (int laneIndex) const
    {
        const juce::ScopedLock sl (sampleLock);
        return sampleNames[laneIndex];
    }

private:
    juce::CriticalSection sampleLock;
    juce::AudioBuffer<float> sampleBuffers[4];
    bool sampleLoaded[4] = { false, false, false, false };
    double sampleOriginalSampleRate[4] = { 0.0, 0.0, 0.0, 0.0 };
    juce::String sampleNames[4];
};
