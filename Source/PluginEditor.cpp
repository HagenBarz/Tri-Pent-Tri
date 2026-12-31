/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin editor.

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "BrandSignature.h"

//==============================================================================
TriPentTriLookAndFeel::TriPentTriLookAndFeel()
{
    setColour (juce::Slider::textBoxTextColourId, juce::Colour (0xffe8edf5));
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colour (0x66556070));
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colour (0xdc0e1116));
    setColour (juce::Label::textColourId, juce::Colour (0xffcfd6e0));

    // Machined header buttons
    setColour (juce::TextButton::buttonColourId,   juce::Colour (0xff1b1f26));
    setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xffff9e3b));
    setColour (juce::TextButton::textColourOffId,  juce::Colour (0xffc8d0dc));
    setColour (juce::TextButton::textColourOnId,   juce::Colour (0xffffc066));

    // Categorized Preset PopupMenu
    setColour (juce::PopupMenu::backgroundColourId,            juce::Colour (0xff14171c));
    setColour (juce::PopupMenu::textColourId,                  juce::Colour (0xffe2e7f0));
    setColour (juce::PopupMenu::headerTextColourId,            juce::Colour (0xff9aa4b2));
    setColour (juce::PopupMenu::highlightedBackgroundColourId, juce::Colour (0xff2b313c));
    setColour (juce::PopupMenu::highlightedTextColourId,       juce::Colour (0xffffb454));

    // Hover Tooltip Window
    setColour (juce::TooltipWindow::backgroundColourId, juce::Colour (0xf4101318));
    setColour (juce::TooltipWindow::textColourId,       juce::Colour (0xffe8edf5));
    setColour (juce::TooltipWindow::outlineColourId,    juce::Colour (0xbbe59b38));
}

void TriPentTriLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                              float sliderPos, float rotaryStartAngle,
                                              float rotaryEndAngle, juce::Slider& slider)
{
    const auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat().reduced (6.0f);
    const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto centre = bounds.getCentre();
    const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    const auto accent = slider.findColour (juce::Slider::rotarySliderFillColourId);

    // Outer scale tick marks
    const int numTicks = 21;
    for (int i = 0; i < numTicks; ++i)
    {
        const float prop = static_cast<float> (i) / static_cast<float> (numTicks - 1);
        const float tickAngle = rotaryStartAngle + prop * (rotaryEndAngle - rotaryStartAngle);
        const bool isMajor = (i % 5 == 0);
        const float r1 = radius * (isMajor ? 0.84f : 0.88f);
        const float r2 = radius * 0.98f;

        const juce::Point<float> p1 (centre.x + r1 * std::sin (tickAngle),
                                     centre.y - r1 * std::cos (tickAngle));
        const juce::Point<float> p2 (centre.x + r2 * std::sin (tickAngle),
                                     centre.y - r2 * std::cos (tickAngle));

        const bool lit = (prop <= sliderPos + 0.001f);
        g.setColour (lit ? accent.withAlpha (0.9f) : juce::Colour (0xff555d68));
        g.drawLine ({ p1, p2 }, isMajor ? 2.0f : 1.2f);
    }

    // Drop shadow
    const float knobRadius = radius * 0.74f;
    g.setColour (juce::Colours::black.withAlpha (0.65f));
    g.fillEllipse (centre.x - knobRadius + 2.0f, centre.y - knobRadius + 4.0f,
                   knobRadius * 2.0f, knobRadius * 2.0f);

    // Knurled outer ring
    juce::ColourGradient ringGrad (juce::Colour (0xff3a404a), centre.x - knobRadius, centre.y - knobRadius,
                                   juce::Colour (0xff15181d), centre.x + knobRadius, centre.y + knobRadius, false);
    g.setGradientFill (ringGrad);
    g.fillEllipse (centre.x - knobRadius, centre.y - knobRadius, knobRadius * 2.0f, knobRadius * 2.0f);

    g.setColour (juce::Colour (0xff555e6b));
    g.drawEllipse (centre.x - knobRadius, centre.y - knobRadius, knobRadius * 2.0f, knobRadius * 2.0f, 1.2f);

    // Brushed metallic cap
    const float capRadius = knobRadius * 0.82f;
    juce::ColourGradient capGrad (juce::Colour (0xff2e343d), centre.x, centre.y - capRadius,
                                  juce::Colour (0xff181b20), centre.x, centre.y + capRadius, false);
    g.setGradientFill (capGrad);
    g.fillEllipse (centre.x - capRadius, centre.y - capRadius, capRadius * 2.0f, capRadius * 2.0f);

    g.setColour (juce::Colour (0x33ffffff));
    g.drawEllipse (centre.x - capRadius, centre.y - capRadius, capRadius * 2.0f, capRadius * 2.0f, 1.0f);

    // Pointer indicator line
    juce::Path pointer;
    const float pLen = capRadius * 0.88f;
    const float pInner = capRadius * 0.25f;
    pointer.addRoundedRectangle (-2.0f, -pLen, 4.0f, pLen - pInner, 1.5f);
    g.setColour (accent);
    g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (centre.x, centre.y));
}

void TriPentTriLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& button,
                                              bool isHighlighted, bool /*isDown*/)
{
    const auto bounds = button.getLocalBounds().toFloat().reduced (2.0f);
    const bool on = button.getToggleState();

    juce::Colour lampColour (0xffff9e3b); // Warm amber
    const auto text = button.getButtonText();
    if (text.containsIgnoreCase ("AIR"))
        lampColour = juce::Colour (0xff4cc9f0); // Cyan/blue for Air
    else if (text.containsIgnoreCase ("ALT"))
        lampColour = juce::Colour (0xffff595e); // Red/orange for Alt Tube

    // Outer bezel
    g.setColour (juce::Colour (0xff0d0f12));
    g.fillRoundedRectangle (bounds, 4.0f);

    const auto inner = bounds.reduced (2.0f);
    if (on)
    {
        juce::ColourGradient glow (lampColour.brighter (0.25f), inner.getCentreX(), inner.getCentreY(),
                                   lampColour.darker (0.45f), inner.getX(), inner.getY(), true);
        g.setGradientFill (glow);
        g.fillRoundedRectangle (inner, 3.0f);

        g.setColour (lampColour.withAlpha (0.28f));
        g.drawRoundedRectangle (bounds.expanded (1.0f), 4.5f, 2.0f);
    }
    else
    {
        juce::ColourGradient offGrad (juce::Colour (0xff2b3038), inner.getX(), inner.getY(),
                                      juce::Colour (0xff1c2026), inner.getX(), inner.getBottom(), false);
        g.setGradientFill (offGrad);
        g.fillRoundedRectangle (inner, 3.0f);
    }

    if (isHighlighted)
    {
        g.setColour (juce::Colours::white.withAlpha (0.12f));
        g.fillRoundedRectangle (inner, 3.0f);
    }

    g.setColour (on ? juce::Colour (0xff141619) : juce::Colour (0xffabb4c2));
    g.setFont (juce::FontOptions (11.5f).withStyle ("Bold"));
    g.drawFittedText (text, inner.toNearestInt(), juce::Justification::centred, 1);
}

void TriPentTriLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& button,
                                                  const juce::Colour& backgroundColour,
                                                  bool shouldDrawButtonAsHighlighted,
                                                  bool shouldDrawButtonAsDown)
{
    const auto bounds = button.getLocalBounds().toFloat().reduced (0.5f);
    const bool toggled = button.getToggleState();
    const auto onCol = button.findColour (juce::TextButton::buttonOnColourId);

    auto fill = toggled ? onCol.withAlpha (0.22f) : backgroundColour;
    if (shouldDrawButtonAsDown)
        fill = fill.darker (0.18f);
    else if (shouldDrawButtonAsHighlighted)
        fill = fill.brighter (0.14f);

    g.setColour (fill);
    g.fillRoundedRectangle (bounds, 3.5f);

    g.setColour (toggled ? onCol.withAlpha (0.85f)
                         : (shouldDrawButtonAsHighlighted ? onCol.withAlpha (0.55f)
                                                          : juce::Colour (0xff343b46)));
    g.drawRoundedRectangle (bounds, 3.5f, 1.0f);
}

void TriPentTriLookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& button,
                                            bool /*shouldDrawButtonAsHighlighted*/,
                                            bool /*shouldDrawButtonAsDown*/)
{
    const bool toggled = button.getToggleState();
    g.setFont (getTextButtonFont (button, button.getHeight()));
    g.setColour (toggled ? button.findColour (juce::TextButton::textColourOnId)
                         : button.findColour (juce::TextButton::textColourOffId));
    g.drawFittedText (button.getButtonText(), button.getLocalBounds().reduced (3, 1),
                      juce::Justification::centred, 1);
}

juce::Font TriPentTriLookAndFeel::getTextButtonFont (juce::TextButton& button, int /*buttonHeight*/)
{
    const float sz = static_cast<float> (button.getProperties().getWithDefault ("fontSize", 10.8f));
    return juce::Font (juce::FontOptions (sz).withStyle ("Bold"));
}

juce::Label* TriPentTriLookAndFeel::createSliderTextBox (juce::Slider& slider)
{
    auto* l = juce::LookAndFeel_V4::createSliderTextBox (slider);
    const auto accent = slider.findColour (juce::Slider::rotarySliderFillColourId);

    l->setFont (juce::FontOptions (11.5f).withStyle ("Bold"));
    l->setMouseCursor (juce::MouseCursor::IBeamCursor);
    l->setColour (juce::Label::textWhenEditingColourId, juce::Colour (0xffffffff));
    l->setColour (juce::Label::backgroundWhenEditingColourId, juce::Colour (0xf2101318));
    l->setColour (juce::Label::outlineWhenEditingColourId, accent);
    l->setColour (juce::TextEditor::focusedOutlineColourId, accent);
    l->setColour (juce::TextEditor::highlightColourId, accent.withAlpha (0.35f));
    return l;
}

//==============================================================================
void PresetSelectorButton::paintButton (juce::Graphics& g, bool shouldDrawButtonAsHighlighted,
                                        bool shouldDrawButtonAsDown)
{
    const auto area = getLocalBounds().toFloat().reduced (0.5f);
    juce::Colour fill (0xff151920);
    if (shouldDrawButtonAsDown)
        fill = fill.brighter (0.14f);
    else if (shouldDrawButtonAsHighlighted)
        fill = fill.brighter (0.07f);

    g.setColour (fill);
    g.fillRoundedRectangle (area, 3.5f);

    const juce::Colour accent (0xffe59b38);
    g.setColour (shouldDrawButtonAsHighlighted ? accent.withAlpha (0.80f)
                                               : juce::Colour (0xff343b46));
    g.drawRoundedRectangle (area, 3.5f, 1.0f);

    auto textArea = area.withTrimmedLeft (9.0f).withTrimmedRight (20.0f);
    g.setColour (juce::Colour (0xffeaeef5));
    g.setFont (juce::FontOptions (11.6f).withStyle ("Bold"));
    g.drawFittedText (getButtonText(), textArea.toNearestInt(), juce::Justification::centredLeft, 1);

    const float cx = area.getRight() - 10.5f;
    const float cy = area.getCentreY();
    juce::Path arrow;
    arrow.startNewSubPath (cx - 3.2f, cy - 1.5f);
    arrow.lineTo (cx, cy + 2.1f);
    arrow.lineTo (cx + 3.2f, cy - 1.5f);
    g.setColour (accent);
    g.strokePath (arrow, juce::PathStrokeType (1.5f, juce::PathStrokeType::curved,
                                               juce::PathStrokeType::rounded));
}

