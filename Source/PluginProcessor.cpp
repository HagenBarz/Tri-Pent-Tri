/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin processor.

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout TriPentTriAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    auto percentFormat = [](float value, int) { return juce::String (juce::roundToInt (value)) + " %"; };
    auto signedPercentFormat = [](float value, int)
    {
        const int v = juce::roundToInt (value);
        return (v > 0 ? "+" : "") + juce::String (v) + " %";
    };

    // Main Tube Stages (6U8A Pentode -> 6U8A Triode)
    // 0% = Nullstellung (-90dB/mute), 50% = 12 o'clock (0 dB default), 100% = +6 dB
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "pentode", 1 }, "Pentode",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 50.0f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction (percentFormat)));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "triode", 1 }, "Triode",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 50.0f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction (percentFormat)));

    // Parallel 12AX7 Triode Saturation Section
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "saturation", 1 }, "Saturation",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction (percentFormat)));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "satIn", 1 }, "Saturation In", true));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "harmonicsBand", 1 }, "Harmonics Band",
        juce::StringArray { "Low", "Flat", "High" }, 1));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "altTube", 1 }, "Alt Tube", false));

    // Calibration & Density (-100% to +100%)
    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "calibration", 1 }, "Calibration",
        juce::StringArray { "Dark", "Normal", "Bright" }, 1));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "density", 1 }, "Density",
        juce::NormalisableRange<float> (-100.0f, 100.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction (signedPercentFormat)));

    // Air Section (passive 1st-order shelf: 0% = +0.7 dB @ 1.4 kHz .. 100% = +4.5 dB @ 9.4 kHz)
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "air", 1 }, "Air",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction (percentFormat)));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "airIn", 1 }, "Air In", false));

    // Output Level (0% = -90 dB, 50% = 0 dB, 100% = +6 dB)
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "outputGain", 1 }, "Level",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 50.0f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction (percentFormat)));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "meterMode", 1 }, "Meter Mode",
        juce::StringArray { "Input", "Output" }, 1));

    return { params.begin(), params.end() };
}

//==============================================================================
TriPentTriAudioProcessor::TriPentTriAudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
     : AudioProcessor (BusesProperties()
                     #if ! JucePlugin_IsMidiEffect
                      #if ! JucePlugin_IsSynth
                       .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                      #endif
                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
                     #endif
                       ),
       apvts (*this, nullptr, "PARAMETERS", createParameterLayout())
#endif
{
    paramPentode       = apvts.getRawParameterValue ("pentode");
    paramTriode        = apvts.getRawParameterValue ("triode");
    paramSaturation    = apvts.getRawParameterValue ("saturation");
    paramSatIn         = apvts.getRawParameterValue ("satIn");
    paramHarmonicsBand = apvts.getRawParameterValue ("harmonicsBand");
    paramAltTube       = apvts.getRawParameterValue ("altTube");
    paramCalibration   = apvts.getRawParameterValue ("calibration");
    paramDensity       = apvts.getRawParameterValue ("density");
    paramAir           = apvts.getRawParameterValue ("air");
    paramAirIn         = apvts.getRawParameterValue ("airIn");
    paramOutputGain    = apvts.getRawParameterValue ("outputGain");

    presetManager.initialize();
}

TriPentTriAudioProcessor::~TriPentTriAudioProcessor()
{
}

//==============================================================================
const juce::String TriPentTriAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool TriPentTriAudioProcessor::acceptsMidi() const
{
   #if JucePlugin_WantsMidiInput
    return true;
   #else
    return false;
   #endif
}

bool TriPentTriAudioProcessor::producesMidi() const
{
   #if JucePlugin_ProducesMidiOutput
    return true;
   #else
    return false;
   #endif
}

bool TriPentTriAudioProcessor::isMidiEffect() const
{
   #if JucePlugin_IsMidiEffect
    return true;
   #else
    return false;
   #endif
}

double TriPentTriAudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int TriPentTriAudioProcessor::getNumPrograms()
{
    return std::max (1, presetManager.getNumPresets());
}

