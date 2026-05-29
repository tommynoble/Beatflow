#include "PluginProcessor.h"
#include "PluginEditor.h"

BonesAudioProcessor::BonesAudioProcessor()
    : AudioProcessor (BusesProperties()
          .withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
}

BonesAudioProcessor::~BonesAudioProcessor() {}

//==============================================================================
void BonesAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    currentBlockSize  = samplesPerBlock;

    clock.prepare (sampleRate, samplesPerBlock);
    sampler.prepare (sampleRate, samplesPerBlock);
}

void BonesAudioProcessor::releaseResources()
{
    clock.reset();
}

//==============================================================================
void BonesAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                        juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;

    // 1. Drain the IPC queue — apply any pending UI changes to StepMatrix.
    //    This is the ONLY place StepMatrix is written from on the audio thread.
    ipcBridge.drainToAudioThread (stepMatrix, probEngine);

    // 2. Advance the sequencer clock and fire step events into midiMessages.
    //    Pass the DAW playhead so the clock can sync BPM and transport position.
    clock.processBlock (buffer.getNumSamples(), midiMessages, stepMatrix, getPlayHead());
    stepMatrix.currentStep = (uint32_t)clock.getCurrentStep();

    // 3. Update sampler with latest lane mute/solo/volume state, then render audio.
    sampler.updateLaneState (stepMatrix);
    sampler.processBlock (buffer, midiMessages);
    buffer.applyGain (masterGain.load());

    // 4. Push updated grid state back to UI (non-blocking write to UI queue).
    ipcBridge.pushStateToUI (stepMatrix, clock.getCurrentStep());
}

//==============================================================================
juce::AudioProcessorEditor* BonesAudioProcessor::createEditor()
{
    return new BonesAudioProcessorEditor (*this);
}

void BonesAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    juce::XmlElement xml ("BONES_STATE");
    xml.setAttribute ("complexity", (double)stepMatrix.complexity);
    xml.setAttribute ("groove", (double)stepMatrix.groove);

    for (int l = 0; l < StepMatrix::NUM_LANES; ++l)
    {
        const auto& lane = stepMatrix.lanes[(size_t)l];
        auto* laneXml = xml.createNewChildElement ("LANE");
        laneXml->setAttribute ("index", l);
        laneXml->setAttribute ("rootNote", (int)lane.rootNote);
        laneXml->setAttribute ("channel", (int)lane.channel);

        for (int s = 0; s < NUM_STEPS; ++s)
        {
            const auto& step = lane.steps[(size_t)s];
            if (step.active)
            {
                auto* stepXml = laneXml->createNewChildElement ("STEP");
                stepXml->setAttribute ("index", s);
                stepXml->setAttribute ("active", step.active ? 1 : 0);
                stepXml->setAttribute ("velocity", (int)step.velocity);
                stepXml->setAttribute ("probability", (double)step.probability);
                stepXml->setAttribute ("grooveOffset", (int)step.grooveOffsetSamples);
            }
        }
    }

    copyXmlToBinary (xml, destData);
}

void BonesAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));

    if (xmlState != nullptr && xmlState->hasTagName ("BONES_STATE"))
    {
        stepMatrix.complexity = (float)xmlState->getDoubleAttribute ("complexity", 0.5);
        stepMatrix.groove     = (float)xmlState->getDoubleAttribute ("groove", 0.5);

        for (auto* laneXml : xmlState->getChildIterator())
        {
            if (laneXml->hasTagName ("LANE"))
            {
                int l = laneXml->getIntAttribute ("index");
                if (l >= 0 && l < StepMatrix::NUM_LANES)
                {
                    auto& lane = stepMatrix.lanes[(size_t)l];
                    lane.rootNote = (juce::uint8)laneXml->getIntAttribute ("rootNote", lane.rootNote);
                    lane.channel  = (juce::uint8)laneXml->getIntAttribute ("channel", lane.channel);

                    // Clear all steps first
                    for (auto& s : lane.steps)
                    {
                        s.active = false;
                        s.velocity = 85;
                        s.probability = 1.0f;
                        s.grooveOffsetSamples = 0;
                    }

                    for (auto* stepXml : laneXml->getChildIterator())
                    {
                        if (stepXml->hasTagName ("STEP"))
                        {
                            int s = stepXml->getIntAttribute ("index");
                            if (s >= 0 && s < NUM_STEPS)
                            {
                                auto& step = lane.steps[(size_t)s];
                                step.active              = stepXml->getIntAttribute ("active", 0) != 0;
                                step.velocity            = (juce::uint8)stepXml->getIntAttribute ("velocity", 85);
                                step.probability         = (float)stepXml->getDoubleAttribute ("probability", 1.0);
                                step.grooveOffsetSamples = stepXml->getIntAttribute ("grooveOffset", 0);
                            }
                        }
                    }
                }
            }
        }

        // Sync with UI
        ipcBridge.pushStateToUI (stepMatrix, clock.getCurrentStep());
    }
}

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new BonesAudioProcessor();
}