//==============================================================================
OnDemandValueSlider::~OnDemandValueSlider()
{
    if (cachedValueBox != nullptr)
        cachedValueBox->removeMouseListener (this);
}

void OnDemandValueSlider::lookAndFeelChanged()
{
    juce::Slider::lookAndFeelChanged();
    bindValueBox();
}

void OnDemandValueSlider::childrenChanged()
{
    juce::Slider::childrenChanged();
    bindValueBox();
}

void OnDemandValueSlider::mouseEnter (const juce::MouseEvent& e)
{
    if (e.eventComponent == this)
        juce::Slider::mouseEnter (e);

    if (! hovered)
    {
        hovered = true;
        updateTextBoxVisibility();
    }
}

void OnDemandValueSlider::mouseExit (const juce::MouseEvent& e)
{
    if (e.eventComponent == this)
        juce::Slider::mouseExit (e);

    if (hovered && ! isMouseOver (true))
    {
        hovered = false;
        updateTextBoxVisibility();
    }
}

void OnDemandValueSlider::startedDragging()
{
    dragging = true;
    updateTextBoxVisibility();
}

void OnDemandValueSlider::stoppedDragging()
{
    dragging = false;
    hovered = isMouseOver (true);
    updateTextBoxVisibility();
}

void OnDemandValueSlider::bindValueBox()
{
    juce::Label* found = nullptr;
    for (int i = 0; i < getNumChildComponents(); ++i)
    {
        if (auto* lbl = dynamic_cast<juce::Label*> (getChildComponent (i)))
        {
            found = lbl;
            break;
        }
    }

    if (found == cachedValueBox.getComponent())
    {
        updateTextBoxVisibility();
        return;
    }

    if (cachedValueBox != nullptr)
        cachedValueBox->removeMouseListener (this);

    cachedValueBox = found;

    if (cachedValueBox != nullptr)
    {
        cachedValueBox->addMouseListener (this, true);
        cachedValueBox->onEditorShow = [this]
        {
            editing = true;
            updateTextBoxVisibility();
        };
        cachedValueBox->onEditorHide = [this]
        {
            editing = false;
            hovered = isMouseOver (true);
            updateTextBoxVisibility();
        };
    }

    updateTextBoxVisibility();
}

void OnDemandValueSlider::updateTextBoxVisibility()
{
    if (cachedValueBox == nullptr)
        return;

    const auto tip = getTooltip();
    if (cachedValueBox->getTooltip() != tip)
        cachedValueBox->setTooltip (tip);

    const bool shouldShow = hovered || dragging || editing || cachedValueBox->isBeingEdited();
    if (cachedValueBox->isVisible() != shouldShow)
        cachedValueBox->setVisible (shouldShow);
}

//==============================================================================
ThreeWaySwitch::ThreeWaySwitch (juce::AudioProcessorValueTreeState& state,
                                const juce::String& paramID,
                                juce::StringArray labels)
    : attachment (*state.getParameter (paramID), [this](float v)
      {
          currentIndex = juce::jlimit (0, 2, juce::roundToInt (v));
          repaint();
      }),
      optionLabels (std::move (labels))
{
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
    attachment.sendInitialUpdate();
}

void ThreeWaySwitch::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();

    const auto slotArea = b.reduced (4.0f, 16.0f);
    g.setColour (juce::Colour (0xff0e1014));
    g.fillRoundedRectangle (slotArea, 5.0f);
    g.setColour (juce::Colour (0xff343b46));
    g.drawRoundedRectangle (slotArea, 5.0f, 1.2f);

    const float segW = slotArea.getWidth() / 3.0f;
    for (int i = 0; i < 3; ++i)
    {
        const auto seg = juce::Rectangle<float> (slotArea.getX() + i * segW, slotArea.getY(),
                                                 segW, slotArea.getHeight());
        const bool selected = (i == currentIndex);

        if (selected)
        {
            juce::ColourGradient grad (juce::Colour (0xffffa94d), seg.getCentreX(), seg.getY(),
                                       juce::Colour (0xffd97706), seg.getCentreX(), seg.getBottom(), false);
            g.setGradientFill (grad);
            g.fillRoundedRectangle (seg.reduced (2.0f), 3.5f);
        }

        g.setColour (selected ? juce::Colour (0xff121417) : juce::Colour (0xff9aa3b0));
        g.setFont (juce::FontOptions (10.5f).withStyle ("Bold"));
        if (i < optionLabels.size())
            g.drawFittedText (optionLabels[i], seg.toNearestInt(), juce::Justification::centred, 1);
    }
}

void ThreeWaySwitch::mouseDown (const juce::MouseEvent& e)
{
    const auto slotArea = getLocalBounds().toFloat().reduced (4.0f, 16.0f);
    const int clicked = juce::jlimit (0, 2, static_cast<int> ((e.position.x - slotArea.getX()) / (slotArea.getWidth() / 3.0f)));
    attachment.setValueAsCompleteGesture (static_cast<float> (clicked));
}

//==============================================================================
void VUMeterAndTubesComponent::updateReadings (float vuDb, float parGlow, float pentGlow, float triGlow)
{
    const float coeff = (vuDb > displayedDb) ? 0.35f : 0.12f;
    displayedDb = displayedDb + coeff * (vuDb - displayedDb);
    if (std::abs (displayedDb - vuDb) < 0.01f)
        displayedDb = vuDb;

    tube1Glow = parGlow;
    tube2Glow = pentGlow;
    tube3Glow = triGlow;

    const bool changed = (std::abs (displayedDb - lastPaintedDb)    > 0.02f)
                      || (std::abs (tube1Glow   - lastPaintedGlow1) > 0.002f)
                      || (std::abs (tube2Glow   - lastPaintedGlow2) > 0.002f)
                      || (std::abs (tube3Glow   - lastPaintedGlow3) > 0.002f);

    if (changed)
    {
        lastPaintedDb    = displayedDb;
        lastPaintedGlow1 = tube1Glow;
        lastPaintedGlow2 = tube2Glow;
        lastPaintedGlow3 = tube3Glow;
        repaint();
    }
}

