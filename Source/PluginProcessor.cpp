#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
SingleKnobVSTAudioProcessor::SingleKnobVSTAudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
     : AudioProcessor (BusesProperties()
                     #if ! JucePlugin_IsMidiEffect
                      #if ! JucePlugin_IsSynth
                       .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                      #endif
                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
                     #endif
                       ),
#endif
    parameters(*this, nullptr, juce::Identifier("SingleKnobVST"),
        {
            std::make_unique<juce::AudioParameterFloat>(
                "knobValue",
                "Effect Selector",
                juce::NormalisableRange<float>(0.0f, 50.0f, 1.0f),
                0.0f
            )
        })
{
    knobValue = parameters.getRawParameterValue("knobValue");
    
    // Initialize delay buffer
    delayBuffer.setSize(2, 44100 * 2); // 2 seconds max delay
    delayBuffer.clear();
    
    // Initialize phaser buffer
    phaserBuffer.setSize(2, 1024);
    phaserBuffer.clear();
    
    // Initialize waveform data
    waveformData.resize(waveformSize);
    waveformBuffer.resize(waveformSize);
    for (int i = 0; i < waveformSize; ++i)
    {
        waveformData.set(i, 0.0f);
        waveformBuffer.set(i, 0.0f);
    }
}

SingleKnobVSTAudioProcessor::~SingleKnobVSTAudioProcessor()
{
}

//==============================================================================
const juce::String SingleKnobVSTAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool SingleKnobVSTAudioProcessor::acceptsMidi() const
{
   #if JucePlugin_WantsMidiInput
    return true;
   #else
    return false;
   #endif
}

bool SingleKnobVSTAudioProcessor::producesMidi() const
{
   #if JucePlugin_ProducesMidiOutput
    return true;
   #else
    return false;
   #endif
}

bool SingleKnobVSTAudioProcessor::isMidiEffect() const
{
   #if JucePlugin_IsMidiEffect
    return true;
   #else
    return false;
   #endif
}

double SingleKnobVSTAudioProcessor::getTailLengthSeconds() const
{
    return 2.0; // For delay and reverb effects
}

int SingleKnobVSTAudioProcessor::getNumPrograms()
{
    return 1;
}

int SingleKnobVSTAudioProcessor::getCurrentProgram()
{
    return 0;
}

void SingleKnobVSTAudioProcessor::setCurrentProgram (int index)
{
}

const juce::String SingleKnobVSTAudioProcessor::getProgramName (int index)
{
    return {};
}

void SingleKnobVSTAudioProcessor::changeProgramName (int index, const juce::String& newName)
{
}

//==============================================================================
void SingleKnobVSTAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    
    // Resize delay buffer for new sample rate
    delayBuffer.setSize(2, (int)(sampleRate * 2));
    delayBuffer.clear();
    delayWritePosition = 0;
    
    // Initialize reverb
    reverbParams.roomSize = 0.5f;
    reverbParams.damping = 0.5f;
    reverbParams.wetLevel = 0.33f;
    reverbParams.dryLevel = 0.4f;
    reverbParams.width = 1.0f;
    reverbParams.freezeMode = 0.0f;
    reverb.setParameters(reverbParams);
    
    juce::dsp::ProcessSpec spec;
    spec.sampleRate = sampleRate;
    spec.maximumBlockSize = (juce::uint32) samplesPerBlock;
    spec.numChannels = (juce::uint32) getTotalNumOutputChannels();
    reverb.prepare(spec);
    
    // Initialize filters
    filterCoeffs = juce::IIRCoefficients::makeLowPass(sampleRate, 1000.0);
    filterL.setCoefficients(filterCoeffs);
    filterR.setCoefficients(filterCoeffs);
    
    // Initialize LFO
    lfoPhase = 0.0f;
    lfoPhaseIncrement = 0.0f;
    
    // Initialize phaser
    phaserPhase = 0.0f;
    phaserLastX[0] = 0.0f;
    phaserLastX[1] = 0.0f;
    phaserLastY[0] = 0.0f;
    phaserLastY[1] = 0.0f;
    phaserBuffer.setSize(2, samplesPerBlock);
    phaserBuffer.clear();
    
    // Initialize chorus
    const float maxChorusDelay = 0.02f; // 20ms
    const int chorusBufferSize = (int)(maxChorusDelay * sampleRate);
    chorusBuffer.setSize(2, chorusBufferSize);
    chorusBuffer.clear();
    chorusWritePos = 0;
    chorusLfoPhase = 0.0f;
    
    // Initialize flanger
    const float maxFlangerDelay = 0.01f; // 10ms
    const int flangerBufferSize = (int)(maxFlangerDelay * sampleRate);
    flangerBuffer.setSize(2, flangerBufferSize);
    flangerBuffer.clear();
    flangerWritePos = 0;
    flangerLfoPhase = 0.0f;
    
    // Initialize ring mod
    ringModPhase = 0.0f;
}

