/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin editor.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "AbletonStyle.h"

//==============================================================================
/**
*/
class AbletonUtilityAudioProcessorEditor  : public juce::AudioProcessorEditor
{
public:
    AbletonUtilityAudioProcessorEditor (AbletonUtilityAudioProcessor&);
    ~AbletonUtilityAudioProcessorEditor() override;

    //==============================================================================
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    // This reference is provided as a quick way for your editor to
    // access the processor object that created it.
    AbletonUtilityAudioProcessor& audioProcessor;

    juce::DefaultAbletonStyle abletonStyle;
    juce::AbletonListenButton preListenStyle;
    juce::AbletonTextSlider textSliderStyle;
    juce::AbletonPanSlider panSliderStyle;

    juce::ToggleButton leftPhaseToggle;
    juce::ToggleButton rightPhaseToggle;
    juce::ComboBox routingControlDropDown;
    juce::Slider widthDial;
    juce::ToggleButton monoToggle;
    juce::ToggleButton bassMonoToggle;
    juce::Slider bassFrequencySlider;
    juce::ToggleButton bassListenToggle;
    juce::Slider gainSlider;
    juce::Slider panSlider;
    juce::ToggleButton muteToggle;
    juce::ToggleButton dcToggle;

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using BoxAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    std::unique_ptr<ButtonAttachment> leftPhaseToggleAttachment;
    std::unique_ptr<ButtonAttachment> rightPhaseToggleAttachment;
    std::unique_ptr<BoxAttachment> routingControlDropDownAttachment;
    std::unique_ptr<SliderAttachment> widthDialAttachment;
    std::unique_ptr<ButtonAttachment> monoToggleAttachment;
    std::unique_ptr<ButtonAttachment> bassMonoToggleAttachment;
    std::unique_ptr<SliderAttachment> bassFrequencySliderAttachment;
    std::unique_ptr<ButtonAttachment> bassListenToggleAttachment;
    std::unique_ptr<SliderAttachment> gainSliderAttachment;
    std::unique_ptr<SliderAttachment> panSliderAttachment;
    std::unique_ptr<ButtonAttachment> muteToggleAttachment;
    std::unique_ptr<ButtonAttachment> dcToggleAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AbletonUtilityAudioProcessorEditor)
};