void VUMeterAndTubesComponent::drawTube (juce::Graphics& g, juce::Rectangle<float> area,
                                         const juce::String& name, float glow, juce::Colour glowColour)
{
    auto tubeRegion = area.withTrimmedBottom (18.0f).reduced (4.0f, 4.0f);
    const float glassW = juce::jmin (tubeRegion.getWidth() - 4.0f, 34.0f);
    const auto glass = tubeRegion.withSizeKeepingCentre (glassW, tubeRegion.getHeight());

    g.setColour (juce::Colour (0xff0b0d10));
    g.fillRoundedRectangle (glass, glass.getWidth() * 0.42f);

    for (float y = glass.getY() + 8.0f; y < glass.getBottom() - 8.0f; y += 5.0f)
    {
        g.setColour (juce::Colour (0xff181c22));
        g.drawHorizontalLine (static_cast<int> (y), glass.getX() + 4.0f, glass.getRight() - 4.0f);
    }

    const auto plate = glass.reduced (glass.getWidth() * 0.22f, glass.getHeight() * 0.16f);
    g.setColour (juce::Colour (0xff262b33));
    g.fillRoundedRectangle (plate, 3.0f);

    const float intensity = juce::jlimit (0.05f, 1.0f, glow);
    juce::ColourGradient radial (glowColour.withAlpha (0.85f * intensity),
                                 glass.getCentreX(), glass.getCentreY() + 4.0f,
                                 glowColour.withAlpha (0.0f),
                                 glass.getX(), glass.getY(), true);
    g.setGradientFill (radial);
    g.fillRoundedRectangle (glass.expanded (4.0f), glass.getWidth() * 0.45f);

    g.setColour (juce::Colour (0xfffff3b0).withAlpha (0.4f + 0.55f * intensity));
    g.fillEllipse (glass.getCentreX() - 3.5f, glass.getCentreY() + 2.0f, 7.0f, 7.0f);

    g.setColour (juce::Colour (0x44ffffff));
    g.drawRoundedRectangle (glass, glass.getWidth() * 0.42f, 1.2f);

    const auto labelRect = area.removeFromBottom (16.0f);
    g.setColour (juce::Colour (0xff9aa4b2));
    g.setFont (juce::FontOptions (9.8f).withStyle ("Bold"));
    g.drawFittedText (name, labelRect.toNearestInt(), juce::Justification::centred, 1);
}

