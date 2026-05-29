/**
 * @file PluginProcessor.cpp
 * @brief Processor realization. Real-time sample accurate positioning.
 */

#include "PluginProcessor.h"
#include "PluginEditor.h"

BeatFlowAudioProcessor::BeatFlowAudioProcessor()
    : AudioProcessor (BusesProperties()
                      .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                      .withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
    // High-quality Initial Default sequence template matched on startup: Trap groove!
    // KICK Hits: Beat 1, 8, 10
    stepMatrix[0][0] = true;
    stepMatrix[0][7] = true;
    stepMatrix[0][9] = true;
    
    // SNARE Hits: Beat 5, 13
    stepMatrix[1][4] = true;
    stepMatrix[1][12] = true;

    // HIHAT Hits: Standard running sixteenths
    for (int i = 0; i < 16; i += 2) {
        stepMatrix[2][i] = true;
    }
}

BeatFlowAudioProcessor::~BeatFlowAudioProcessor() = default;

void BeatFlowAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    kickVoice.prepare(sampleRate);
    snareVoice.prepare(sampleRate);
    hihatVoice.prepare(sampleRate);
    percVoice.prepare(sampleRate);

    currentSamplePosition = 0;
    lastTriggeredSixteenth = -1;

    // Estimate time-chunk 
    double secondsPerBeat = 60.0 / internalBpm;
    double secondsPerSixteenth = secondsPerBeat / 4.0;
    samplesPerSixteenth = secondsPerSixteenth * sampleRate;
}

void BeatFlowAudioProcessor::releaseResources() {}

bool BeatFlowAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    if (layouts.getMainOutput() != juce::AudioChannelSet::mono()
     && layouts.getMainOutput() != juce::AudioChannelSet::stereo())
        return false;

    return true;
}

void BeatFlowAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    auto totalNumInputChannels  = getTotalNumInputChannels();
    auto totalNumOutputChannels = getTotalNumOutputChannels();

    // Clear buffer remainder inputs to prevent garbage noises
    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear (i, 0, buffer.getNumSamples());

    const int numSamples = buffer.getNumSamples();
    const double currentSampleRate = getSampleRate();

    // 1. Synchronize to Host DAW Timeline timeline if playing of DAW is active
    bool hostIsPlaying = false;
    double hostBpm = internalBpm;
    double ppqPosition = 0;

    if (auto* playHead = getPlayHead())
    {
        if (auto positionInfo = playHead->getPosition())
        {
            if (positionInfo->getIsPlaying()) {
                hostIsPlaying = true;
                isPlaying = true;
            }
            if (auto optionalBpm = positionInfo->getBpm()) {
                hostBpm = *optionalBpm;
                internalBpm = hostBpm;
            }
            if (auto optionalPpq = positionInfo->getPpqPosition()) {
                ppqPosition = *optionalPpq;
            }
        }
    }

    // Recalculate ticks
    double secondsPerBeat = 60.0 / hostBpm;
    double secondsPerSixteenth = secondsPerBeat / 4.0;
    samplesPerSixteenth = secondsPerSixteenth * currentSampleRate;

    // Loop through individual buffer samples to make playhead markers highly accurate
    for (int sampleIdx = 0; sampleIdx < numSamples; ++sampleIdx)
    {
        if (isPlaying)
        {
            int sixteenthStep = 0;

            if (hostIsPlaying) {
                // Derived from absolute beat timeline metric of host DAW
                double ppqSixteenths = ppqPosition * 4.0;
                sixteenthStep = static_cast<int>(std::floor(ppqSixteenths)) % 16;
            } else {
                // Standalone local loop playback
                sixteenthStep = static_cast<int>(std::floor(currentSamplePosition / samplesPerSixteenth)) % 16;
            }

            activeStep = sixteenthStep;

            if (sixteenthStep != lastTriggeredSixteenth)
            {
                lastTriggeredSixteenth = sixteenthStep;

                // Fire triggers
                if (stepMatrix[0][sixteenthStep] && !trackMute[0]) 
                    kickVoice.trigger(stepVelocities[0][sixteenthStep]);
                
                if (stepMatrix[1][sixteenthStep] && !trackMute[1]) 
                    snareVoice.trigger(stepVelocities[1][sixteenthStep]);
                
                if (stepMatrix[2][sixteenthStep] && !trackMute[2]) 
                    hihatVoice.trigger(stepVelocities[2][sixteenthStep]);
                
                if (stepMatrix[3][sixteenthStep] && !trackMute[3]) 
                    percVoice.trigger(stepVelocities[3][sixteenthStep]);
            }

            currentSamplePosition++;
        }

        // Process audio summation from voices
        float voiceSum = 0.0f;
        voiceSum += kickVoice.processSample();
        voiceSum += snareVoice.processSample();
        voiceSum += hihatVoice.processSample();
        voiceSum += percVoice.processSample();

        // Master gain attenuation
        voiceSum *= masterVolume;

        // Apply sample to left/right speakers output channels
        for (int channel = 0; channel < totalNumOutputChannels; ++channel)
        {
            auto* channelData = buffer.getWritePointer (channel);
            channelData[sampleIdx] = voiceSum;
        }
    }
}

juce::AudioProcessorEditor* BeatFlowAudioProcessor::createEditor()
{
    return new BeatFlowAudioProcessorEditor (*this);
}

void BeatFlowAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    // Serialize matrix settings for presets saving in host files
    juce::MemoryOutputStream stream(destData, true);
    stream.writeDouble(internalBpm);
    for (int t = 0; t < 4; ++t) {
        for (int s = 0; s < 16; ++s) {
            stream.writeBool(stepMatrix[t][s]);
            stream.writeFloat(stepVelocities[t][s]);
        }
    }
}

void BeatFlowAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    juce::MemoryInputStream stream(data, static_cast<size_t>(sizeInBytes), false);
    internalBpm = stream.readDouble();
    for (int t = 0; t < 4; ++t) {
        for (int s = 0; s < 16; ++s) {
            stepMatrix[t][s] = stream.readBool();
            stepVelocities[t][s] = stream.readFloat();
        }
    }
}

// Creation entry point for host standard compile mapping
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new BeatFlowAudioProcessor();
}
