#include "ProbabilityEngine.h"

void ProbabilityEngine::mutate (StepMatrix& matrix)
{
    // For each lane, for each step:
    //   p_fire = base_active + ghost_prob[i] * complexity + markov(prev, complexity)
    for (auto& lane : matrix.lanes)
    {
        int prevState = 0;
        for (int i = 0; i < NUM_STEPS; ++i)
        {
            auto& step = lane.steps[i];
            float p = (step.active ? 1.0f : 0.0f);
            p += ghostProbs[i] * complexity;
            p += markov[prevState][1] * complexity * 0.3f;
            p  = juce::jlimit (0.0f, 1.0f, p);

            step.probability = p;
            // Evaluate probability roll once per pattern cycle (not per block)
            step.active = (rng.nextFloat() < p);

            prevState = step.active ? 1 : 0;
        }
    }
}

void ProbabilityEngine::loadPatternJSON (const juce::String& json)
{
    auto root = juce::JSON::parse (json);
    if (!root.isObject()) return;

    auto* ghostObj = root.getDynamicObject();
    if (!ghostObj) return;

    // Parse ghost_probabilities: { "index_3": 0.35, "index_11": 0.60 }
    if (auto* gp = root["ghost_probabilities"].getDynamicObject())
    {
        ghostProbs.fill (0.0f);
        for (auto& prop : gp->getProperties())
        {
            juce::String key = prop.name.toString(); // "index_3"
            int idx = key.fromFirstOccurrenceOf ("_", false, false).getIntValue();
            if (idx >= 0 && idx < NUM_STEPS)
                ghostProbs[idx] = (float) prop.value;
        }
    }

    // Parse markov_transitions: { "0→0": 0.6, "0→1": 0.4, ... }
    if (auto* mt = root["markov_transitions"].getDynamicObject())
    {
        auto set = [&] (const char* key, int r, int c) {
            auto v = (*mt->getProperties().begin()); // placeholder
            juce::ignoreUnused (v);
            auto val = mt->getProperty (key);
            if (!val.isVoid()) markov[r][c] = (float) val;
        };
        set ("0\u21920", 0, 0); set ("0\u21921", 0, 1);
        set ("1\u21920", 1, 0); set ("1\u21921", 1, 1);
    }
}