void SingleKnobVSTAudioProcessor::releaseResources()
{
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool SingleKnobVSTAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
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

void SingleKnobVSTAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused (midiMessages);

    juce::ScopedNoDenormals noDenormals;
    auto totalNumInputChannels  = getTotalNumInputChannels();
    auto totalNumOutputChannels = getTotalNumOutputChannels();

    // Clear any output channels that don't contain input data
    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear (i, 0, buffer.getNumSamples());

    // Capture waveform data from INPUT before effects are applied
    if (buffer.getNumSamples() > 0 && buffer.getNumChannels() > 0)
    {
        float rms = 0.0f;
        for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
        {
            const float* channelData = buffer.getReadPointer(channel);
            float channelRms = 0.0f;
            for (int i = 0; i < buffer.getNumSamples(); ++i)
            {
                channelRms += channelData[i] * channelData[i];
            }
            rms += std::sqrt(channelRms / buffer.getNumSamples());
        }
        rms /= buffer.getNumChannels();
        currentLevel = juce::jmax(0.0f, rms);
        
        // Store waveform data (downsample) - capture from input
        {
            const juce::ScopedLock lock(waveformLock);
            int samplesPerPixel = buffer.getNumSamples() / waveformSize;
            if (samplesPerPixel > 0)
            {
                for (int i = 0; i < waveformSize && i * samplesPerPixel < buffer.getNumSamples(); ++i)
                {
                    float maxVal = 0.0f;
                    int startIdx = i * samplesPerPixel;
                    int endIdx = juce::jmin(startIdx + samplesPerPixel, buffer.getNumSamples());
                    for (int j = startIdx; j < endIdx; ++j)
                    {
                        float val = std::abs(buffer.getSample(0, j));
                        if (buffer.getNumChannels() > 1)
                            val = juce::jmax(val, std::abs(buffer.getSample(1, j)));
                        maxVal = juce::jmax(maxVal, val);
                    }
                    waveformData.set(i, maxVal);
                }
            }
            else
            {
                // If buffer is smaller than waveformSize, fill with available data
                for (int i = 0; i < waveformSize; ++i)
                {
                    int sampleIdx = (i * buffer.getNumSamples()) / waveformSize;
                    if (sampleIdx < buffer.getNumSamples())
                    {
                        float val = std::abs(buffer.getSample(0, sampleIdx));
                        if (buffer.getNumChannels() > 1)
                            val = juce::jmax(val, std::abs(buffer.getSample(1, sampleIdx)));
                        waveformData.set(i, val);
                    }
                    else
                    {
                        waveformData.set(i, 0.0f);
                    }
                }
            }
        }
    }

    // Get the current effect index (0-50)
    int effectIndex = getCurrentEffectIndex();
    
    // Apply the selected effect
    switch (effectIndex)
    {
        case 0:  // Dry (no effect)
            break;
        case 1:  // Short Delay
            applyDelay(buffer, 0.1f, 0.3f);
            break;
        case 2:  // Medium Delay
            applyDelay(buffer, 0.25f, 0.4f);
            break;
        case 3:  // Long Delay
            applyDelay(buffer, 0.5f, 0.5f);
            break;
        case 4:  // Ping Pong Delay
            applyDelay(buffer, 0.3f, 0.6f);
            break;
        case 5:  // Room Reverb
            reverbParams.roomSize = 0.3f;
            reverbParams.wetLevel = 0.25f;
            reverb.setParameters(reverbParams);
            applyReverb(buffer);
            break;
        case 6:  // Hall Reverb
            reverbParams.roomSize = 0.8f;
            reverbParams.wetLevel = 0.4f;
            reverb.setParameters(reverbParams);
            applyReverb(buffer);
            break;
        case 7:  // Cathedral Reverb
            reverbParams.roomSize = 1.0f;
            reverbParams.wetLevel = 0.5f;
            reverb.setParameters(reverbParams);
            applyReverb(buffer);
            break;
        case 8:  // Chorus Light
            applyChorus(buffer, 0.5f, 0.3f);
            break;
        case 9:  // Chorus Deep
            applyChorus(buffer, 0.7f, 0.6f);
            break;
        case 10: // Flanger Slow
            applyFlanger(buffer, 0.2f, 0.4f);
            break;
        case 11: // Flanger Fast
            applyFlanger(buffer, 0.8f, 0.5f);
            break;
        case 12: // Phaser Slow
            applyPhaser(buffer, 0.3f, 0.5f);
            break;
        case 13: // Phaser Fast
            applyPhaser(buffer, 1.2f, 0.7f);
            break;
        case 14: // Tremolo Slow
            applyTremolo(buffer, 2.0f, 0.5f);
            break;
        case 15: // Tremolo Fast
            applyTremolo(buffer, 8.0f, 0.6f);
            break;
        case 16: // Soft Distortion
            applyDistortion(buffer, 0.3f);
            break;
        case 17: // Medium Distortion
            applyDistortion(buffer, 0.6f);
            break;
        case 18: // Heavy Distortion
            applyDistortion(buffer, 0.9f);
            break;
        case 19: // Bitcrush 8-bit
            applyBitcrush(buffer, 8.0f);
            break;
        case 20: // Bitcrush 4-bit
            applyBitcrush(buffer, 4.0f);
            break;
        case 21: // Low Pass Filter
            applyFilter(buffer, 2000.0f, 0.7f);
            break;
        case 22: // High Pass Filter
            filterCoeffs = juce::IIRCoefficients::makeHighPass(currentSampleRate, 500.0f);
            filterL.setCoefficients(filterCoeffs);
            filterR.setCoefficients(filterCoeffs);
            applyFilter(buffer, 500.0f, 0.7f);
            break;
        case 23: // Band Pass Filter
            filterCoeffs = juce::IIRCoefficients::makeBandPass(currentSampleRate, 1000.0f, 0.7f);
            filterL.setCoefficients(filterCoeffs);
            filterR.setCoefficients(filterCoeffs);
            applyFilter(buffer, 1000.0f, 0.7f);
            break;
        case 24: // Ring Modulator
            applyRingMod(buffer, 440.0f);
            break;
        case 25: // Ring Modulator High
            applyRingMod(buffer, 880.0f);
            break;
        case 26: // Delay + Reverb
            applyDelay(buffer, 0.2f, 0.3f);
            applyReverb(buffer);
            break;
        case 27: // Chorus + Delay
            applyChorus(buffer, 0.6f, 0.4f);
            applyDelay(buffer, 0.15f, 0.3f);
            break;
        case 28: // Distortion + Delay
            applyDistortion(buffer, 0.5f);
            applyDelay(buffer, 0.2f, 0.4f);
            break;
        case 29: // Flanger + Reverb
            applyFlanger(buffer, 0.5f, 0.4f);
            applyReverb(buffer);
            break;
        case 30: // Phaser + Chorus
            applyPhaser(buffer, 0.8f, 0.5f);
            applyChorus(buffer, 0.5f, 0.3f);
            break;
        case 31: // Tremolo + Reverb
            applyTremolo(buffer, 4.0f, 0.5f);
            applyReverb(buffer);
            break;
        case 32: // Bitcrush + Delay
            applyBitcrush(buffer, 6.0f);
            applyDelay(buffer, 0.2f, 0.3f);
            break;
        case 33: // Filter Sweep
            applyFilter(buffer, 3000.0f, 0.8f);
            break;
        case 34: // Distortion + Filter
            applyDistortion(buffer, 0.7f);
            applyFilter(buffer, 3000.0f, 0.6f);
            break;
        case 35: // Chorus + Reverb
            applyChorus(buffer, 0.6f, 0.5f);
            applyReverb(buffer);
            break;
        case 36: // Phaser + Delay
            applyPhaser(buffer, 1.0f, 0.6f);
            applyDelay(buffer, 0.25f, 0.4f);
            break;
        case 37: // Ring Mod + Filter
            applyRingMod(buffer, 660.0f);
            applyFilter(buffer, 2000.0f, 0.7f);
            break;
        case 38: // Tremolo + Chorus
            applyTremolo(buffer, 5.0f, 0.5f);
            applyChorus(buffer, 0.5f, 0.4f);
            break;
        case 39: // Heavy Distortion + Reverb
            applyDistortion(buffer, 0.85f);
            applyReverb(buffer);
            break;
        case 40: // Bitcrush + Reverb
            applyBitcrush(buffer, 5.0f);
            applyReverb(buffer);
            break;
        case 41: // Flanger + Delay
            applyFlanger(buffer, 0.6f, 0.5f);
            applyDelay(buffer, 0.3f, 0.5f);
            break;
        case 42: // Phaser + Reverb
            applyPhaser(buffer, 0.9f, 0.6f);
            applyReverb(buffer);
            break;
        case 43: // Triple Effect: Chorus + Delay + Reverb
            applyChorus(buffer, 0.6f, 0.4f);
            applyDelay(buffer, 0.2f, 0.3f);
            applyReverb(buffer);
            break;
        case 44: // Triple Effect: Distortion + Delay + Reverb
            applyDistortion(buffer, 0.6f);
            applyDelay(buffer, 0.25f, 0.4f);
            applyReverb(buffer);
            break;
        case 45: // Triple Effect: Phaser + Chorus + Reverb
            applyPhaser(buffer, 0.8f, 0.5f);
            applyChorus(buffer, 0.5f, 0.4f);
            applyReverb(buffer);
            break;
        case 46: // Extreme: Bitcrush + Distortion + Delay
            applyBitcrush(buffer, 4.0f);
            applyDistortion(buffer, 0.8f);
            applyDelay(buffer, 0.3f, 0.5f);
            break;
        case 47: // Extreme: All Modulation
            applyPhaser(buffer, 1.0f, 0.6f);
            applyChorus(buffer, 0.7f, 0.5f);
            applyFlanger(buffer, 0.8f, 0.5f);
            break;
        case 48: // Extreme: Heavy Processing
            applyDistortion(buffer, 0.7f);
            applyBitcrush(buffer, 6.0f);
            applyDelay(buffer, 0.3f, 0.5f);
            applyReverb(buffer);
            break;
        case 49: // Extreme: Maximum Effect
            applyDistortion(buffer, 0.9f);
            applyBitcrush(buffer, 3.0f);
            applyPhaser(buffer, 1.2f, 0.7f);
            applyDelay(buffer, 0.4f, 0.6f);
            applyReverb(buffer);
            break;
        case 50: // Maximum Chaos
            applyDistortion(buffer, 1.0f);
            applyBitcrush(buffer, 2.0f);
            applyRingMod(buffer, 1000.0f);
            applyPhaser(buffer, 1.5f, 0.8f);
            applyDelay(buffer, 0.5f, 0.7f);
            applyReverb(buffer);
            break;
        default:
            break;
    }
    
    // Apply soft limiting to prevent clipping
    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
    {
        auto* channelData = buffer.getWritePointer(channel);
        
        for (int i = 0; i < buffer.getNumSamples(); ++i)
        {
            float sample = channelData[i];
            
            // Soft limiter - prevents hard clipping
            if (sample > 0.95f)
                sample = 0.95f + (sample - 0.95f) * 0.1f;
            else if (sample < -0.95f)
                sample = -0.95f + (sample + 0.95f) * 0.1f;
            
        // Hard limit as final safety
        channelData[i] = juce::jlimit(-0.98f, 0.98f, sample);
    }
}

    // Capture audio levels for waveform visualization (use input before effects)
    if (buffer.getNumSamples() > 0 && buffer.getNumChannels() > 0)
    {
        float rms = 0.0f;
        for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
        {
            const float* channelData = buffer.getReadPointer(channel);
            float channelRms = 0.0f;
            for (int i = 0; i < buffer.getNumSamples(); ++i)
            {
                channelRms += channelData[i] * channelData[i];
            }
            rms += std::sqrt(channelRms / buffer.getNumSamples());
        }
        rms /= buffer.getNumChannels();
        currentLevel = juce::jmax(0.0f, rms);
        
        // Store waveform data (downsample) - use input buffer before effects
        // Capture from the original input for better visualization
        {
            const juce::ScopedLock lock(waveformLock);
            int samplesPerPixel = buffer.getNumSamples() / waveformSize;
            if (samplesPerPixel > 0)
            {
                for (int i = 0; i < waveformSize && i * samplesPerPixel < buffer.getNumSamples(); ++i)
                {
                    float maxVal = 0.0f;
                    int startIdx = i * samplesPerPixel;
                    int endIdx = juce::jmin(startIdx + samplesPerPixel, buffer.getNumSamples());
                    for (int j = startIdx; j < endIdx; ++j)
                    {
                        float val = std::abs(buffer.getSample(0, j));
                        if (buffer.getNumChannels() > 1)
                            val = juce::jmax(val, std::abs(buffer.getSample(1, j)));
                        maxVal = juce::jmax(maxVal, val);
                    }
                    waveformData.set(i, maxVal);
                }
            }
            else
            {
                // If buffer is smaller than waveformSize, fill with available data
                for (int i = 0; i < waveformSize; ++i)
                {
                    int sampleIdx = (i * buffer.getNumSamples()) / waveformSize;
                    if (sampleIdx < buffer.getNumSamples())
                    {
                        float val = std::abs(buffer.getSample(0, sampleIdx));
                        if (buffer.getNumChannels() > 1)
                            val = juce::jmax(val, std::abs(buffer.getSample(1, sampleIdx)));
                        waveformData.set(i, val);
                    }
                    else
                    {
                        waveformData.set(i, 0.0f);
                    }
                }
            }
        }
    }
}

