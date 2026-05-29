#pragma once
#include "cloud/CloudSyncService.h"
#include "engine/ProbabilityEngine.h"
#include "engine/SamplerNode.h"
#include "engine/SequencerClock.h"
#include "engine/StepMatrix.h"
#include "export/ExportService.h"
#include "ipc/IPCBridge.h"
#include <JuceHeader.h>

//==============================================================================
/**
 * PluginProcessor — the Audio Thread owner.
 *
 * Threading rules (enforced via jassert in DEBUG builds):
 *   - processBlock() runs on the Audio Thread. NO heap alloc, NO mutex, NO
 *     MessageManager calls allowed inside.
 *   - UI state changes arrive via IPCBridge (lock-free SPSC queue) and are
 *     consumed at the top of processBlock().
 *   - Any heavy work (plugin scan, cloud fetch, export) is delegated to
 *     background juce::Thread subclasses.
 */
class BonesAudioProcessor : public juce::AudioProcessor {
public:
  BonesAudioProcessor();
  ~BonesAudioProcessor() override;

  //==========================================================================
  // AudioProcessor interface
  void prepareToPlay(double sampleRate, int samplesPerBlock) override;
  void releaseResources() override;
  void processBlock(juce::AudioBuffer<float> &, juce::MidiBuffer &) override;

  juce::AudioProcessorEditor *createEditor() override;
  bool hasEditor() const override { return true; }

  const juce::String getName() const override { return "Bones"; }
  bool acceptsMidi() const override { return true; }
  bool producesMidi() const override { return true; }
  bool isMidiEffect() const override { return false; }
  double getTailLengthSeconds() const override { return 0.0; }

  int getNumPrograms() override { return 1; }
  int getCurrentProgram() override { return 0; }
  void setCurrentProgram(int) override {}
  const juce::String getProgramName(int) override { return "Default"; }
  void changeProgramName(int, const juce::String &) override {}

  void getStateInformation(juce::MemoryBlock &) override;
  void setStateInformation(const void *, int) override;

  //==========================================================================
  // Sub-systems (accessed by Editor via reference)
  IPCBridge &getIPCBridge() { return ipcBridge; }
  SequencerClock &getSequencerClock() { return clock; }
  StepMatrix &getStepMatrix() { return stepMatrix; }
  ProbabilityEngine &getProbabilityEngine() { return probEngine; }
  ExportService &getExportService() { return exportService; }
  CloudSyncService &getCloudSyncService() { return cloudSync; }
  SamplerNode &getSampler() { return sampler; }

private:
  //==========================================================================
  // Engine components (all audio-thread-safe by construction)
  SequencerClock clock;
  StepMatrix stepMatrix;
  ProbabilityEngine probEngine;
  SamplerNode sampler;

  // IPC queue — lock-free bridge between Message Thread and Audio Thread
  IPCBridge ipcBridge;

  // Background services — run on dedicated juce::Thread subclasses
  ExportService exportService;
  CloudSyncService cloudSync;

  double currentSampleRate = 44100.0;
  int currentBlockSize = 512;

public:
  std::atomic<float> masterGain { 0.75f };

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(BonesAudioProcessor)
};