int TriPentTriAudioProcessor::getCurrentProgram()
{
    return std::max (0, presetManager.getCurrentPresetIndex());
}

void TriPentTriAudioProcessor::setCurrentProgram (int index)
{
    loadPresetByIndex (index);
}

const juce::String TriPentTriAudioProcessor::getProgramName (int index)
{
    return presetManager.getPresetDisplayPath (index);
}

void TriPentTriAudioProcessor::changeProgramName (int index, const juce::String& newName)
{
    juce::ignoreUnused (index, newName);
}

bool TriPentTriAudioProcessor::loadPresetByIndex (int index)
{
    if (! presetManager.loadPresetByIndex (apvts, index))
        return false;

    uiStateRevision.fetch_add (1u, std::memory_order_relaxed);
    return true;
}

bool TriPentTriAudioProcessor::saveCurrentPresetToFile (const juce::File& file)
{
    if (! presetManager.savePresetToFile (apvts, file))
        return false;

    uiStateRevision.fetch_add (1u, std::memory_order_relaxed);
    return true;
}

//==============================================================================
void TriPentTriAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    juce::ignoreUnused (samplesPerBlock);
    currentSampleRate = sampleRate;

    for (auto& ch : channelProcessors)
        ch.prepare (sampleRate);

    setLatencySamples (TriPentTriDSP::ChannelProcessor::getLatencySamples());

    const double smoothTime = 0.02;
    smoothPentode.reset     (sampleRate, smoothTime);
    smoothTriode.reset      (sampleRate, smoothTime);
    smoothSaturation.reset  (sampleRate, smoothTime);
    smoothDensityPre.reset  (sampleRate, smoothTime);
    smoothDensityPost.reset (sampleRate, smoothTime);
    smoothAir.reset         (sampleRate, smoothTime);
    smoothOutputGain.reset  (sampleRate, smoothTime);

    // Initialize smoothers & filters directly to current parameter state (prevents initial ramp/click)
    const float pentodeKnob  = paramPentode->load (std::memory_order_relaxed) * 0.01f;
    const float triodeKnob   = paramTriode->load (std::memory_order_relaxed) * 0.01f;
    const float satPct       = paramSaturation->load (std::memory_order_relaxed) * 0.01f;
    const int   harmBand     = static_cast<int> (paramHarmonicsBand->load (std::memory_order_relaxed));
    const bool  altTube      = paramAltTube->load (std::memory_order_relaxed) > 0.5f;
    const int   calMode      = static_cast<int> (paramCalibration->load (std::memory_order_relaxed));
    const float densityNorm  = paramDensity->load (std::memory_order_relaxed) * 0.01f; // -1.0 .. +1.0
    const float airPct       = paramAir->load (std::memory_order_relaxed) * 0.01f;
    const bool  airEnabled   = paramAirIn->load (std::memory_order_relaxed) > 0.5f;
    const float outLevelKnob = paramOutputGain->load (std::memory_order_relaxed) * 0.01f;

    float densityPre = 1.0f, densityPost = 1.0f;
    TriPentTriDSP::ChannelProcessor::computeDensityGains (densityNorm, densityPre, densityPost);

    smoothPentode.setCurrentAndTargetValue     (pentodeKnob);
    smoothTriode.setCurrentAndTargetValue      (triodeKnob);
    smoothSaturation.setCurrentAndTargetValue  (satPct);
    smoothDensityPre.setCurrentAndTargetValue  (densityPre);
    smoothDensityPost.setCurrentAndTargetValue (densityPost);
    smoothAir.setCurrentAndTargetValue         (airPct);
    smoothOutputGain.setCurrentAndTargetValue  (TriPentTriDSP::ChannelProcessor::mapPercentToGain (outLevelKnob, false));

    for (auto& ch : channelProcessors)
        ch.updateFilters (calMode, harmBand, airPct, airEnabled, altTube);
}