//==============================================================================
bool SingleKnobVSTAudioProcessor::hasEditor() const
{
    return true;
}

juce::AudioProcessorEditor* SingleKnobVSTAudioProcessor::createEditor()
{
    return new SingleKnobVSTAudioProcessorEditor (*this);
}

//==============================================================================
void SingleKnobVSTAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = parameters.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void SingleKnobVSTAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));

    if (xmlState.get() != nullptr)
        if (xmlState->hasTagName (parameters.state.getType()))
            parameters.replaceState (juce::ValueTree::fromXml (*xmlState));
}

//==============================================================================
int SingleKnobVSTAudioProcessor::getCurrentEffectIndex() const
{
    return (int)std::round(*knobValue);
}

juce::String SingleKnobVSTAudioProcessor::getCurrentEffectName() const
{
    int index = getCurrentEffectIndex();
    const char* effectNames[] = {
        "Dry", "Short Delay", "Medium Delay", "Long Delay", "Ping Pong Delay",
        "Room Reverb", "Hall Reverb", "Cathedral Reverb",
        "Chorus Light", "Chorus Deep",
        "Flanger Slow", "Flanger Fast",
        "Phaser Slow", "Phaser Fast",
        "Tremolo Slow", "Tremolo Fast",
        "Soft Distortion", "Medium Distortion", "Heavy Distortion",
        "Bitcrush 8-bit", "Bitcrush 4-bit",
        "Low Pass Filter", "High Pass Filter", "Band Pass Filter",
        "Ring Modulator", "Ring Modulator High",
        "Delay + Reverb", "Chorus + Delay", "Distortion + Delay",
        "Flanger + Reverb", "Phaser + Chorus", "Tremolo + Reverb",
        "Bitcrush + Delay", "Filter Sweep", "Distortion + Filter",
        "Chorus + Reverb", "Phaser + Delay", "Ring Mod + Filter",
        "Tremolo + Chorus", "Heavy Distortion + Reverb", "Bitcrush + Reverb",
        "Flanger + Delay", "Phaser + Reverb",
        "Chorus + Delay + Reverb", "Distortion + Delay + Reverb",
        "Phaser + Chorus + Reverb",
        "Bitcrush + Distortion + Delay", "All Modulation",
        "Heavy Processing", "Maximum Effect", "Maximum Chaos"
    };
    
    if (index >= 0 && index <= 50)
        return effectNames[index];
    return "Unknown";
}

