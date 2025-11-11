#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>

//==============================================================================
/**
*/
class SingleKnobVSTAudioProcessor  : public juce::AudioProcessor
{
public:
    //==============================================================================
    SingleKnobVSTAudioProcessor();
    ~SingleKnobVSTAudioProcessor() override;

    //==============================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

   #ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
   #endif

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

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
    juce::AudioProcessorValueTreeState& getValueTreeState() { return parameters; }
    
    // Get current effect name based on knob value
    juce::String getCurrentEffectName() const;
    
    // Audio level monitoring for waveform visualization
    float getCurrentLevel() const { return currentLevel.load(); }
    juce::Array<float> getWaveformData() const 
    { 
        const juce::ScopedLock lock(waveformLock);
        return waveformData; 
    }

private:
    //==============================================================================
    juce::AudioProcessorValueTreeState parameters;
    std::atomic<float>* knobValue = nullptr;
    
    // Effect processing variables
    double currentSampleRate = 44100.0;
    
    // Delay effect
    juce::AudioBuffer<float> delayBuffer;
    int delayWritePosition = 0;
    
    // Reverb
    juce::dsp::Reverb reverb;
    juce::dsp::Reverb::Parameters reverbParams;
    
    // LFO for modulation effects
    float lfoPhase = 0.0f;
    float lfoPhaseIncrement = 0.0f;
    
    // Distortion
    float distortionAmount = 0.0f;
    
    // Filter
    juce::IIRFilter filterL, filterR;
    juce::IIRCoefficients filterCoeffs;
    
    // Bitcrusher
    float bitcrushBits = 16.0f;
    
    // Phaser
    float phaserPhase = 0.0f;
    float phaserFeedback = 0.0f;
    juce::AudioBuffer<float> phaserBuffer;
    float phaserLastX[2] = {0.0f, 0.0f};
    float phaserLastY[2] = {0.0f, 0.0f};
    
    // Chorus
    juce::AudioBuffer<float> chorusBuffer;
    int chorusWritePos = 0;
    float chorusLfoPhase = 0.0f;
    
    // Flanger
    juce::AudioBuffer<float> flangerBuffer;
    int flangerWritePos = 0;
    float flangerLfoPhase = 0.0f;
    
    // Ring Modulator
    float ringModPhase = 0.0f;
    
    // Waveform visualization data
    std::atomic<float> currentLevel{0.0f};
    juce::Array<float> waveformData;
    static constexpr int waveformSize = 128;
    juce::AbstractFifo waveformFifo{waveformSize};
    juce::Array<float> waveformBuffer;
    juce::CriticalSection waveformLock; // Thread safety for waveform data
    
    // Helper functions
    void applyDelay(juce::AudioBuffer<float>& buffer, float delayTime, float feedback);
    void applyReverb(juce::AudioBuffer<float>& buffer);
    void applyChorus(juce::AudioBuffer<float>& buffer, float rate, float depth);
    void applyFlanger(juce::AudioBuffer<float>& buffer, float rate, float depth);
    void applyDistortion(juce::AudioBuffer<float>& buffer, float amount);
    void applyBitcrush(juce::AudioBuffer<float>& buffer, float bits);
    void applyFilter(juce::AudioBuffer<float>& buffer, float cutoff, float resonance);
    void applyPhaser(juce::AudioBuffer<float>& buffer, float rate, float depth);
    void applyTremolo(juce::AudioBuffer<float>& buffer, float rate, float depth);
    void applyRingMod(juce::AudioBuffer<float>& buffer, float frequency);
    int getCurrentEffectIndex() const;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SingleKnobVSTAudioProcessor)
};

