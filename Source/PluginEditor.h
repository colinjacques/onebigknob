#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_graphics/juce_graphics.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"

//==============================================================================
/**
    SmoothKnobLookAndFeel
    ---------------------
    A modern rotary knob LookAndFeel for JUCE sliders, designed for VST/AU plugins.
*/
class SmoothKnobLookAndFeel : public juce::LookAndFeel_V4
{
public:
    enum ColourIds
    {
        colBackground = 0x9000000,
        colWell       = 0x9000001,
        colArcBg      = 0x9000002,
        colArcValue   = 0x9000003,
        colNeedle     = 0x9000004,
        colTick       = 0x9000005
    };

    SmoothKnobLookAndFeel()
    {
        setColour (colBackground, juce::Colour (0xff202327));
        setColour (colWell,       juce::Colour (0xff141618));
        setColour (colArcBg,      juce::Colour (0x332b2f33));
        setColour (colArcValue,   juce::Colour (0xffff69b4)); // Hot pink
        setColour (colNeedle,     juce::Colour (0xffffe4e1)); // Misty rose
        setColour (colTick,       juce::Colour (0x66ffb6c1)); // Light pink
    }

    void setBipolar (bool shouldShowCenterDetent) { bipolar = shouldShowCenterDetent; }
    void setTickCounts (int major, int minor)     { majorTicks = juce::jmax (0, major); minorTicks = juce::jmax (0, minor); }
    void setArcSpanDegrees (float degrees)        { arcSpanDegrees = juce::jlimit (30.0f, 340.0f, degrees); }