//==============================================================================
void SingleKnobVSTAudioProcessor::applyDelay(juce::AudioBuffer<float>& buffer, float delayTime, float feedback)
{
    if (currentSampleRate <= 0.0 || delayBuffer.getNumSamples() == 0)
        return;
        
    const int numSamples = buffer.getNumSamples();
    const int delaySamples = juce::jlimit(1, delayBuffer.getNumSamples() - 1, (int)(delayTime * currentSampleRate));
    const int bufferSize = delayBuffer.getNumSamples();
    
    if (bufferSize == 0)
        return;
    
    for (int channel = 0; channel < buffer.getNumChannels() && channel < delayBuffer.getNumChannels(); ++channel)
    {
        auto* channelData = buffer.getWritePointer(channel);
        auto* delayData = delayBuffer.getWritePointer(channel);
        
        for (int i = 0; i < numSamples; ++i)
        {
            const int readPosition = (delayWritePosition - delaySamples + bufferSize) % bufferSize;
            const float delayedSample = delayData[readPosition];
            
            delayData[delayWritePosition] = channelData[i] + (delayedSample * feedback);
            channelData[i] = juce::jlimit(-1.0f, 1.0f, channelData[i] + (delayedSample * 0.4f));
            
            delayWritePosition = (delayWritePosition + 1) % bufferSize;
        }
    }
}

