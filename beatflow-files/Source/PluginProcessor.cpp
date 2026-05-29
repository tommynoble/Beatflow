/**
 * @file PluginProcessor.cpp
 * @brief Dynamic code representation hosting the user's active patterns directly as C++ defaults.
 */

#include "PluginProcessor.h"
#include "PluginEditor.h"

BeatFlowAudioProcessor::BeatFlowAudioProcessor()
    : AudioProcessor (BusesProperties()
                      .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                      .withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
    // Auto-embedded default BPM
    internalBpm = 82.0;

    // Zero matrices out by default
    for (int t = 0; t < 4; ++t) {
        for (int s = 0; s < 32; ++s) {
            stepMatrix[t][s] = false;
            stepVelocities[t][s] = 0.0f;
        }
    }

    // Embed current designed pattern setup from Beatflow Web Canvas:
    stepMatrix[0][0] = true;
    stepVelocities[0][0] = 0.900f;
    stepMatrix[0][10] = true;
    stepVelocities[0][10] = 0.900f;
    stepMatrix[0][16] = true;
    stepVelocities[0][16] = 0.900f;
    stepMatrix[0][26] = true;
    stepVelocities[0][26] = 0.900f;
    stepMatrix[1][4] = true;
    stepVelocities[1][4] = 0.750f;
    stepMatrix[1][12] = true;
    stepVelocities[1][12] = 0.750f;
    stepMatrix[1][14] = true;
    stepVelocities[1][14] = 0.750f;
    stepMatrix[1][20] = true;
    stepVelocities[1][20] = 0.750f;
    stepMatrix[1][28] = true;
    stepVelocities[1][28] = 0.750f;
    stepMatrix[1][30] = true;
    stepVelocities[1][30] = 0.750f;
    stepMatrix[2][0] = true;
    stepVelocities[2][0] = 0.600f;
    stepMatrix[2][2] = true;
    stepVelocities[2][2] = 0.600f;
    stepMatrix[2][3] = true;
    stepVelocities[2][3] = 0.600f;
    stepMatrix[2][5] = true;
    stepVelocities[2][5] = 0.600f;
    stepMatrix[2][6] = true;
    stepVelocities[2][6] = 0.600f;
    stepMatrix[2][8] = true;
    stepVelocities[2][8] = 0.600f;
    stepMatrix[2][10] = true;
    stepVelocities[2][10] = 0.600f;
    stepMatrix[2][11] = true;
    stepVelocities[2][11] = 0.600f;
    stepMatrix[2][13] = true;
    stepVelocities[2][13] = 0.600f;
    stepMatrix[2][14] = true;
    stepVelocities[2][14] = 0.600f;
    stepMatrix[2][16] = true;
    stepVelocities[2][16] = 0.600f;
    stepMatrix[2][18] = true;
    stepVelocities[2][18] = 0.600f;
    stepMatrix[2][19] = true;
    stepVelocities[2][19] = 0.600f;
    stepMatrix[2][21] = true;
    stepVelocities[2][21] = 0.600f;
    stepMatrix[2][22] = true;
    stepVelocities[2][22] = 0.600f;
    stepMatrix[2][24] = true;
    stepVelocities[2][24] = 0.600f;
    stepMatrix[2][26] = true;
    stepVelocities[2][26] = 0.600f;
    stepMatrix[2][27] = true;
    stepVelocities[2][27] = 0.600f;
    stepMatrix[2][29] = true;
    stepVelocities[2][29] = 0.600f;
    stepMatrix[2][30] = true;
    stepVelocities[2][30] = 0.600f;
    stepMatrix[3][1] = true;
    stepVelocities[3][1] = 0.600f;
    stepMatrix[3][7] = true;
    stepVelocities[3][7] = 0.600f;
    stepMatrix[3][12] = true;
    stepVelocities[3][12] = 0.600f;
    stepMatrix[3][17] = true;
    stepVelocities[3][17] = 0.600f;
    stepMatrix[3][23] = true;
    stepVelocities[3][23] = 0.600f;
    stepMatrix[3][28] = true;
    stepVelocities[3][28] = 0.600f;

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

    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear (i, 0, buffer.getNumSamples());

    const int numSamples = buffer.getNumSamples();
    const double currentSampleRate = getSampleRate();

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

    double secondsPerBeat = 60.0 / hostBpm;
    double secondsPerSixteenth = secondsPerBeat / 4.0;
    samplesPerSixteenth = secondsPerSixteenth * currentSampleRate;

    for (int sampleIdx = 0; sampleIdx < numSamples; ++sampleIdx)
    {
        if (isPlaying)
        {
            int sixteenthStep = 0;

            if (hostIsPlaying) {
                double ppqSixteenths = ppqPosition * 4.0;
                sixteenthStep = static_cast<int>(std::floor(ppqSixteenths)) % 32;
            } else {
                sixteenthStep = static_cast<int>(std::floor(currentSamplePosition / samplesPerSixteenth)) % 32;
            }

            activeStep = sixteenthStep;

            if (sixteenthStep != lastTriggeredSixteenth)
            {
                lastTriggeredSixteenth = sixteenthStep;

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

        float voiceSum = 0.0f;
        voiceSum += kickVoice.processSample();
        voiceSum += snareVoice.processSample();
        voiceSum += hihatVoice.processSample();
        voiceSum += percVoice.processSample();
        voiceSum *= masterVolume;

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
    juce::MemoryOutputStream stream(destData, true);
    stream.writeDouble(internalBpm);
    for (int t = 0; t < 4; ++t) {
        for (int s = 0; s < 32; ++s) {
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
        for (int s = 0; s < 32; ++s) {
            stepMatrix[t][s] = stream.readBool();
            stepVelocities[t][s] = stream.readFloat();
        }
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new BeatFlowAudioProcessor();
}