void TriPentTriAudioProcessor::releaseResources()
{
    for (auto& ch : channelProcessors)
        ch.reset();
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool TriPentTriAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
  #if JucePlugin_IsMidiEffect
    juce::ignoreUnused (layouts);
    return true;
  #else
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

   #if ! JucePlugin_IsSynth
    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;
   #endif

    return true;
  #endif
}
#endif

void TriPentTriAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused (midiMessages);
    juce::ScopedNoDenormals noDenormals;

    processBlockCounter.fetch_add (1, std::memory_order_relaxed);

    const auto totalNumInputChannels  = getTotalNumInputChannels();
    const auto totalNumOutputChannels = getTotalNumOutputChannels();
    const int numSamples = buffer.getNumSamples();

    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear (i, 0, numSamples);

    if (numSamples <= 0)
        return;

    // Fetch current parameter values via cached atomic pointers (O(1), lock-free)
    const float pentodeKnob  = paramPentode->load (std::memory_order_relaxed) * 0.01f;
    const float triodeKnob   = paramTriode->load (std::memory_order_relaxed) * 0.01f;
    const float satPct       = paramSaturation->load (std::memory_order_relaxed) * 0.01f;
    const bool  satEnabled   = paramSatIn->load (std::memory_order_relaxed) > 0.5f;
    const int   harmBand     = static_cast<int> (paramHarmonicsBand->load (std::memory_order_relaxed));
    const bool  altTube      = paramAltTube->load (std::memory_order_relaxed) > 0.5f;
    const int   calMode      = static_cast<int> (paramCalibration->load (std::memory_order_relaxed));
    const float densityNorm  = paramDensity->load (std::memory_order_relaxed) * 0.01f; // -1.0 .. +1.0
    const float airPct       = paramAir->load (std::memory_order_relaxed) * 0.01f;
    const bool  airEnabled   = paramAirIn->load (std::memory_order_relaxed) > 0.5f;
    const float outLevelKnob = paramOutputGain->load (std::memory_order_relaxed) * 0.01f;

    // Density (-100% to +100%): HG-2 linear drive ramp (~0.12x..1.91x) with partial post-compensation
    float densityPre = 1.0f, densityPost = 1.0f;
    TriPentTriDSP::ChannelProcessor::computeDensityGains (densityNorm, densityPre, densityPost);
    smoothDensityPre.setTargetValue  (densityPre);
    smoothDensityPost.setTargetValue (densityPost);

    smoothPentode.setTargetValue    (pentodeKnob);
    smoothTriode.setTargetValue     (triodeKnob);
    smoothSaturation.setTargetValue (satPct);
    smoothAir.setTargetValue        (airPct);
    smoothOutputGain.setTargetValue (TriPentTriDSP::ChannelProcessor::mapPercentToGain (outLevelKnob, false));

    const int numChannels = juce::jmin (totalNumInputChannels, 2);
    const bool airSmoothing = smoothAir.isSmoothing();
    if (! airSmoothing)
    {
        for (int ch = 0; ch < numChannels; ++ch)
            channelProcessors[static_cast<size_t> (ch)].updateFilters (calMode, harmBand, airPct, airEnabled, altTube);
    }

    float inPeak     = 0.0f;
    float outPeak    = 0.0f;
    float maxParAct  = 0.0f;
    float maxPentAct = 0.0f;
    float maxTriAct  = 0.0f;

    float* chPtr0 = (numChannels > 0) ? buffer.getWritePointer (0) : nullptr;
    float* chPtr1 = (numChannels > 1) ? buffer.getWritePointer (1) : nullptr;

    const bool anySmoothing = smoothDensityPre.isSmoothing()
                           || smoothDensityPost.isSmoothing()
                           || smoothPentode.isSmoothing()
                           || smoothTriode.isSmoothing()
                           || smoothSaturation.isSmoothing()
                           || airSmoothing
                           || smoothOutputGain.isSmoothing();

    if (! anySmoothing)
    {
        // Steady-state fast path: compute tube StageCoeffs ONCE per block and share across L & R
        TriPentTriDSP::ChannelProcessor::ProcessParams blockParams;
        blockParams.densityPreGain    = smoothDensityPre.getCurrentValue();
        blockParams.densityPostGain   = smoothDensityPost.getCurrentValue();
        blockParams.pentodeKnob       = smoothPentode.getCurrentValue();
        blockParams.triodeKnob        = smoothTriode.getCurrentValue();
        blockParams.saturationAmount  = smoothSaturation.getCurrentValue();
        blockParams.saturationEnabled = satEnabled;
        blockParams.harmonicsBand     = harmBand;
        blockParams.altTube           = altTube;
        blockParams.airEnabled        = airEnabled;
        blockParams.airAmount         = smoothAir.getCurrentValue();
        blockParams.outputGainLin     = smoothOutputGain.getCurrentValue();

        const auto sc = TriPentTriDSP::ChannelProcessor::computeStageCoeffs (blockParams);

        // Channel-contiguous block processing keeps each channel's FIR delay lines & filters hot in L1
        if (chPtr0 != nullptr)
            channelProcessors[0].processBlockWithCoeffs (chPtr0, numSamples, sc,
                                                         inPeak, outPeak, maxParAct, maxPentAct, maxTriAct);
        if (chPtr1 != nullptr)
            channelProcessors[1].processBlockWithCoeffs (chPtr1, numSamples, sc,
                                                         inPeak, outPeak, maxParAct, maxPentAct, maxTriAct);
    }
    else
    {
        // Smoothing path: update smoothers per sample, compute StageCoeffs once per sample for L & R
        for (int s = 0; s < numSamples; ++s)
        {
            TriPentTriDSP::ChannelProcessor::ProcessParams stepParams;
            stepParams.densityPreGain    = smoothDensityPre.getNextValue();
            stepParams.densityPostGain   = smoothDensityPost.getNextValue();
            stepParams.pentodeKnob       = smoothPentode.getNextValue();
            stepParams.triodeKnob        = smoothTriode.getNextValue();
            stepParams.saturationAmount  = smoothSaturation.getNextValue();
            stepParams.saturationEnabled = satEnabled;
            stepParams.harmonicsBand     = harmBand;
            stepParams.altTube           = altTube;
            stepParams.airEnabled        = airEnabled;
            stepParams.airAmount         = smoothAir.getNextValue();
            stepParams.outputGainLin     = smoothOutputGain.getNextValue();

            if (airSmoothing && (s & 15) == 0)
            {
                for (int ch = 0; ch < numChannels; ++ch)
                    channelProcessors[static_cast<size_t> (ch)].updateFilters (calMode, harmBand, stepParams.airAmount, airEnabled, altTube);
            }

            const auto sc = TriPentTriDSP::ChannelProcessor::computeStageCoeffs (stepParams);

            if (chPtr0 != nullptr)
            {
                const float inL = chPtr0[s];
                inPeak = juce::jmax (inPeak, std::abs (inL));

                float parA = 0.0f, pentA = 0.0f, triA = 0.0f;
                const float outL = channelProcessors[0].processSampleWithCoeffs (inL, sc, parA, pentA, triA);
                chPtr0[s] = outL;

                outPeak    = juce::jmax (outPeak, std::abs (outL));
                maxParAct  = juce::jmax (maxParAct,  parA);
                maxPentAct = juce::jmax (maxPentAct, pentA);
                maxTriAct  = juce::jmax (maxTriAct,  triA);
            }

            if (chPtr1 != nullptr)
            {
                const float inR = chPtr1[s];
                inPeak = juce::jmax (inPeak, std::abs (inR));

                float parB = 0.0f, pentB = 0.0f, triB = 0.0f;
                const float outR = channelProcessors[1].processSampleWithCoeffs (inR, sc, parB, pentB, triB);
                chPtr1[s] = outR;

                outPeak    = juce::jmax (outPeak, std::abs (outR));
                maxParAct  = juce::jmax (maxParAct,  parB);
                maxPentAct = juce::jmax (maxPentAct, pentB);
                maxTriAct  = juce::jmax (maxTriAct,  triB);
            }
        }
    }

    inputLevelDb.store  (juce::Decibels::gainToDecibels (inPeak,  -60.0f), std::memory_order_relaxed);
    outputLevelDb.store (juce::Decibels::gainToDecibels (outPeak, -60.0f), std::memory_order_relaxed);

    // Block-size & sample-rate independent exponential smoothing (~30 ms time constant) for UI tubes
    const float glowAlpha = 1.0f - std::exp (-static_cast<float> (numSamples)
                                             / static_cast<float> (juce::jmax (1.0, currentSampleRate) * 0.030));
    const float prevPar  = parTriodeGlow.load  (std::memory_order_relaxed);
    const float prevPent = pentodeGlow.load    (std::memory_order_relaxed);
    const float prevTri  = mainTriodeGlow.load (std::memory_order_relaxed);

    const float targetPar  = satEnabled ? juce::jlimit (0.0f, 1.0f, 0.15f + 0.30f * satPct + maxParAct * 28.0f) : 0.05f;
    const float targetPent = (pentodeKnob > 0.001f) ? juce::jlimit (0.0f, 1.0f, 0.15f + 0.35f * pentodeKnob + maxPentAct * 0.9f) : 0.05f;
    const float targetTri  = (triodeKnob > 0.001f)  ? juce::jlimit (0.0f, 1.0f, 0.15f + 0.35f * triodeKnob  + maxTriAct  * 0.9f) : 0.05f;

    parTriodeGlow.store  (prevPar  + glowAlpha * (targetPar  - prevPar),  std::memory_order_relaxed);
    pentodeGlow.store    (prevPent + glowAlpha * (targetPent - prevPent), std::memory_order_relaxed);
    mainTriodeGlow.store (prevTri  + glowAlpha * (targetTri  - prevTri),  std::memory_order_relaxed);
}

