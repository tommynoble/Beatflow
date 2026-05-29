#pragma once
#include <JuceHeader.h>
#include "StepMatrix.h"

/** Markov chain / probability matrix — mutates a StepMatrix based on
 *  Complexity (0–1) and per-step ghost probabilities from a loaded pattern JSON. */
class ProbabilityEngine
{
public:
    void setComplexity (float c) noexcept { complexity = juce::jlimit (0.f, 1.f, c); }
    void setGroove     (float g) noexcept { groove     = juce::jlimit (0.f, 1.f, g); }

    /** Mutate `matrix` in-place. Called from Message Thread after complexity changes. */
    void mutate (StepMatrix& matrix);

    /** Load a pattern JSON payload (from cloud or local cache). */
    void loadPatternJSON (const juce::String& json);

private:
    float complexity = 0.5f;
    float groove     = 0.5f;

    // Ghost step probabilities loaded from JSON (index → probability)
    std::array<float, NUM_STEPS> ghostProbs{};
    // Markov transition table: [from][to] where 0=off, 1=on
    float markov[2][2] = {{ 0.6f, 0.4f }, { 0.5f, 0.5f }};

    juce::Random rng;
};
