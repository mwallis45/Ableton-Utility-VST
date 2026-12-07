/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin processor.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
struct ChainSettings {
    bool leftPhaseToggle{ false };
    bool rightPhaseToggle{ false };
    int routingControlDropDown{ 1 };
    int widthDial{ 100 };
    bool monoToggle{ false };
    bool bassMonoToggle{ false };
    float bassFrequencySlider{ 120.0f };
    bool bassMonoListenerToggle{ false };
    float gainDial{ 0.0f };
    float panDial{ 0.0f };
    bool muteToggle{ false };
    bool dcToggle{ false };
};
ChainSettings getChainSetting(juce::AudioProcessorValueTreeState& apvts);

//==============================================================================
/**
*/
class AbletonUtilityAudioProcessor  : public juce::AudioProcessor
{
public:
    //==============================================================================
    AbletonUtilityAudioProcessor();
    ~AbletonUtilityAudioProcessor() override;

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

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    juce::AudioProcessorValueTreeState apvts{ *this, nullptr, "Parameters", createParameterLayout() };

private:
    juce::AudioBuffer<float> stereoScratch;
    juce::AudioBuffer<float> tempOldBuffer;
    juce::AudioBuffer<float> tempNewBuffer;

    juce::dsp::FirstOrderTPTFilter<float> onePole;
    juce::dsp::FirstOrderTPTFilter<float> onePoleDC;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> leftGainSmoother;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> rightGainSmoother;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> widthSmoother;

    int previousRouting = 1;
    int currentRouting = 1;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> routingFade;

    //==============================================================================
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AbletonUtilityAudioProcessor)
};
