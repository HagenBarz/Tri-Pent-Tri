/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin processor.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "TriPentTriDSP.h"
#include "PresetManager.h"
#include <atomic>
#include <array>

//==============================================================================
/**
    TriPentTriAudioProcessor
    Emulates the HG-2 triple-tube harmonic processor:
    - Main path: 6U8A Pentode -> 6U8A Triode (gain stages, 0% = mute, 50% = 12 o'clock default)
    - Parallel path: Band-selectable 12AX7 Triode ("Saturation") with Alt Tube voicing
    - Calibration (Dark / Normal / Bright), Density (-100% to +100%), Air, Output
*/
class TriPentTriAudioProcessor  : public juce::AudioProcessor
{
public:
    //==============================================================================
    TriPentTriAudioProcessor();
    ~TriPentTriAudioProcessor() override;

    //==============================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

   #ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
   #endif

    using juce::AudioProcessor::processBlock;
    using juce::AudioProcessor::processBlockBypassed;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    //==============================================================================
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    //==============================================================================
    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    //==============================================================================
    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    //==============================================================================
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    //==============================================================================
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    juce::AudioProcessorValueTreeState apvts;

    // Presets & UI preferences
    TriPentTriPresets::PresetManager& getPresetManager() noexcept { return presetManager; }
    bool loadPresetByIndex (int index);
    bool saveCurrentPresetToFile (const juce::File& file);

    bool areTooltipsEnabled() const noexcept            { return tooltipsEnabled.load (std::memory_order_relaxed); }
    void setTooltipsEnabled (bool enabled) noexcept     { tooltipsEnabled.store (enabled, std::memory_order_relaxed); }
    uint32_t getUiStateRevision() const noexcept        { return uiStateRevision.load (std::memory_order_relaxed); }

    // Metering & visual feedback for Editor
    std::atomic<float> inputLevelDb  { -60.0f };
    std::atomic<float> outputLevelDb { -60.0f };
    std::atomic<float> parTriodeGlow { 0.0f };
    std::atomic<float> pentodeGlow   { 0.0f };
    std::atomic<float> mainTriodeGlow{ 0.0f };
    std::atomic<uint64_t> processBlockCounter { 0 };

private:
    //==============================================================================
    std::array<TriPentTriDSP::ChannelProcessor, 2> channelProcessors;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothPentode;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothTriode;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothSaturation;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothDensityPre;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothDensityPost;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothAir;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothOutputGain;

    // Cached raw parameter pointers (avoid string lookups on audio thread)
    std::atomic<float>* paramPentode       = nullptr;
    std::atomic<float>* paramTriode        = nullptr;
    std::atomic<float>* paramSaturation    = nullptr;
    std::atomic<float>* paramSatIn         = nullptr;
    std::atomic<float>* paramHarmonicsBand = nullptr;
    std::atomic<float>* paramAltTube       = nullptr;
    std::atomic<float>* paramCalibration   = nullptr;
    std::atomic<float>* paramDensity       = nullptr;
    std::atomic<float>* paramAir           = nullptr;
    std::atomic<float>* paramAirIn         = nullptr;
    std::atomic<float>* paramOutputGain    = nullptr;

    double currentSampleRate = 44100.0;

    TriPentTriPresets::PresetManager presetManager;
    std::atomic<bool>     tooltipsEnabled { true };
    std::atomic<uint32_t> uiStateRevision { 0 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TriPentTriAudioProcessor)
};