void VUMeterAndTubesComponent::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();

    // Top section: Wide landscape vintage backlit VU meter (~1.95:1 ratio)
    auto meterBox = bounds.removeFromTop (114.0f).reduced (4.0f);
    g.setColour (juce::Colour (0xff0c0e12));
    g.fillRoundedRectangle (meterBox, 6.0f);

    const auto face = meterBox.reduced (5.0f);
    juce::ColourGradient faceGrad (juce::Colour (0xfff3d59b), face.getCentreX(), face.getY() + 8.0f,
                                   juce::Colour (0xffc9933b), face.getCentreX(), face.getBottom(), false);
    g.setGradientFill (faceGrad);
    g.fillRoundedRectangle (face, 4.0f);

    // Clip all scale, text, and needle drawing strictly to the meter window
    {
        juce::Graphics::ScopedSaveState state (g);
        g.reduceClipRegion (face.toNearestInt().reduced (1));

        // Wide landscape VU arc geometry
        const juce::Point<float> pivot (face.getCentreX(), face.getBottom() + face.getHeight() * 0.34f);
        const float arcRadius = juce::jmin (face.getWidth() * 0.64f, face.getHeight() * 1.05f);
        const float minAngle  = -0.72f;
        const float maxAngle  =  0.72f;

        auto vuToNorm = [](float vu) noexcept
        {
            const float clamped = juce::jlimit (-20.0f, 3.0f, vu);
            return std::pow ((clamped + 20.0f) / 23.0f, 1.35f);
        };

        const float zeroAngle = minAngle + vuToNorm (0.0f) * (maxAngle - minAngle);
        const float rArc = arcRadius * 0.84f;

        // Draw black scale arc (-20 to 0 VU) and red overload arc (0 to +3 VU)
        {
            juce::Path blackArc, redArc;
            blackArc.addCentredArc (pivot.x, pivot.y, rArc, rArc, 0.0f, minAngle, zeroAngle, true);
            redArc.addCentredArc   (pivot.x, pivot.y, rArc, rArc, 0.0f, zeroAngle, maxAngle, true);

            g.setColour (juce::Colour (0xff1f2421));
            g.strokePath (blackArc, juce::PathStrokeType (1.4f));

            g.setColour (juce::Colour (0xffb91c1c));
            g.strokePath (redArc, juce::PathStrokeType (2.2f));
        }

        struct Mark { float db; const char* text; bool red; bool major; };
        static constexpr Mark marks[] = {
            { -20.0f, "-20", false, true  },
            { -10.0f, "-10", false, true  },
            {  -7.0f, "-7",  false, false },
            {  -5.0f, "-5",  false, true  },
            {  -3.0f, "-3",  false, true  },
            {  -2.0f, nullptr, false, false },
            {  -1.0f, "-1",  false, false },
            {   0.0f, "0",   false, true  },
            {   1.0f, "+1",  true,  false },
            {   2.0f, nullptr, true, false },
            {   3.0f, "+3",  true,  true  }
        };

        g.setFont (juce::FontOptions (8.8f).withStyle ("Bold"));
        for (const auto& m : marks)
        {
            const float norm = vuToNorm (m.db);
            const float ang  = minAngle + norm * (maxAngle - minAngle);

            const float r1 = rArc;
            const float r2 = arcRadius * (m.major ? 0.96f : 0.92f);
            const float rt = arcRadius * 1.08f;

            const juce::Point<float> p1 (pivot.x + r1 * std::sin (ang), pivot.y - r1 * std::cos (ang));
            const juce::Point<float> p2 (pivot.x + r2 * std::sin (ang), pivot.y - r2 * std::cos (ang));

            g.setColour (m.red ? juce::Colour (0xffb91c1c) : juce::Colour (0xff1f2421));
            g.drawLine ({ p1, p2 }, m.major ? 1.5f : 1.1f);

            if (m.text != nullptr)
            {
                const juce::Point<float> pt (pivot.x + rt * std::sin (ang), pivot.y - rt * std::cos (ang));
                g.drawText (m.text, static_cast<int> (pt.x - 11.0f), static_cast<int> (pt.y - 6.0f),
                            22, 12, juce::Justification::centred, false);
            }
        }

        // "VU" legend centered below the scale arc
        g.setColour (juce::Colour (0xff2b261f));
        g.setFont (juce::FontOptions (11.5f).withStyle ("Bold"));
        g.drawText ("VU",
                    juce::Rectangle<int> (static_cast<int> (face.getCentreX() - 22.0f),
                                          static_cast<int> (face.getY() + face.getHeight() * 0.57f),
                                          44, 16),
                    juce::Justification::centred, false);

        // Needle
        const float vuVal = displayedDb + 6.0f;
        const float needleNorm = vuToNorm (vuVal);
        const float needleAngle = minAngle + needleNorm * (maxAngle - minAngle);

        const juce::Point<float> tip (pivot.x + (arcRadius * 0.95f) * std::sin (needleAngle),
                                      pivot.y - (arcRadius * 0.95f) * std::cos (needleAngle));
        g.setColour (juce::Colours::black.withAlpha (0.22f));
        g.drawLine (pivot.x + 1.5f, pivot.y + 1.5f, tip.x + 1.5f, tip.y + 1.5f, 1.8f);

        g.setColour (juce::Colour (0xff181818));
        g.drawLine ({ pivot, tip }, 1.6f);

        // Pivot cap at bottom center of meter window
        g.setColour (juce::Colour (0xff14171c));
        g.fillEllipse (pivot.x - 16.0f, face.getBottom() - 7.0f, 32.0f, 18.0f);
    }

    // Inner shadow & outer frame around the meter window
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.drawRoundedRectangle (face, 4.0f, 1.2f);

    g.setColour (juce::Colour (0xff3a414c));
    g.drawRoundedRectangle (meterBox, 6.0f, 1.5f);

    // Bottom section: 3 Vacuum Tubes ("Tri - Pent - Tri")
    auto tubesArea = bounds.reduced (4.0f, 2.0f);
    const float tubeW = tubesArea.getWidth() / 3.0f;
    drawTube (g, tubesArea.removeFromLeft (tubeW), "12AX7 SAT",  tube1Glow, juce::Colour (0xffff6b35));
    drawTube (g, tubesArea.removeFromLeft (tubeW), "6U8A PENT",  tube2Glow, juce::Colour (0xffff9f1c));
    drawTube (g, tubesArea,                        "6U8A TRI",   tube3Glow, juce::Colour (0xffffbf69));
}

//==============================================================================
TriPentTriAudioProcessorEditor::ScaledContentView::ScaledContentView (TriPentTriAudioProcessorEditor& ownerRef)
    : owner (ownerRef)
{
    setOpaque (true);
}

void TriPentTriAudioProcessorEditor::ScaledContentView::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();

    // Brushed Dark Anodized Aluminum Chassis (clean full-width plugin frame without rack ears)
    juce::ColourGradient chassisGrad (juce::Colour (0xff23272e), 0.0f, 0.0f,
                                      juce::Colour (0xff15181d), 0.0f, bounds.getHeight(), false);
    g.setGradientFill (chassisGrad);
    g.fillAll();

    g.setColour (juce::Colours::white.withAlpha (0.015f));
    const auto clip = g.getClipBounds();
    const int yStart = (clip.getY() / 3) * 3;
    const int yEnd   = juce::jmin (getHeight(), clip.getBottom());
    for (int y = yStart; y < yEnd; y += 3)
        g.drawHorizontalLine (y, static_cast<float> (clip.getX()), static_cast<float> (clip.getRight()));

    // Top Header Banner (Unified Haba the Jut Brand Lockup on left + Preset Bar & ToolTips toggle on right)
    const auto headerArea = bounds.reduced (12.0f, 8.0f).removeFromTop (42.0f);
    g.setColour (juce::Colour (0xff101216));
    g.fillRoundedRectangle (headerArea, 5.0f);
    g.setColour (juce::Colour (0xff313742));
    g.drawRoundedRectangle (headerArea, 5.0f, 1.0f);

    {
        haba::ui::BrandSpec brand;
        brand.titleMain   = "TRI - PENT - TRI";
        brand.companyName = "HABA THE JUT";
        brand.category    = "HARMONIC TUBE PROCESSOR";
        brand.tier        = haba::ui::BrandTier::Compact;
        brand.colours     = haba::ui::BrandColours::dark();
        haba::ui::drawBrandHeader (g, headerArea.reduced (12.0f, 0.0f).withWidth (500.0f), brand);
    }

    // Subtle hairline separator between SAVE and Hover ToolTips (?) toggle
    g.setColour (juce::Colour (0xff313742));
    g.drawVerticalLine (870, headerArea.getY() + 8.0f, headerArea.getBottom() - 8.0f);

    // Section Panels
    auto drawPanel = [&g](juce::Rectangle<float> r, const juce::String& title)
    {
        g.setColour (juce::Colour (0x440c0e12));
        g.fillRoundedRectangle (r, 6.0f);
        g.setColour (juce::Colour (0xff2f3540));
        g.drawRoundedRectangle (r, 6.0f, 1.2f);

        g.setColour (juce::Colour (0xff7f8a9a));
        g.setFont (juce::FontOptions (10.0f).withStyle ("Bold"));
        g.drawText (title, r.toNearestInt().removeFromTop (18), juce::Justification::centred, false);
    };

    const float panelY = 58.0f;
    const float panelH = bounds.getHeight() - 70.0f;

    drawPanel ({  12.0f, panelY, 204.0f, panelH }, "PARALLEL SATURATION");
    drawPanel ({ 224.0f, panelY, 472.0f, panelH }, "MAIN TUBE STAGES  (6U8A)");
    drawPanel ({ 704.0f, panelY, 204.0f, panelH }, "AIR & OUTPUT SECTION");

    g.setColour (juce::Colour (0xffb0b8c5));
    g.setFont (juce::FontOptions (10.5f).withStyle ("Bold"));
    g.drawText ("HARMONICS BAND", 22, 250, 184, 16, juce::Justification::centred);
    g.drawText ("CALIBRATION",    22, 304, 184, 16, juce::Justification::centred);
}

