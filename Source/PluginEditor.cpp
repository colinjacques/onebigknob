#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
SingleKnobVSTAudioProcessorEditor::SingleKnobVSTAudioProcessorEditor (SingleKnobVSTAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    // Set up the knob slider - make it big and discrete
    knobSlider.setSliderStyle (juce::Slider::RotaryVerticalDrag);
    knobSlider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    knobSlider.setPopupDisplayEnabled (false, false, this);
    knobSlider.setRange(0.0, 50.0, 1.0); // Discrete steps 0-50
    knobSlider.setValue(0.0);
    knobSlider.setDoubleClickReturnValue(true, 0.0);
    knobSlider.setSkewFactor(1.0); // Linear
    
    // Apply custom look and feel for realistic knob appearance
    knobSlider.setLookAndFeel (&knobLookAndFeel);
    
    addAndMakeVisible (&knobSlider);

    // Attach the slider to the parameter
    knobAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.getValueTreeState(), "knobValue", knobSlider);

    // Set the plugin window size - wide format for waveform visibility
    setSize (1200, 600);
    
    // Start timer for waveform updates (30 FPS)
    startTimer(33);
}

SingleKnobVSTAudioProcessorEditor::~SingleKnobVSTAudioProcessorEditor()
{
    stopTimer();
    knobSlider.setLookAndFeel (nullptr);
}

//==============================================================================
void SingleKnobVSTAudioProcessorEditor::paint (juce::Graphics& g)
{
    // Fill background with dark gradient
    juce::ColourGradient gradient (juce::Colour (0xff0a0a0a), 0, 0,
                                   juce::Colour (0xff1a1a1a), 0, (float) getHeight(),
                                   false);
    g.setGradientFill (gradient);
    g.fillAll();
    
    // Draw stylized horizontal waveform across the middle of the background
    auto area = getLocalBounds();
    auto waveformData = audioProcessor.getWaveformData();
    auto currentLevel = audioProcessor.getCurrentLevel();
    
    // Pink color matching the knob
    juce::Colour pinkColor = juce::Colour (0xffff69b4);
    juce::Colour pinkGlow = pinkColor.withAlpha(0.4f);
    
    // Waveform bounds - horizontal across the middle, behind the knob
    float waveformHeight = area.getHeight() * 0.2f; // 20% of height (larger)
    float waveformY = area.getHeight() * 0.5f - waveformHeight * 0.5f; // Center vertically
    float waveformX = area.getWidth() * 0.05f; // 5% margin on sides (wider)
    float waveformWidth = area.getWidth() * 0.9f; // 90% of width (wider)
    float centerY = waveformY + waveformHeight * 0.5f;
    
    // Always draw something - even if no data, show a test waveform
    juce::Path waveformPath;
    float maxAmplitude = waveformHeight * 0.45f;
    
    // Start path at left edge, center line
    waveformPath.startNewSubPath(waveformX, centerY);
    
    if (waveformData.size() > 0)
    {
        // Create horizontal waveform - top half
        for (int i = 0; i < waveformData.size(); ++i)
        {
            float value = waveformData[i];
            float x = waveformX + (waveformWidth * (float)i / (float)waveformData.size());
            
            // Scale the waveform - make it more visible
            float amplitude = value * maxAmplitude * 10.0f; // Boost the amplitude
            amplitude = juce::jmax(2.0f, amplitude); // Minimum 2 pixels
            amplitude = juce::jlimit(2.0f, maxAmplitude, amplitude);
            
            float y = centerY - amplitude;
            waveformPath.lineTo(x, y);
        }
        
        // Complete the waveform by drawing the bottom half (reverse order)
        for (int i = waveformData.size() - 1; i >= 0; --i)
        {
            float value = waveformData[i];
            float x = waveformX + (waveformWidth * (float)i / (float)waveformData.size());
            
            float amplitude = value * maxAmplitude * 10.0f;
            amplitude = juce::jmax(2.0f, amplitude);
            amplitude = juce::jlimit(2.0f, maxAmplitude, amplitude);
            
            float y = centerY + amplitude;
            waveformPath.lineTo(x, y);
        }
    }
    else
    {
        // Draw a test waveform if no data (sine wave)
        for (int i = 0; i < 100; ++i)
        {
            float x = waveformX + (waveformWidth * (float)i / 100.0f);
            float phase = (float)i / 100.0f * juce::MathConstants<float>::twoPi;
            float amplitude = maxAmplitude * 0.3f * std::sin(phase * 5.0f);
            float y = centerY - amplitude;
            waveformPath.lineTo(x, y);
        }
        for (int i = 99; i >= 0; --i)
        {
            float x = waveformX + (waveformWidth * (float)i / 100.0f);
            float phase = (float)i / 100.0f * juce::MathConstants<float>::twoPi;
            float amplitude = maxAmplitude * 0.3f * std::sin(phase * 5.0f);
            float y = centerY + amplitude;
            waveformPath.lineTo(x, y);
        }
    }
    
    // Close the path back to start
    waveformPath.closeSubPath();
    
    // Draw glow/shadow
    g.setColour(pinkGlow);
    g.strokePath(waveformPath, juce::PathStrokeType(4.0f));
    
    // Draw main waveform outline
    g.setColour(pinkColor.withAlpha(0.8f));
    g.strokePath(waveformPath, juce::PathStrokeType(2.5f));
    
    // Draw filled waveform with gradient
    juce::ColourGradient waveGradient(
        pinkColor.withAlpha(0.4f), waveformX, waveformY,
        pinkColor.withAlpha(0.15f), waveformX, waveformY + waveformHeight,
        false);
    g.setGradientFill(waveGradient);
    g.fillPath(waveformPath);
}

void SingleKnobVSTAudioProcessorEditor::resized()
{
    // Make the knob fill most of the window, leaving space for waveform
    auto area = getLocalBounds();
    auto size = juce::jmin (area.getWidth(), area.getHeight());
    auto knobSize = size * 0.75f; // 75% of available space (smaller to show waveform)
    auto x = (area.getWidth() - knobSize) / 2;
    auto y = (area.getHeight() - knobSize) / 2;
    
    knobSlider.setBounds (juce::roundToInt (x), juce::roundToInt (y),
                         juce::roundToInt (knobSize), juce::roundToInt (knobSize));
}

