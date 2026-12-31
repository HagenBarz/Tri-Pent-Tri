/*
  ==============================================================================
    BrandSignature.h
    Unified Haba the Jut Corporate Design Header Lockup (Header-Only)

    Standardized across all Haba the Jut JUCE audio plugins:
    - Always left-aligned, always 2 lines, always ALL CAPS, always Bold
    - Left vertical accent bar aligned from Line 1 cap-height to Line 2 baseline
    - Line 1: Plugin Title (single-color OR two-part Series + Model at identical size)
              + optional plain accent-colored subtitle / descriptor directly to the
                right of the title (NO box/pill border, e.g. KICK DRUM SYNTHESIZER,
                SNARE DRUM SYNTHESIZER)
    - Line 2: HABA THE JUT cleanly underneath the title
    - Two fixed tiers:
        * Tier::Compact  (S) - 44..54 px top bars & compact pedals (20.0 / 9.8 px)
        * Tier::Standard (M) - >= 64 px studio headers             (22.0 / 10.5 px)
  ==============================================================================
*/

#pragma once

#if ! defined (JUCE_GUI_BASICS_H_INCLUDED) && ! defined (JUCE_GRAPHICS_H_INCLUDED)
 #if __has_include(<JuceHeader.h>)
  #include <JuceHeader.h>
 #else
  #include <juce_gui_basics/juce_gui_basics.h>
 #endif
#endif

#include <algorithm>
#include <cmath>

namespace haba::ui
{

enum class BrandTier
{
    Compact,   // S: 44-54 px top bars & compact pedals
    Standard   // M: >= 64 px studio headers
};

struct BrandColours
{
    juce::Colour accent      { 0xFFE59B38 }; // House Warm Studio Amber
    juce::Colour inkTitle    { 0xFFECEAE2 }; // Single-part title
    juce::Colour inkPrefix   { 0xFF9AA2B1 }; // Two-part series prefix (e.g. COMPLAB, EQLAB, BBD)
    juce::Colour inkModel    { 0xFFE59B38 }; // Two-part model name (defaults to accent on dark)
    juce::Colour inkBrand    { 0xFF9CA3AF }; // HABA THE JUT (> 6:1 contrast on dark graphite)
    juce::Colour inkCategory { 0xE6E59B38 }; // Plain right-of-title descriptor (accent @ 90%)
    juce::Colour divider     { 0x22ECEAE2 }; // Optional right hairline divider (~13% inkTitle)

    /** Standard palette for dark hardware / rack / studio faceplates (#101318 - #262A30). */
    static BrandColours dark (juce::Colour accentColour = juce::Colour (0xFFE59B38)) noexcept
    {
        BrandColours c;
        c.accent      = accentColour;
        c.inkTitle    = juce::Colour (0xFFECEAE2);
        c.inkPrefix   = juce::Colour (0xFF9AA2B1);
        c.inkModel    = accentColour;
        c.inkBrand    = juce::Colour (0xFF9CA3AF);
        c.inkCategory = accentColour.withAlpha (0.90f);
        c.divider     = c.inkTitle.withAlpha (0.13f);
        return c;
    }