void TriPentTriAudioProcessorEditor::ScaledContentView::resized()
{
    //==========================================================================
    // 0. Header Bar Right: Preset Menu (< [Preset ▼] > SAVE) + Hover ToolTips (?)
    owner.prevPresetBtn.setBounds (543, 17, 24,  24);
    owner.presetMenuBtn.setBounds (571, 17, 212, 24);
    owner.nextPresetBtn.setBounds (787, 17, 24,  24);
    owner.savePresetBtn.setBounds (816, 17, 48,  24);
    owner.tooltipsBtn.setBounds   (876, 17, 24,  24);

    //==========================================================================
    // 1. Left Panel: Parallel 12AX7 Saturation + Harmonics Band + Calibration
    owner.saturationLabel.setBounds (24,  78, 180, 18);
    owner.saturationKnob.setBounds  (44,  95, 140, 120);

    owner.satInButton.setBounds     (24,  222, 86, 24);
    owner.altTubeButton.setBounds   (118, 222, 86, 24);

    owner.harmonicsSwitch.setBounds   (22, 256, 184, 52);
    owner.calibrationSwitch.setBounds (22, 310, 184, 52);

    //==========================================================================
    // 2. Center Panel: Pentode -> [Landscape VU & Tubes] -> Triode + Density
    owner.pentodeLabel.setBounds (228, 78, 124, 18);
    owner.pentodeKnob.setBounds  (228, 98, 124, 124);

    owner.densityLabel.setBounds (240, 232, 100, 16);
    owner.densityKnob.setBounds  (240, 248, 100, 105);

    owner.meterAndTubes.setBounds   (358, 80, 204, 242);
    owner.meterModeButton.setBounds (412, 326, 96, 24);

    owner.triodeLabel.setBounds (568, 78, 124, 18);
    owner.triodeKnob.setBounds  (568, 98, 124, 124);

    //==========================================================================
    // 3. Right Panel: Air + Output
    owner.airLabel.setBounds   (716, 76, 180, 18);
    owner.airKnob.setBounds    (746, 92, 120, 106);
    owner.airInButton.setBounds(761, 202, 90, 24);

    owner.outputGainLabel.setBounds (716, 236, 180, 18);
    owner.outputGainKnob.setBounds  (746, 252, 120, 106);
}