void TriPentTriAudioProcessor::processBlockBypassed (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    inputLevelDb.store   (-60.0f, std::memory_order_relaxed);
    outputLevelDb.store  (-60.0f, std::memory_order_relaxed);
    parTriodeGlow.store  (0.0f,   std::memory_order_relaxed);
    pentodeGlow.store    (0.0f,   std::memory_order_relaxed);
    mainTriodeGlow.store (0.0f,   std::memory_order_relaxed);

    juce::AudioProcessor::processBlockBypassed (buffer, midiMessages);
}

//==============================================================================
bool TriPentTriAudioProcessor::hasEditor() const
{
    return true;
}

juce::AudioProcessorEditor* TriPentTriAudioProcessor::createEditor()
{
    return new TriPentTriAudioProcessorEditor (*this);
}

//==============================================================================
void TriPentTriAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    if (auto xml = state.createXml())
    {
        xml->setAttribute ("tooltipsEnabled", areTooltipsEnabled() ? 1 : 0);
        xml->setAttribute ("presetRelativePath", presetManager.getCurrentPresetRelativePath());
        xml->setAttribute ("presetIndex", presetManager.getCurrentPresetIndex());
        copyXmlToBinary (*xml, destData);
    }
}

void TriPentTriAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));

    if (xmlState != nullptr && xmlState->hasTagName (apvts.state.getType()))
    {
        setTooltipsEnabled (xmlState->getBoolAttribute ("tooltipsEnabled", true));
        const auto relPath = xmlState->getStringAttribute ("presetRelativePath", "");
        const int fallbackIdx = xmlState->getIntAttribute ("presetIndex", 0);
        if (relPath.isNotEmpty() || xmlState->hasAttribute ("presetIndex"))
            presetManager.setCurrentPresetByRelativePath (relPath, fallbackIdx);

        apvts.replaceState (juce::ValueTree::fromXml (*xmlState));
        uiStateRevision.fetch_add (1u, std::memory_order_relaxed);
    }
}

//==============================================================================
// This creates new instances of the plugin..
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new TriPentTriAudioProcessor();
}
