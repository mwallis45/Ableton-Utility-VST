/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin editor.

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "AbletonStyle.h"

//==============================================================================
AbletonUtilityAudioProcessorEditor::AbletonUtilityAudioProcessorEditor (AbletonUtilityAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    setSize (140, 170);
    setLookAndFeel(&abletonStyle);

    // leftPhaseToggle
    leftPhaseToggle.setButtonText("L");
    leftPhaseToggle.setLookAndFeel(&abletonStyle);
    addAndMakeVisible(leftPhaseToggle);

    leftPhaseToggleAttachment = std::make_unique<ButtonAttachment>(audioProcessor.apvts, "LEFT_PHASE", leftPhaseToggle);

    // rightPhaseToggle
    rightPhaseToggle.setButtonText("R");
    rightPhaseToggle.setLookAndFeel(&abletonStyle);
    addAndMakeVisible(rightPhaseToggle);

    rightPhaseToggleAttachment = std::make_unique<ButtonAttachment>(audioProcessor.apvts, "RIGHT_PHASE", rightPhaseToggle);

    // routingControl
    routingControlDropDown.setLookAndFeel(&abletonStyle);
    addAndMakeVisible(routingControlDropDown);

    if (auto* choiceParam = dynamic_cast<juce::AudioParameterChoice*>(audioProcessor.apvts.getParameter("ROUTING"))) {
        routingControlDropDown.addItemList(choiceParam->choices, 1);
    }

    routingControlDropDownAttachment = std::make_unique<BoxAttachment>(audioProcessor.apvts, "ROUTING", routingControlDropDown);

    // widthDial
    widthDial.setName("Width");
    widthDial.setSliderStyle(juce::Slider::SliderStyle::RotaryHorizontalVerticalDrag);
    widthDial.setTextBoxStyle(juce::Slider::NoTextBox, true, 0.0f, 0.0f);
    widthDial.setTextValueSuffix(" %");
    widthDial.setLookAndFeel(&panSliderStyle);
    addAndMakeVisible(widthDial);

    widthDialAttachment = std::make_unique<SliderAttachment>(audioProcessor.apvts, "WIDTH", widthDial);

    // monoToggle
    monoToggle.setButtonText("Mono");
    monoToggle.setLookAndFeel(&abletonStyle);
    addAndMakeVisible(monoToggle);

    monoToggleAttachment = std::make_unique<ButtonAttachment>(audioProcessor.apvts, "MONO", monoToggle);

    // bassMonoToggle
    bassMonoToggle.setButtonText("Bass Mono");
    bassMonoToggle.setLookAndFeel(&abletonStyle);
    addAndMakeVisible(bassMonoToggle);

    bassMonoToggleAttachment = std::make_unique<ButtonAttachment>(audioProcessor.apvts, "BASS_MONO", bassMonoToggle);

    // bassFrequencySlider
    bassFrequencySlider.setSliderStyle(juce::Slider::SliderStyle::RotaryHorizontalVerticalDrag);
    bassFrequencySlider.setTextBoxStyle(juce::Slider::NoTextBox, true, 0.0f, 0.0f);
    bassFrequencySlider.setLookAndFeel(&textSliderStyle);
    addAndMakeVisible(bassFrequencySlider);

    bassFrequencySliderAttachment = std::make_unique<SliderAttachment>(audioProcessor.apvts, "BASS_FREQ", bassFrequencySlider);

    // bassListenToggle
    bassListenToggle.setButtonText("H");
    bassListenToggle.setLookAndFeel(&preListenStyle);
    addAndMakeVisible(bassListenToggle);

    bassListenToggleAttachment = std::make_unique<ButtonAttachment>(audioProcessor.apvts, "BASS_MONO_LIS", bassListenToggle);

    // gainSlider
    gainSlider.setName("Gain");
    gainSlider.setSliderStyle(juce::Slider::SliderStyle::RotaryHorizontalVerticalDrag);
    gainSlider.setTextBoxStyle(juce::Slider::NoTextBox, true, 0.0f, 0.0f);
    gainSlider.setTextValueSuffix(" dB");
    gainSlider.setLookAndFeel(&panSliderStyle);
    addAndMakeVisible(gainSlider);

    gainSliderAttachment = std::make_unique<SliderAttachment>(audioProcessor.apvts, "GAIN", gainSlider);

    // panSlider
    panSlider.setName("Balance");
    panSlider.setSliderStyle(juce::Slider::SliderStyle::RotaryHorizontalVerticalDrag);
    panSlider.setTextBoxStyle(juce::Slider::NoTextBox, true, 0.0f, 0.0f);
    panSlider.setLookAndFeel(&panSliderStyle);
    addAndMakeVisible(panSlider);

    panSliderAttachment = std::make_unique<SliderAttachment>(audioProcessor.apvts, "PAN", panSlider);

    // muteToggle
    muteToggle.setButtonText("Mute");
    muteToggle.setLookAndFeel(&abletonStyle);
    muteToggle.setColour(juce::DefaultAbletonStyle::controlOn, findColour(juce::DefaultAbletonStyle::controlOnVariant2));
    addAndMakeVisible(muteToggle);

    muteToggleAttachment = std::make_unique<ButtonAttachment>(audioProcessor.apvts, "MUTE", muteToggle);

    // dcToggle
    dcToggle.setButtonText("DC");
    dcToggle.setLookAndFeel(&abletonStyle);
    dcToggle.setColour(juce::DefaultAbletonStyle::controlOn, findColour(juce::DefaultAbletonStyle::controlOnVariant2));
    addAndMakeVisible(dcToggle);

    dcToggleAttachment = std::make_unique<ButtonAttachment>(audioProcessor.apvts, "DC", dcToggle);

}

