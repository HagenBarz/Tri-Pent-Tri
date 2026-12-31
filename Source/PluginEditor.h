/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin editor.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

//==============================================================================
/** Custom LookAndFeel for the HG-2 inspired rack unit aesthetic */
class TriPentTriLookAndFeel : public juce::LookAndFeel_V4
{
public:
    TriPentTriLookAndFeel();

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPosProportional, float rotaryStartAngle,
                           float rotaryEndAngle, juce::Slider& slider) override;

    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& button,
                           bool shouldDrawButtonAsHighlighted,
                           bool shouldDrawButtonAsDown) override;

    void drawButtonBackground (juce::Graphics& g, juce::Button& button,
                               const juce::Colour& backgroundColour,
                               bool shouldDrawButtonAsHighlighted,
                               bool shouldDrawButtonAsDown) override;

    void drawButtonText (juce::Graphics& g, juce::TextButton& button,
                         bool shouldDrawButtonAsHighlighted,
                         bool shouldDrawButtonAsDown) override;

    juce::Font getTextButtonFont (juce::TextButton& button, int buttonHeight) override;

    juce::Label* createSliderTextBox (juce::Slider& slider) override;
};

//==============================================================================
/** Compact machined preset dropdown button for the header bar */
class PresetSelectorButton : public juce::Button
{
public:
    PresetSelectorButton() : juce::Button ("PresetSelector")
    {
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
    }

    void paintButton (juce::Graphics& g, bool shouldDrawButtonAsHighlighted,
                      bool shouldDrawButtonAsDown) override;
};

//==============================================================================
/** Rotary Slider whose editable value readout appears only on hover, drag, or text edit */
class OnDemandValueSlider : public juce::Slider
{
public:
    OnDemandValueSlider() = default;
    ~OnDemandValueSlider() override;

    void lookAndFeelChanged() override;
    void childrenChanged() override;
    void mouseEnter (const juce::MouseEvent& e) override;
    void mouseExit  (const juce::MouseEvent& e) override;
    void startedDragging() override;
    void stoppedDragging() override;

private:
    void bindValueBox();
    void updateTextBoxVisibility();

    juce::Component::SafePointer<juce::Label> cachedValueBox;
    bool hovered  = false;
    bool dragging = false;
    bool editing  = false;
};

//==============================================================================
/** 3-Position Hardware Toggle Switch (for Calibration & Harmonics Band) */
class ThreeWaySwitch : public juce::Component,
                       public juce::SettableTooltipClient
{
public:
    ThreeWaySwitch (juce::AudioProcessorValueTreeState& state,
                    const juce::String& paramID,
                    juce::StringArray labels);

    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent& e) override;

private:
    juce::ParameterAttachment attachment;
    juce::StringArray optionLabels;
    int currentIndex = 1;
};

//==============================================================================
/** Backlit Analog VU Meter (landscape) + 3 Vacuum Tubes Display */
class VUMeterAndTubesComponent : public juce::Component,
                                 public juce::SettableTooltipClient
{
public:
    VUMeterAndTubesComponent() = default;

    void updateReadings (float vuDb, float parGlow, float pentGlow, float triGlow);
    void paint (juce::Graphics& g) override;

private:
    void drawTube (juce::Graphics& g, juce::Rectangle<float> area,
                   const juce::String& name, float glow, juce::Colour glowColour);

    float displayedDb = -60.0f;
    float tube1Glow = 0.0f;
    float tube2Glow = 0.0f;
    float tube3Glow = 0.0f;

    float lastPaintedDb    = -999.0f;
    float lastPaintedGlow1 = -1.0f;
    float lastPaintedGlow2 = -1.0f;
    float lastPaintedGlow3 = -1.0f;
};

//==============================================================================
/**
    TriPentTriAudioProcessorEditor
*/
class TriPentTriAudioProcessorEditor  : public juce::AudioProcessorEditor,
                                        private juce::Timer
{
public:
    static constexpr int kBaseWidth  = 920;
    static constexpr int kBaseHeight = 380;

    explicit TriPentTriAudioProcessorEditor (TriPentTriAudioProcessor&);
    ~TriPentTriAudioProcessorEditor() override;

    //==============================================================================
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct ScaledContentView : public juce::Component
    {
        explicit ScaledContentView (TriPentTriAudioProcessorEditor& ownerRef);
        void paint (juce::Graphics& g) override;
        void resized() override;

        TriPentTriAudioProcessorEditor& owner;
    };

    void timerCallback() override;
    void setupKnob (juce::Slider& slider, juce::Label& label, const juce::String& text, juce::Colour accent);

    // Preset & Tooltip helpers
    void updatePresetLabel();
    void selectPreset (int index);
    void showPresetMenu();
    void showSavePresetDialog();
    void openPresetFolder();
    void syncTooltipWindow();

    TriPentTriAudioProcessor& audioProcessor;
    TriPentTriLookAndFeel customLookAndFeel;
    ScaledContentView content;

    // Header Controls (Preset Bar + Hover ToolTips Toggle)
    juce::TextButton     prevPresetBtn { "<" };
    PresetSelectorButton presetMenuBtn;
    juce::TextButton     nextPresetBtn { ">" };
    juce::TextButton     savePresetBtn { "SAVE" };
    juce::TextButton     tooltipsBtn   { "?" };

    std::unique_ptr<juce::FileChooser>   presetFileChooser;
    std::unique_ptr<juce::TooltipWindow> tooltipWindow;

    // Knobs
    OnDemandValueSlider saturationKnob, pentodeKnob, triodeKnob, densityKnob, airKnob, outputGainKnob;
    juce::Label         saturationLabel, pentodeLabel, triodeLabel, densityLabel, airLabel, outputGainLabel;

    // Illuminated Pushbuttons
    juce::ToggleButton satInButton     { "SAT IN" };
    juce::ToggleButton altTubeButton   { "ALT TUBE" };
    juce::ToggleButton airInButton     { "AIR IN" };
    juce::ToggleButton meterModeButton { "METER: OUT" };

    // 3-Way Switches
    ThreeWaySwitch harmonicsSwitch;
    ThreeWaySwitch calibrationSwitch;

    // Center VU & Tube Window
    VUMeterAndTubesComponent meterAndTubes;

    // Heartbeat tracking so VU meter drops back to rest when host bypasses by stopping processBlock
    std::atomic<float>* paramMeterMode = nullptr;
    int lastMeterMode = -1;
    uint32_t lastUiStateRevision = 0;
    uint64_t lastProcessBlockCount = 0;
    int idleTimerTicks = 0;

    // APVTS Attachments
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    std::unique_ptr<SliderAttachment> saturationAttachment;
    std::unique_ptr<SliderAttachment> pentodeAttachment;
    std::unique_ptr<SliderAttachment> triodeAttachment;
    std::unique_ptr<SliderAttachment> densityAttachment;
    std::unique_ptr<SliderAttachment> airAttachment;
    std::unique_ptr<SliderAttachment> outputGainAttachment;

    std::unique_ptr<ButtonAttachment> satInAttachment;
    std::unique_ptr<ButtonAttachment> altTubeAttachment;
    std::unique_ptr<ButtonAttachment> airInAttachment;
    std::unique_ptr<ButtonAttachment> meterModeAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TriPentTriAudioProcessorEditor)
};