    // Ease function used to map slider pos for a slightly elastic feel
    static float easeOutCubic (float t) noexcept { return 1.0f - std::pow (1.0f - t, 3.0f); }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPosProportional, float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider& slider) override
    {
        const auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat();
        const float size   = juce::jmin (bounds.getWidth(), bounds.getHeight());
        const juce::Point<float> centre = bounds.getCentre();

        // geometry
        const float outerR = size * 0.48f;
        const float innerR = outerR * 0.68f;
        const float arcThickness = juce::jmax (2.0f, outerR * 0.12f);

        // angles
        const float span = juce::degreesToRadians (arcSpanDegrees);
        const float start = juce::MathConstants<float>::pi * 1.5f - span * 0.5f; // center at 12 o'clock
        const float end   = start + span;

        // map slider position with easing (visual only)
        const float eased = easeOutCubic (sliderPosProportional);
        const float angle = juce::jmap (eased, 0.0f, 1.0f, start, end);

        g.addTransform (juce::AffineTransform::translation (centre.x, centre.y));

        // shadow
        {
            juce::Path ring;
            ring.addCentredArc (0, 0, outerR, outerR, 0.0f, 0.0f, juce::MathConstants<float>::twoPi, true);
            juce::DropShadow ds (juce::Colour (0x88000000), int (outerR * 0.12f), juce::Point<int> (0, int (outerR * 0.06f)));
            ds.drawForPath (g, ring);
        }

        // face
        {
            juce::Colour bg = findColour (colBackground);
            juce::Path face;
            face.addCentredArc (0, 0, outerR, outerR, 0.0f, 0.0f, juce::MathConstants<float>::twoPi, true);
            g.setColour (bg);
            g.fillPath (face);
        }

        // inner well with subtle vertical gradient highlight
        {
            juce::Path well;
            well.addCentredArc (0, 0, innerR, innerR, 0.0f, 0.0f, juce::MathConstants<float>::twoPi, true);
            auto wellBase = findColour (colWell);
            juce::ColourGradient grad (wellBase.brighter (0.10f), 0, -innerR * 0.7f,
                                       wellBase.darker   (0.15f), 0,  innerR * 0.9f, false);
            grad.addColour (0.45, wellBase);
            g.setGradientFill (grad);
            g.fillPath (well);
        }

        // track background arc
        {
            juce::Path arcBg;
            arcBg.addArc (-outerR + arcThickness * 0.5f, -outerR + arcThickness * 0.5f,
                           2 * (outerR - arcThickness * 0.5f), 2 * (outerR - arcThickness * 0.5f),
                           start, end, true);
            g.setColour (findColour (colArcBg));
            g.strokePath (arcBg, juce::PathStrokeType (arcThickness, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        // value arc
        {
            juce::Path arc;
            arc.addArc (-outerR + arcThickness * 0.5f, -outerR + arcThickness * 0.5f,
                        2 * (outerR - arcThickness * 0.5f), 2 * (outerR - arcThickness * 0.5f),
                        start, angle, true);

            // slight glow underlay
            g.setColour (findColour (colArcValue).withAlpha (0.25f));
            g.strokePath (arc, juce::PathStrokeType (arcThickness * 1.35f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

            g.setColour (findColour (colArcValue));
            g.strokePath (arc, juce::PathStrokeType (arcThickness, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        // ticks (optional)
        if (majorTicks > 0)
            drawTicks (g, outerR, start, end, majorTicks, true);
        if (minorTicks > 0)
            drawTicks (g, outerR, start, end, minorTicks * (majorTicks > 0 ? majorTicks : 1), false);

        // center detent marker (for bipolar params)
        if (bipolar)
        {
            const float midAngle = start + span * 0.5f;
            drawDetent (g, midAngle, innerR, outerR);
        }

        // needle
        {
            const float needleLen = outerR * 0.86f;
            const float needleThickness = juce::jlimit (1.5f, 3.5f, outerR * 0.045f);
            juce::Path p;
            p.addRoundedRectangle (-needleThickness * 0.5f, -needleLen, needleThickness, needleLen * 0.70f, needleThickness * 0.5f);
            p.addTriangle (0.0f, -needleLen, -needleThickness * 1.2f, -needleLen * 0.72f, needleThickness * 1.2f, -needleLen * 0.72f);

            g.saveState();
            g.setColour (findColour (colNeedle));
            g.addTransform (juce::AffineTransform::rotation (angle));
            g.fillPath (p);
            g.restoreState();
        }

        // center cap
        {
            const float capR = outerR * 0.10f;
            juce::Path cap; cap.addEllipse (-capR, -capR, capR * 2.0f, capR * 2.0f);
            g.setColour (findColour (colNeedle).withAlpha (0.95f));
            g.fillPath (cap);
        }

        // value text (optional: only if slider has a suffix via textFromValueFunc)
        if (slider.getTextBoxPosition() == juce::Slider::NoTextBox && slider.isEnabled())
        {
            auto text = slider.getTextFromValue (slider.getValue());
            if (text.isNotEmpty())
            {
                g.saveState();
                g.setOrigin (-centre.toInt());
                auto r = bounds.reduced (4.0f);
                g.setColour (findColour (juce::Slider::textBoxTextColourId).withAlpha (0.9f));
                g.setFont (juce::Font (juce::jmin (14.0f, size * 0.13f), juce::Font::plain));
                g.drawFittedText (text, r.toNearestInt(), juce::Justification::centred, 1);
                g.restoreState();
            }
        }

        // reset transform
        g.setOrigin (0, 0);
    }


private:
    bool  bipolar = false;
    int   majorTicks = 0;
    int   minorTicks = 0;
    float arcSpanDegrees = 300.0f;

    static juce::Point<float> polarToCartesian (float radius, float angle) noexcept
    {
        return { radius * std::cos (angle), radius * std::sin (angle) };
    }

    void drawTicks (juce::Graphics& g, float outerR, float start, float end, int count, bool major)
    {
        if (count <= 0) return;
        const float lenOuter = outerR + (major ? outerR * 0.02f : 0.0f);
        const float lenInner = outerR - (major ? outerR * 0.16f : outerR * 0.11f);
        g.setColour (findColour (colTick));

        for (int i = 0; i <= count; ++i)
        {
            const float t = (float) i / (float) count;
            const float a = juce::jmap (t, 0.0f, 1.0f, start, end);
            const auto p0 = polarToCartesian (lenInner, a);
            const auto p1 = polarToCartesian (lenOuter, a);
            g.drawLine (p0.x, p0.y, p1.x, p1.y, major ? juce::jlimit (1.0f, 2.0f, outerR * 0.025f)
                                                      : juce::jlimit (0.75f, 1.5f, outerR * 0.015f));
        }
    }

    void drawDetent (juce::Graphics& g, float angle, float innerR, float outerR)
    {
        const float r0 = innerR * 0.92f;
        const float r1 = outerR * 0.88f;
        const auto p0 = polarToCartesian (r0, angle);
        const auto p1 = polarToCartesian (r1, angle);
        g.setColour (findColour (colTick).withAlpha (0.9f));
        g.drawLine (p0.x, p0.y, p1.x, p1.y, juce::jlimit (1.0f, 2.6f, outerR * 0.035f));
    }
};

//==============================================================================
/**
*/
class SingleKnobVSTAudioProcessorEditor  : public juce::AudioProcessorEditor,
                                           public juce::Timer
{
public:
    SingleKnobVSTAudioProcessorEditor (SingleKnobVSTAudioProcessor&);
    ~SingleKnobVSTAudioProcessorEditor() override;

    //==============================================================================
    void paint (juce::Graphics&) override;
    void resized() override;
    
    // Timer for waveform updates
    void timerCallback() override { repaint(); }

private:
    SingleKnobVSTAudioProcessor& audioProcessor;

    juce::Slider knobSlider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> knobAttachment;
    SmoothKnobLookAndFeel knobLookAndFeel;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SingleKnobVSTAudioProcessorEditor)
};