AbletonUtilityAudioProcessorEditor::~AbletonUtilityAudioProcessorEditor()
{
}

//==============================================================================
void AbletonUtilityAudioProcessorEditor::paint (juce::Graphics& g)
{
    // (Our component is opaque, so we must completely fill the background with a solid colour)
    g.fillAll (getLookAndFeel().findColour (juce::DefaultAbletonStyle::desktop));
    
    g.setColour(getLookAndFeel().findColour(juce::DefaultAbletonStyle::lcdLine));
    g.fillRect(70, 5, 1, 75);
    g.fillRect(70, 90, 1, 75);

    g.setColour(getLookAndFeel().findColour(juce::DefaultAbletonStyle::textIconOff));
    g.setFont(juce::FontOptions(12.0f, juce::Font::plain));
    g.drawText("Input", 7, 2, 50, 10, juce::Justification::centred);
    g.drawText("Output", 79, 2, 50, 10, juce::Justification::centred);

}

void AbletonUtilityAudioProcessorEditor::resized()
{
    auto bounds = getLocalBounds();
    auto inputArea = bounds.removeFromLeft(bounds.getWidth() * 0.5);
    // outputArea = bounds right

    // Input Area Selections
    inputArea.reduce(6, 0);
    auto textArea = inputArea.removeFromTop(20);
    auto phiButtonsArea = inputArea.removeFromTop(12);
    auto paddingAreaOne = inputArea.removeFromTop(3);
    auto dropDownArea = inputArea.removeFromTop(14);
    auto paddingAreaEight = inputArea.removeFromTop(10);
    auto widthDialArea = inputArea.removeFromTop(52);
    auto monoButtonArea = inputArea.removeFromTop(13);
    auto paddingAreaTwo = inputArea.removeFromTop(9);
    auto bassMonoArea = inputArea.removeFromTop(13);
    auto paddingAreaThree = inputArea.removeFromTop(2);
    auto bassArea = inputArea.removeFromTop(14);
    
    // Output Area Selections
    bounds.reduce(8, 0);
    auto textAreaTwo = bounds.removeFromTop(20);
    auto gainPaddingAreaNine = bounds.removeFromTop(10);
    auto gainArea = bounds.removeFromTop(52);
    auto gainPaddingAreaTen = bounds.removeFromTop(10);
    auto panArea = bounds.removeFromTop(52);
    auto paddingAreaFour = bounds.removeFromTop(6);
    auto muteArea = bounds.removeFromTop(13);

    // Input Area
    leftPhaseToggle.setBounds(phiButtonsArea.removeFromLeft(26));
    auto paddingAreaFive = phiButtonsArea.removeFromLeft(3);
    rightPhaseToggle.setBounds(phiButtonsArea);

    routingControlDropDown.setBounds(dropDownArea);

    widthDial.setBounds(widthDialArea);

    monoToggle.setBounds(monoButtonArea);

    bassMonoToggle.setBounds(bassMonoArea);

    bassFrequencySlider.setBounds(bassArea.removeFromLeft(40));
    auto paddingAreaSix = bassArea.removeFromLeft(3);
    bassListenToggle.setBounds(bassArea);

    // Output Area
    gainSlider.setBounds(gainArea);
    panSlider.setBounds(panArea);

    muteToggle.setBounds(muteArea.removeFromLeft(30));
    auto paddingAreaSeven = muteArea.removeFromLeft(3);
    dcToggle.setBounds(muteArea);
}