void SingleKnobVSTAudioProcessor::applyReverb(juce::AudioBuffer<float>& buffer)
{
    juce::dsp::AudioBlock<float> block(buffer);
    juce::dsp::ProcessContextReplacing<float> context(block);
    reverb.process(context);
}

void SingleKnobVSTAudioProcessor::applyChorus(juce::AudioBuffer<float>& buffer, float rate, float depth)
{
    if (currentSampleRate <= 0.0 || chorusBuffer.getNumSamples() == 0)
        return;
        
    const int numSamples = buffer.getNumSamples();
    const int delayBufferSize = chorusBuffer.getNumSamples();
    
    if (delayBufferSize == 0)
        return;
    
    const float lfoIncrement = (rate * 2.0f * juce::MathConstants<float>::pi) / (float)currentSampleRate;
    const float maxDelay = 0.02f; // 20ms max delay
    
    for (int channel = 0; channel < buffer.getNumChannels() && channel < chorusBuffer.getNumChannels(); ++channel)
    {
        auto* channelData = buffer.getWritePointer(channel);
        auto* delayData = chorusBuffer.getWritePointer(channel);
        
        for (int i = 0; i < numSamples; ++i)
        {
            const float lfoValue = std::sin(chorusLfoPhase) * depth;
            const float delayTime = (1.0f + lfoValue) * maxDelay * 0.5f;
            const int delaySamples = juce::jlimit(1, delayBufferSize - 1, (int)(delayTime * currentSampleRate));
            const int readPos = (chorusWritePos - delaySamples + delayBufferSize) % delayBufferSize;
            
            const float delayedSample = delayData[readPos];
            delayData[chorusWritePos] = channelData[i];
            
            channelData[i] = juce::jlimit(-1.0f, 1.0f, channelData[i] * 0.7f + delayedSample * 0.3f);
            
            chorusLfoPhase += lfoIncrement;
            if (chorusLfoPhase > 2.0f * juce::MathConstants<float>::pi)
                chorusLfoPhase -= 2.0f * juce::MathConstants<float>::pi;
        }
    }
    
    chorusWritePos = (chorusWritePos + numSamples) % delayBufferSize;
}