    /**
     * Standard palette for light or saturated colored metal faceplates
     * (e.g. brushed silver, turquoise, coral/red stompboxes).
     * If accentColour is transparent, defaults to inkTitle @ 55%.
     */
    static BrandColours light (juce::Colour inkTitleColour = juce::Colour (0xFF15171C),
                               juce::Colour accentColour   = juce::Colour()) noexcept
    {
        const juce::Colour resolvedAccent = accentColour.isTransparent()
                                                ? inkTitleColour.withAlpha (0.55f)
                                                : accentColour;
        BrandColours c;
        c.accent      = resolvedAccent;
        c.inkTitle    = inkTitleColour;
        c.inkPrefix   = inkTitleColour.withAlpha (0.68f);
        c.inkModel    = inkTitleColour;
        c.inkBrand    = inkTitleColour.withAlpha (0.76f);
        c.inkCategory = resolvedAccent.withAlpha (0.90f);
        c.divider     = inkTitleColour.withAlpha (0.16f);
        return c;
    }
};

struct BrandSpec
{
    juce::String titlePrefix;               // Optional series prefix (e.g. "COMPLAB", "EQLAB", "BBD")
    juce::String titleMain;                 // Main plugin/model title (required)
    juce::String companyName   { "HABA THE JUT" };
    juce::String topologyBadge;             // Optional plain descriptor right of title (legacy alias for category)
    juce::String category;                  // Optional plain descriptor right of title (e.g. "SNARE DRUM SYNTHESIZER")
    BrandTier    tier          { BrandTier::Compact };
    BrandColours colours       { BrandColours::dark() };
    float        scale         { 1.0f };    // Proportional scale for non-AffineTransform editors
    bool         drawDivider   { false };   // Draw 1 px vertical hairline divider on the right
    float        dividerX      { -1.0f };   // Explicit divider X (< 0 uses bounds.getRight())
    float        dividerInsetY { -1.0f };   // Vertical inset for divider (< 0 uses 14% of bounds height)
};

struct BrandLayoutResult
{
    juce::Rectangle<float> barBounds;
    float                  contentRightX { 0.0f };
};

namespace detail
{
    /** Measures exact visual pixel width including kerning and bold glyph overhang. */
    inline float measureGlyphWidth (const juce::Font& font, const juce::String& text)
    {
        if (text.isEmpty())
            return 0.0f;

        juce::GlyphArrangement ga;
        ga.addLineOfText (font, text, 0.0f, 0.0f);
        const float bboxRight = ga.getBoundingBox (0, -1, true).getRight();
        const float advWidth  = juce::GlyphArrangement::getStringWidth (font, text);
        return std::ceil (std::max (bboxRight, advWidth));
    }
} // namespace detail

/**
 * Draws the unified Haba the Jut 2-line left-aligned brand signature inside `bounds`.
 * Line 1: TITLE + optional plain accent-colored descriptor to its right (no box/pill).
 * Line 2: HABA THE JUT cleanly underneath the title.
 * Auto-fits long titles/descriptors within `bounds.getWidth()` without clipping.
 */
inline BrandLayoutResult drawBrandHeader (juce::Graphics& g,
                                          juce::Rectangle<float> bounds,
                                          const BrandSpec& spec)
{
    BrandLayoutResult result;
    if (bounds.isEmpty())
        return result;

    const float s     = std::max (0.5f, spec.scale);
    const bool  isStd = (spec.tier == BrandTier::Standard);

    // Base typography & geometry per tier (matching Boomulator reference lockup)
    const float baseTitleSz = (isStd ? 22.0f : 20.0f) * s;
    const float absMinTitle = 11.0f * s;
    float       titleSize   = baseTitleSz;
    float       titleKern   = isStd ? 0.06f : 0.04f;

    const float baseDescSz  = (isStd ? 11.8f : 11.0f) * s;
    const float minDescSz   = 8.5f * s;
    float       descSize    = baseDescSz;
    float       descKern    = 0.03f;

    const float baseBrandSz = (isStd ? 10.5f : 9.8f) * s;
    const float minBrandSz  = 8.5f * s;
    float       brandSize   = baseBrandSz;
    float       brandKern   = isStd ? 0.12f : 0.10f;

    const float barW        = 3.5f * s;
    const float barRadius   = barW * 0.5f;
    const float barGap      = (isStd ? 9.5f : 8.0f) * s;
    const float spaceWBase  = (isStd ? 5.5f : 4.5f) * s;
    float       descGapX    = (isStd ? 9.0f : 7.5f) * s;

    const juce::String prefixStr = spec.titlePrefix.trim().toUpperCase();
    const juce::String mainStr   = spec.titleMain.trim().toUpperCase();
    const juce::String brandStr  = spec.companyName.trim().toUpperCase();
    // Descriptor right of title: prefer `category`, fallback to `topologyBadge`
    const juce::String descStr   = spec.category.trim().isNotEmpty()
                                       ? spec.category.trim().toUpperCase()
                                       : spec.topologyBadge.trim().toUpperCase();

    const bool hasPrefix = prefixStr.isNotEmpty();
    const bool hasDesc   = descStr.isNotEmpty();

    const float textX    = bounds.getX() + barW + barGap;
    const float rightPad = (spec.drawDivider ? 8.0f : 2.0f) * s;
    const float maxTextW = std::max (24.0f * s, bounds.getWidth() - (barW + barGap) - rightPad);

    auto makeBoldFont = [] (float sz, float kern)
    {
        return juce::Font (juce::FontOptions (sz, juce::Font::bold)).withExtraKerningFactor (kern);
    };

    struct Line1Metrics
    {
        float prefixW { 0.0f };
        float gapW    { 0.0f };
        float mainW   { 0.0f };
        float descW   { 0.0f };
        float totalW  { 0.0f };
    };

    auto measureLine1 = [&] (float tSz, float tKern, float dSz, float dKern, float dGap) -> Line1Metrics
    {
        Line1Metrics m;
        const auto tf = makeBoldFont (tSz, tKern);
        if (hasPrefix)
        {
            m.prefixW = detail::measureGlyphWidth (tf, prefixStr);
            m.gapW    = std::max (3.5f * s, spaceWBase * (tSz / baseTitleSz));
        }
        m.mainW = detail::measureGlyphWidth (tf, mainStr);
        if (hasDesc)
        {
            const auto df = makeBoldFont (dSz, dKern);
            m.descW = detail::measureGlyphWidth (df, descStr);
        }
        m.totalW = m.prefixW + m.gapW + m.mainW + (hasDesc ? (dGap + m.descW) : 0.0f);
        return m;
    };

    // Phase 1: Tighten kerning & gap first to preserve full title height
    Line1Metrics l1 = measureLine1 (titleSize, titleKern, descSize, descKern, descGapX);
    if (l1.totalW > maxTextW)
    {
        const float minKern = 0.0f;
        const Line1Metrics tight = measureLine1 (titleSize, minKern, descSize, 0.0f, 5.5f * s);
        if (tight.totalW <= maxTextW)
        {
            const float denom = std::max (0.5f, l1.totalW - tight.totalW);
            const float t     = std::clamp ((l1.totalW - maxTextW) / denom, 0.0f, 1.0f);
            titleKern = titleKern + t * (minKern - titleKern);
            descKern  = descKern  + t * (0.0f - descKern);
            descGapX  = descGapX  + t * (5.5f * s - descGapX);
            l1 = measureLine1 (titleSize, titleKern, descSize, descKern, descGapX);
        }
        else
        {
            titleKern = minKern;
            descKern  = 0.0f;
            descGapX  = 5.5f * s;
            l1 = tight;
        }
    }

    // Phase 2: Proportional font scaling until Line 1 fits 100% cleanly without clipping
    for (int iter = 0; iter < 8 && l1.totalW > maxTextW && titleSize > absMinTitle; ++iter)
    {
        const float factor = (maxTextW / l1.totalW) * 0.985f;
        titleSize = std::max (absMinTitle, titleSize * factor);
        descSize  = std::max (minDescSz,   descSize  * factor);
        brandSize = std::max (minBrandSz,  std::min (baseBrandSz, titleSize * 0.50f));
        l1 = measureLine1 (titleSize, titleKern, descSize, descKern, descGapX);
    }

    const auto titleFont = makeBoldFont (titleSize, titleKern);
    const auto descFont  = makeBoldFont (descSize,  descKern);

    // Phase 3: Ensure Line 2 ("HABA THE JUT") fits cleanly
    auto brandFont = makeBoldFont (brandSize, brandKern);
    float brandW   = detail::measureGlyphWidth (brandFont, brandStr);
    if (brandW > maxTextW)
    {
        brandKern = 0.02f;
        brandFont = makeBoldFont (brandSize, brandKern);
        brandW    = detail::measureGlyphWidth (brandFont, brandStr);
        if (brandW > maxTextW && brandW > 1.0f)
        {
            brandSize = std::max (7.5f * s, brandSize * (maxTextW / brandW) * 0.98f);
            brandFont = makeBoldFont (brandSize, brandKern);
            brandW    = detail::measureGlyphWidth (brandFont, brandStr);
        }
    }

    // Vertical layout (centered cleanly inside bounds)
    const float titleBoxH = titleSize * 1.12f;
    const float brandBoxH = brandSize * 1.28f;
    const float rowGap    = (isStd ? 2.0f : 0.8f) * s;
    const float blockH    = titleBoxH + rowGap + brandBoxH;
    const float blockTop  = bounds.getCentreY() - blockH * 0.5f;

    const juce::Rectangle<float> titleRow (textX, blockTop, maxTextW, titleBoxH);
    const juce::Rectangle<float> brandRow (textX, titleRow.getBottom() + rowGap, maxTextW, brandBoxH);

    // Optical cap-top (Line 1) to baseline (Line 2) alignment for vertical accent bar
    const float capTopY  = titleRow.getCentreY() - titleSize * 0.40f;
    const float baseBotY = brandRow.getCentreY() + brandSize * 0.34f;
    const float barTopY  = std::max (bounds.getY() + 1.0f * s, capTopY);
    const float barBotY  = std::min (bounds.getBottom() - 1.0f * s, baseBotY);
    const float barH     = std::max (12.0f * s, barBotY - barTopY);

    result.barBounds = juce::Rectangle<float> (bounds.getX(), barTopY, barW, barH);

    // 1. Vertical signature accent bar
    g.setColour (spec.colours.accent);
    g.fillRoundedRectangle (result.barBounds, barRadius);

    // 2. Line 1: Title
    const float drawSlack = 6.0f * s;
    g.setFont (titleFont);
    float cursorX = textX;
    if (hasPrefix)
    {
        g.setColour (spec.colours.inkPrefix);
        g.drawText (prefixStr,
                    juce::Rectangle<float> (cursorX, titleRow.getY(), l1.prefixW + drawSlack, titleRow.getHeight()),
                    juce::Justification::centredLeft, false);
        cursorX += l1.prefixW + l1.gapW;

        g.setColour (spec.colours.inkModel);
        g.drawText (mainStr,
                    juce::Rectangle<float> (cursorX, titleRow.getY(), l1.mainW + drawSlack, titleRow.getHeight()),
                    juce::Justification::centredLeft, false);
        cursorX += l1.mainW;
    }
    else
    {
        g.setColour (spec.colours.inkTitle);
        g.drawText (mainStr,
                    juce::Rectangle<float> (cursorX, titleRow.getY(), l1.mainW + drawSlack, titleRow.getHeight()),
                    juce::Justification::centredLeft, false);
        cursorX += l1.mainW;
    }

    // 3. Optional plain descriptor directly right of title (no box/pill, optically baseline-aligned)
    if (hasDesc)
    {
        const float dx = cursorX + descGapX;
        const float descBoxH = descSize * 1.30f;
        const float dy = titleRow.getCentreY() + (titleSize - descSize) * 0.20f - descBoxH * 0.5f;
        g.setFont (descFont);
        g.setColour (spec.colours.inkCategory);
        g.drawText (descStr,
                    juce::Rectangle<float> (dx, dy, l1.descW + drawSlack, descBoxH),
                    juce::Justification::centredLeft, false);
        cursorX = dx + l1.descW;
    }

    // 4. Line 2: HABA THE JUT (cleanly underneath title)
    g.setFont (brandFont);
    g.setColour (spec.colours.inkBrand);
    g.drawText (brandStr,
                juce::Rectangle<float> (textX, brandRow.getY(), brandW + drawSlack, brandRow.getHeight()),
                juce::Justification::centredLeft, false);

    result.contentRightX = std::max (cursorX, textX + brandW);

    // 5. Optional right hairline divider
    if (spec.drawDivider)
    {
        const float divX   = (spec.dividerX >= 0.0f) ? spec.dividerX : bounds.getRight();
        const float insetY = (spec.dividerInsetY >= 0.0f) ? spec.dividerInsetY : (bounds.getHeight() * 0.14f);
        g.setColour (spec.colours.divider);
        g.drawLine (divX, bounds.getY() + insetY, divX, bounds.getBottom() - insetY, 1.0f);
    }

    return result;
}

} // namespace haba::ui