//==============================================================================
TriPentTriAudioProcessorEditor::TriPentTriAudioProcessorEditor (TriPentTriAudioProcessor& p)
    : AudioProcessorEditor (&p),
      audioProcessor (p),
      content (*this),
      harmonicsSwitch (p.apvts, "harmonicsBand", { "LOW", "FLAT", "HIGH" }),
      calibrationSwitch (p.apvts, "calibration", { "DARK", "NORM", "BRIGHT" }),
      paramMeterMode (p.apvts.getRawParameterValue ("meterMode")),
      lastUiStateRevision (p.getUiStateRevision())
{
    setLookAndFeel (&customLookAndFeel);

    content.setBounds (0, 0, kBaseWidth, kBaseHeight);
    addAndMakeVisible (content);

    // Header Controls: Preset Navigation + Save + Hover ToolTips Toggle
    prevPresetBtn.setMouseCursor (juce::MouseCursor::PointingHandCursor);
    prevPresetBtn.setTooltip ("Load previous preset");
    prevPresetBtn.onClick = [this]
    {
        const int n = audioProcessor.getPresetManager().getNumPresets();
        if (n <= 0) return;
        const int cur = audioProcessor.getPresetManager().getCurrentPresetIndex();
        selectPreset (cur > 0 ? cur - 1 : n - 1);
    };
    content.addAndMakeVisible (prevPresetBtn);

    presetMenuBtn.setTooltip ("Browse factory & user presets, open presets folder, or restore factory presets");
    presetMenuBtn.onClick = [this] { showPresetMenu(); };
    content.addAndMakeVisible (presetMenuBtn);

    nextPresetBtn.setMouseCursor (juce::MouseCursor::PointingHandCursor);
    nextPresetBtn.setTooltip ("Load next preset");
    nextPresetBtn.onClick = [this]
    {
        const int n = audioProcessor.getPresetManager().getNumPresets();
        if (n <= 0) return;
        const int cur = audioProcessor.getPresetManager().getCurrentPresetIndex();
        selectPreset ((cur + 1) % n);
    };
    content.addAndMakeVisible (nextPresetBtn);

    savePresetBtn.getProperties().set ("fontSize", 10.2f);
    savePresetBtn.setMouseCursor (juce::MouseCursor::PointingHandCursor);
    savePresetBtn.setTooltip ("Save current settings as an XML preset");
    savePresetBtn.onClick = [this] { showSavePresetDialog(); };
    content.addAndMakeVisible (savePresetBtn);

    tooltipsBtn.getProperties().set ("fontSize", 11.5f);
    tooltipsBtn.setClickingTogglesState (true);
    tooltipsBtn.setMouseCursor (juce::MouseCursor::PointingHandCursor);
    tooltipsBtn.setToggleState (audioProcessor.areTooltipsEnabled(), juce::dontSendNotification);
    tooltipsBtn.setTooltip ("Toggle hover tooltips on/off");
    tooltipsBtn.onClick = [this]
    {
        audioProcessor.setTooltipsEnabled (tooltipsBtn.getToggleState());
        syncTooltipWindow();
    };
    content.addAndMakeVisible (tooltipsBtn);

    updatePresetLabel();
    syncTooltipWindow();

    // Configure Knobs
    setupKnob (saturationKnob, saturationLabel, "SATURATION (12AX7)", juce::Colour (0xffff6b35));
    setupKnob (pentodeKnob,    pentodeLabel,    "PENTODE (6U8A)",     juce::Colour (0xffff9f1c));
    setupKnob (triodeKnob,     triodeLabel,     "TRIODE (6U8A)",      juce::Colour (0xffffbf69));
    setupKnob (densityKnob,    densityLabel,    "DENSITY",            juce::Colour (0xffe0a96d));
    setupKnob (airKnob,        airLabel,        "AIR",                juce::Colour (0xff4cc9f0));
    setupKnob (outputGainKnob, outputGainLabel, "LEVEL",              juce::Colour (0xffa3b1c6));

    // Hover ToolTips for all DSP controls
    saturationKnob.setTooltip ("Parallel 12AX7 tube saturation blend (0% = off, 100% = full parallel mix summed before the 6U8A Triode)");
    pentodeKnob.setTooltip    ("6U8A Pentode input stage drive (0% = mute, 50% = unity, 100% = heavy Class-A saturation into the Triode stage)");
    triodeKnob.setTooltip     ("6U8A Triode output stage drive & bias shift (0% = mute, 50% = unity; above 50% adds asymmetric richness & dual-rail clipping)");
    densityKnob.setTooltip    ("Global tube drive trim (-100% to +100%) with automatic level compensation; pushes all tube stages harder without losing balance");
    airKnob.setTooltip        ("Passive high-frequency Air shelf (0%..100%) with sliding corner frequency for smooth top-end sheen");
    outputGainKnob.setTooltip ("Master output level trim (0% = -90 dB, 50% = 0 dB unity, 100% = +6 dB)");

    satInButton.setTooltip     ("Engage or bypass the parallel 12AX7 saturation circuit");
    altTubeButton.setTooltip   ("Switch the parallel 12AX7 to Alt Tube voicing: higher gain, wider bandwidth, and stronger odd harmonics");
    airInButton.setTooltip     ("Engage or bypass the passive Air circuit (adds subtle presence even at 0%)");
    meterModeButton.setTooltip ("Toggle VU meter source between Input level (IN) and Output level (OUT)");

    harmonicsSwitch.setTooltip   ("Post-12AX7 harmonic band filter: LOW (sub/low-mid weight), FLAT (full range), or HIGH (upper-mid/presence harmonics)");
    calibrationSwitch.setTooltip ("Input transformer & voicing calibration: DARK (warm roll-off), NORM (classic contour), or BRIGHT (open upper sheen)");
    meterAndTubes.setTooltip     ("Analog VU meter (-20 to +3 VU) and live drive activity for the 12AX7 Saturation, 6U8A Pentode, and 6U8A Triode stages");

    // Add Buttons & Switches
    for (auto* btn : { &satInButton, &altTubeButton, &airInButton, &meterModeButton })
    {
        btn->setMouseCursor (juce::MouseCursor::PointingHandCursor);
        content.addAndMakeVisible (btn);
    }

    content.addAndMakeVisible (harmonicsSwitch);
    content.addAndMakeVisible (calibrationSwitch);
    content.addAndMakeVisible (meterAndTubes);

    // Parameter Attachments
    auto attachKnob = [this] (const juce::String& paramId, juce::Slider& slider)
    {
        auto att = std::make_unique<SliderAttachment> (audioProcessor.apvts, paramId, slider);
        if (auto* param = audioProcessor.apvts.getParameter (paramId))
            slider.setDoubleClickReturnValue (true, static_cast<double> (param->convertFrom0to1 (param->getDefaultValue())));
        return att;
    };

    saturationAttachment = attachKnob ("saturation", saturationKnob);
    pentodeAttachment    = attachKnob ("pentode",    pentodeKnob);
    triodeAttachment     = attachKnob ("triode",     triodeKnob);
    densityAttachment    = attachKnob ("density",    densityKnob);
    airAttachment        = attachKnob ("air",        airKnob);
    outputGainAttachment = attachKnob ("outputGain", outputGainKnob);

    satInAttachment     = std::make_unique<ButtonAttachment> (audioProcessor.apvts, "satIn",     satInButton);
    altTubeAttachment   = std::make_unique<ButtonAttachment> (audioProcessor.apvts, "altTube",   altTubeButton);
    airInAttachment     = std::make_unique<ButtonAttachment> (audioProcessor.apvts, "airIn",     airInButton);
    meterModeAttachment = std::make_unique<ButtonAttachment> (audioProcessor.apvts, "meterMode", meterModeButton);

    // Proportional resizing with locked 920:380 aspect ratio (75% .. 200%)
    setResizable (true, true);
    getConstrainer()->setFixedAspectRatio (static_cast<double> (kBaseWidth) / static_cast<double> (kBaseHeight));
    setResizeLimits (690, 285, 1840, 760);
    setSize (kBaseWidth, kBaseHeight);
    content.toBack();
    content.resized();

    startTimerHz (30);
}

TriPentTriAudioProcessorEditor::~TriPentTriAudioProcessorEditor()
{
    stopTimer();
    tooltipWindow.reset();
    setLookAndFeel (nullptr);
}