void SingleKnobVSTAudioProcessor::applyFlanger(juce::AudioBuffer<float>& buffer, float rate, float depth)
{
    if (currentSampleRate <= 0.0 || flangerBuffer.getNumSamples() == 0)
        return;
        
    const int numSamples = buffer.getNumSamples();
    const int delayBufferSize = flangerBuffer.getNumSamples();
    
    if (delayBufferSize == 0)
        return;
    
    const float lfoIncrement = (rate * 2.0f * juce::MathConstants<float>::pi) / (float)currentSampleRate;
    const float feedback = 0.3f;
    const float maxDelay = 0.01f; // 10ms max delay
    
    for (int channel = 0; channel < buffer.getNumChannels() && channel < flangerBuffer.getNumChannels(); ++channel)
    {
        auto* channelData = buffer.getWritePointer(channel);
        auto* delayData = flangerBuffer.getWritePointer(channel);
        
        for (int i = 0; i < numSamples; ++i)
        {
            const float lfoValue = std::sin(flangerLfoPhase) * depth;
            const float delayTime = (1.0f + lfoValue) * maxDelay * 0.5f;
            const int delaySamples = juce::jlimit(1, delayBufferSize - 1, (int)(delayTime * currentSampleRate));
            const int readPos = (flangerWritePos - delaySamples + delayBufferSize) % delayBufferSize;
            
            const float delayedSample = delayData[readPos];
            delayData[flangerWritePos] = channelData[i] + (delayedSample * feedback);
            
            channelData[i] = juce::jlimit(-1.0f, 1.0f, channelData[i] + delayedSample * 0.7f);
            
            flangerLfoPhase += lfoIncrement;
            if (flangerLfoPhase > 2.0f * juce::MathConstants<float>::pi)
                flangerLfoPhase -= 2.0f * juce::MathConstants<float>::pi;
        }
    }
    
    flangerWritePos = (flangerWritePos + numSamples) % delayBufferSize;
}

void SingleKnobVSTAudioProcessor::applyDistortion(juce::AudioBuffer<float>& buffer, float amount)
{
    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
    {
        auto* channelData = buffer.getWritePointer(channel);
        
        for (int i = 0; i < buffer.getNumSamples(); ++i)
        {
            float sample = channelData[i];
            const float drive = 1.0f + (amount * 15.0f); // Reduced from 20.0f
            sample *= drive;
            
            // Soft clipping with output reduction
            if (sample > 1.0f)
                sample = 1.0f - std::exp(-sample);
            else if (sample < -1.0f)
                sample = -1.0f + std::exp(sample);
            
            // Reduce output to prevent clipping
            channelData[i] = juce::jlimit(-0.9f, 0.9f, sample * (0.7f / drive));
        }
    }
}

void SingleKnobVSTAudioProcessor::applyBitcrush(juce::AudioBuffer<float>& buffer, float bits)
{
    const float step = std::pow(2.0f, bits);
    const float invStep = 1.0f / step;
    
    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
    {
        auto* channelData = buffer.getWritePointer(channel);
        
        for (int i = 0; i < buffer.getNumSamples(); ++i)
        {
            channelData[i] = std::floor(channelData[i] * step) * invStep;
        }
    }
}

void SingleKnobVSTAudioProcessor::applyFilter(juce::AudioBuffer<float>& buffer, float cutoff, float resonance)
{
    if (currentSampleRate <= 0.0)
        return;
        
    filterCoeffs = juce::IIRCoefficients::makeLowPass(currentSampleRate, cutoff, resonance);
    filterL.setCoefficients(filterCoeffs);
    filterR.setCoefficients(filterCoeffs);
    
    if (buffer.getNumChannels() > 0)
        filterL.processSamples(buffer.getWritePointer(0), buffer.getNumSamples());
    if (buffer.getNumChannels() > 1)
        filterR.processSamples(buffer.getWritePointer(1), buffer.getNumSamples());
}