void TriPentTriAudioProcessorEditor::setupKnob (juce::Slider& slider, juce::Label& label,
                                                const juce::String& text, juce::Colour accent)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setColour (juce::Slider::rotarySliderFillColourId, accent);
    slider.setColour (juce::Slider::textBoxOutlineColourId, accent.withAlpha (0.50f));
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 72, 18);
    content.addAndMakeVisible (slider);

    label.setText (text, juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    label.setFont (juce::FontOptions (11.5f).withStyle ("Bold"));
    content.addAndMakeVisible (label);
}

//==============================================================================
void TriPentTriAudioProcessorEditor::updatePresetLabel()
{
    presetMenuBtn.setButtonText (audioProcessor.getPresetManager().getCurrentPresetName());
}

void TriPentTriAudioProcessorEditor::selectPreset (int index)
{
    if (audioProcessor.loadPresetByIndex (index))
    {
        lastUiStateRevision = audioProcessor.getUiStateRevision();
        updatePresetLabel();
    }
}

void TriPentTriAudioProcessorEditor::showPresetMenu()
{
    audioProcessor.getPresetManager().rescan();

    juce::PopupMenu menu;
    audioProcessor.getPresetManager().populatePopupMenu (menu, 100);

    menu.addSeparator();
    menu.addItem (1, "Save Preset As...");
    menu.addItem (2, "Open Presets Folder");
    menu.addItem (3, "Restore Factory Presets");

    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&presetMenuBtn),
                        [this] (int result)
                        {
                            if (result >= 100)
                                selectPreset (result - 100);
                            else if (result == 1)
                                showSavePresetDialog();
                            else if (result == 2)
                                openPresetFolder();
                            else if (result == 3)
                            {
                                audioProcessor.getPresetManager().restoreFactoryPresets();
                                updatePresetLabel();
                            }
                        });
}

void TriPentTriAudioProcessorEditor::showSavePresetDialog()
{
    const auto suggestedDir = audioProcessor.getPresetManager().getSuggestedSaveDirectory();
    presetFileChooser = std::make_unique<juce::FileChooser> (
        "Save Tri-Pent-Tri Preset",
        suggestedDir.getChildFile ("My Preset.xml"),
        "*.xml");

    constexpr auto chooserFlags = juce::FileBrowserComponent::saveMode
                                | juce::FileBrowserComponent::canSelectFiles
                                | juce::FileBrowserComponent::warnAboutOverwriting;

    presetFileChooser->launchAsync (chooserFlags, [this] (const juce::FileChooser& fc)
    {
        const auto file = fc.getResult();
        if (file != juce::File())
        {
            if (audioProcessor.saveCurrentPresetToFile (file))
            {
                lastUiStateRevision = audioProcessor.getUiStateRevision();
                updatePresetLabel();
            }
        }
    });
}

void TriPentTriAudioProcessorEditor::openPresetFolder()
{
    const auto dir = TriPentTriPresets::PresetManager::getPresetsRootDirectory();
    dir.createDirectory();
    dir.revealToUser();
}

void TriPentTriAudioProcessorEditor::syncTooltipWindow()
{
    const bool enabled = audioProcessor.areTooltipsEnabled();
    if (tooltipsBtn.getToggleState() != enabled)
        tooltipsBtn.setToggleState (enabled, juce::dontSendNotification);

    if (enabled && tooltipWindow == nullptr)
        tooltipWindow = std::make_unique<juce::TooltipWindow> (this, 420);
    else if (! enabled && tooltipWindow != nullptr)
        tooltipWindow.reset();
}

//==============================================================================
void TriPentTriAudioProcessorEditor::timerCallback()
{
    const uint32_t rev = audioProcessor.getUiStateRevision();
    if (rev != lastUiStateRevision)
    {
        lastUiStateRevision = rev;
        updatePresetLabel();
        syncTooltipWindow();
    }

    const int meterMode = static_cast<int> (paramMeterMode->load (std::memory_order_relaxed));
    if (meterMode != lastMeterMode)
    {
        lastMeterMode = meterMode;
        meterModeButton.setButtonText (meterMode == 0 ? "METER: IN" : "METER: OUT");
    }

    const uint64_t currentCount = audioProcessor.processBlockCounter.load (std::memory_order_relaxed);
    if (currentCount != lastProcessBlockCount)
    {
        lastProcessBlockCount = currentCount;
        idleTimerTicks = 0;
    }
    else if (idleTimerTicks < 10)
    {
        ++idleTimerTicks;
    }

    // If audio processing stopped (e.g. DAW host bypass), let VU needle & tube glow return smoothly to rest
    const bool isProcessingActive = (idleTimerTicks < 2);
    const float db = isProcessingActive
                         ? ((meterMode == 0) ? audioProcessor.inputLevelDb.load (std::memory_order_relaxed)
                                             : audioProcessor.outputLevelDb.load (std::memory_order_relaxed))
                         : -60.0f;

    meterAndTubes.updateReadings (db,
                                  isProcessingActive ? audioProcessor.parTriodeGlow.load  (std::memory_order_relaxed) : 0.0f,
                                  isProcessingActive ? audioProcessor.pentodeGlow.load    (std::memory_order_relaxed) : 0.0f,
                                  isProcessingActive ? audioProcessor.mainTriodeGlow.load (std::memory_order_relaxed) : 0.0f);
}

//==============================================================================
void TriPentTriAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff15181d));
}

void TriPentTriAudioProcessorEditor::resized()
{
    const float sx = static_cast<float> (getWidth())  / static_cast<float> (kBaseWidth);
    const float sy = static_cast<float> (getHeight()) / static_cast<float> (kBaseHeight);
    content.setTransform (juce::AffineTransform::scale (sx, sy));
    content.setBounds (0, 0, kBaseWidth, kBaseHeight);
}