void SingleKnobVSTAudioProcessor::applyPhaser(juce::AudioBuffer<float>& buffer, float rate, float depth)
{
    if (currentSampleRate <= 0.0)
        return;
        
    const int numSamples = buffer.getNumSamples();
    const float lfoIncrement = (rate * 2.0f * juce::MathConstants<float>::pi) / (float)currentSampleRate;
    
    for (int channel = 0; channel < buffer.getNumChannels() && channel < 2; ++channel)
    {
        auto* channelData = buffer.getWritePointer(channel);
        
        for (int i = 0; i < numSamples; ++i)
        {
            const float lfoValue = std::sin(phaserPhase) * depth;
            const float allpassFreq = juce::jlimit(100.0f, 20000.0f, 1000.0f + (lfoValue * 3000.0f));
            
            // Simple allpass filter approximation
            const float normalizedFreq = allpassFreq / (float)currentSampleRate;
            const float tanVal = std::tan(juce::MathConstants<float>::pi * normalizedFreq);
            const float coeff = (1.0f - tanVal) / (1.0f + tanVal);
            
            const float x = channelData[i];
            const float y = coeff * x + phaserLastX[channel] - coeff * phaserLastY[channel];
            
            channelData[i] = juce::jlimit(-1.0f, 1.0f, x + y * 0.4f);
            
            phaserLastX[channel] = x;
            phaserLastY[channel] = y;
            
            phaserPhase += lfoIncrement;
            if (phaserPhase > 2.0f * juce::MathConstants<float>::pi)
                phaserPhase -= 2.0f * juce::MathConstants<float>::pi;
        }
    }
}

void SingleKnobVSTAudioProcessor::applyTremolo(juce::AudioBuffer<float>& buffer, float rate, float depth)
{
    if (currentSampleRate <= 0.0)
        return;
        
    const int numSamples = buffer.getNumSamples();
    const float lfoIncrement = (rate * 2.0f * juce::MathConstants<float>::pi) / (float)currentSampleRate;
    
    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
    {
        auto* channelData = buffer.getWritePointer(channel);
        
        for (int i = 0; i < numSamples; ++i)
        {
            const float lfoValue = (std::sin(lfoPhase) + 1.0f) * 0.5f; // 0 to 1
            const float gain = 1.0f - (depth * lfoValue);
            channelData[i] *= gain;
            
            lfoPhase += lfoIncrement;
            if (lfoPhase > 2.0f * juce::MathConstants<float>::pi)
                lfoPhase -= 2.0f * juce::MathConstants<float>::pi;
        }
    }
}

void SingleKnobVSTAudioProcessor::applyRingMod(juce::AudioBuffer<float>& buffer, float frequency)
{
    if (currentSampleRate <= 0.0)
        return;
        
    const int numSamples = buffer.getNumSamples();
    const float phaseIncrement = (frequency * 2.0f * juce::MathConstants<float>::pi) / (float)currentSampleRate;
    
    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
    {
        auto* channelData = buffer.getWritePointer(channel);
        
        for (int i = 0; i < numSamples; ++i)
        {
            const float modulator = std::sin(ringModPhase);
            channelData[i] = juce::jlimit(-1.0f, 1.0f, channelData[i] * modulator * 0.8f);
            
            ringModPhase += phaseIncrement;
            if (ringModPhase > 2.0f * juce::MathConstants<float>::pi)
                ringModPhase -= 2.0f * juce::MathConstants<float>::pi;
        }
    }
}

//==============================================================================
// This creates new instances of the plugin..
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SingleKnobVSTAudioProcessor();
}

