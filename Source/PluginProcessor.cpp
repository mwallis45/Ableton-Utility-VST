/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin processor.

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
AbletonUtilityAudioProcessor::AbletonUtilityAudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
     : AudioProcessor (BusesProperties()
                     #if ! JucePlugin_IsMidiEffect
                      #if ! JucePlugin_IsSynth
                       .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                      #endif
                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
                     #endif
                       )
#endif
{
}

AbletonUtilityAudioProcessor::~AbletonUtilityAudioProcessor()
{
}

//==============================================================================
const juce::String AbletonUtilityAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool AbletonUtilityAudioProcessor::acceptsMidi() const
{
   #if JucePlugin_WantsMidiInput
    return true;
   #else
    return false;
   #endif
}

bool AbletonUtilityAudioProcessor::producesMidi() const
{
   #if JucePlugin_ProducesMidiOutput
    return true;
   #else
    return false;
   #endif
}

bool AbletonUtilityAudioProcessor::isMidiEffect() const
{
   #if JucePlugin_IsMidiEffect
    return true;
   #else
    return false;
   #endif
}

double AbletonUtilityAudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int AbletonUtilityAudioProcessor::getNumPrograms()
{
    return 1;   // NB: some hosts don't cope very well if you tell them there are 0 programs,
                // so this should be at least 1, even if you're not really implementing programs.
}

int AbletonUtilityAudioProcessor::getCurrentProgram()
{
    return 0;
}

void AbletonUtilityAudioProcessor::setCurrentProgram (int index)
{
}

const juce::String AbletonUtilityAudioProcessor::getProgramName (int index)
{
    return {};
}

void AbletonUtilityAudioProcessor::changeProgramName (int index, const juce::String& newName)
{
}

//==============================================================================
void AbletonUtilityAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    stereoScratch.setSize(2, samplesPerBlock, false, false, true);
    tempOldBuffer.setSize(2, samplesPerBlock, false, false, true);
    tempNewBuffer.setSize(2, samplesPerBlock, false, false, true);

    juce::dsp::ProcessSpec spec{};
    spec.maximumBlockSize = samplesPerBlock;
    spec.numChannels = 2; // stereo signal
    spec.sampleRate = sampleRate;

    onePole.prepare(spec);
    onePole.setType(juce::dsp::FirstOrderTPTFilter<float>::Type::lowpass);
    onePole.setCutoffFrequency(120.0f);

    onePoleDC.prepare(spec);
    onePoleDC.setType(juce::dsp::FirstOrderTPTFilter<float>::Type::highpass);
    onePoleDC.setCutoffFrequency(10.0f);

    leftGainSmoother.reset(sampleRate, 0.02);
    rightGainSmoother.reset(sampleRate, 0.02);
    widthSmoother.reset(sampleRate, 0.02);

}

void AbletonUtilityAudioProcessor::releaseResources()
{
    // When playback stops, you can use this as an opportunity to free up any
    // spare memory, etc.
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool AbletonUtilityAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
  #if JucePlugin_IsMidiEffect
    juce::ignoreUnused (layouts);
    return true;
  #else
    // This is the place where you check if the layout is supported.
    // In this template code we only support mono or stereo.
    // Some plugin hosts, such as certain GarageBand versions, will only
    // load plugins that support stereo bus layouts.
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    // This checks if the input layout matches the output layout
   #if ! JucePlugin_IsSynth
    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;
   #endif

    return true;
  #endif
}
#endif

void AbletonUtilityAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    auto totalNumInputChannels  = getTotalNumInputChannels();
    auto totalNumOutputChannels = getTotalNumOutputChannels();
    auto chainSettings = getChainSetting(apvts);

    // Mute
    if (chainSettings.muteToggle) {
        buffer.clear();
        return;
    }

    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear(i, 0, buffer.getNumSamples());

    const int numSamples = buffer.getNumSamples();
    onePole.setCutoffFrequency(chainSettings.bassFrequencySlider);

    float* leftChannel = nullptr;
    float* rightChannel = nullptr;

    if (totalNumInputChannels == 1) {
        stereoScratch.copyFrom(0, 0, buffer, 0, 0, numSamples);
        stereoScratch.copyFrom(1, 0, buffer, 0, 0, numSamples);

        leftChannel = stereoScratch.getWritePointer(0);
        rightChannel = stereoScratch.getWritePointer(1);
    }
    else
    {
        // Stereo Input
        leftChannel = buffer.getWritePointer(0);
        rightChannel = buffer.getWritePointer(1);
    }

    // Input Chain
    // Phase Change
    if (chainSettings.leftPhaseToggle) {
        juce::FloatVectorOperations::multiply(leftChannel, -1.0f, numSamples);
    }
    if (chainSettings.rightPhaseToggle) {
        juce::FloatVectorOperations::multiply(rightChannel, -1.0f, numSamples);
    }

    int newRoutings = chainSettings.routingControlDropDown;
    if (newRoutings != currentRouting) {
        previousRouting = currentRouting;
        currentRouting = newRoutings;
        routingFade.reset(getSampleRate(), 0.015);
        routingFade.setCurrentAndTargetValue(0.0f);
        routingFade.setTargetValue(1.0f);
    }

    auto applyRouting = [](juce::AudioBuffer<float>& targetBuffer, int routingMode, int sample) {
        auto* left = targetBuffer.getWritePointer(0);
        auto* right = targetBuffer.getWritePointer(1);

        // Routing Control
        switch (routingMode) {
        case 0: // LEFT
            juce::FloatVectorOperations::copy(right, left, sample);
            break;
        case 1: // Stereo
            break;
        case 2: // RIGHT
            juce::FloatVectorOperations::copy(left, right, sample);
            break;
        case 3: // Swap
            for (int i = 0; i < sample; ++i) {
                std::swap(left[i], right[i]);
            }
            break;
        default:
            break;
        }
    };

    if (routingFade.isSmoothing()) {
        tempOldBuffer.copyFrom(0, 0, leftChannel, numSamples);
        tempOldBuffer.copyFrom(1, 0, rightChannel, numSamples);
        tempNewBuffer.copyFrom(0, 0, leftChannel, numSamples);
        tempNewBuffer.copyFrom(1, 0, rightChannel, numSamples);

        applyRouting(tempOldBuffer, previousRouting, numSamples);
        applyRouting(tempNewBuffer, currentRouting, numSamples);

        const auto* oldLeft = tempOldBuffer.getReadPointer(0);
        const auto* oldRight = tempOldBuffer.getReadPointer(1);
        const auto* newLeft = tempOldBuffer.getReadPointer(0);
        const auto* newRight = tempOldBuffer.getReadPointer(1);

        for (int i = 0; i < numSamples; ++i) {
            float fade = routingFade.getNextValue();
            float fadeOut = std::cos(fade * juce::MathConstants<float>::halfPi);
            float fadeIn = std::sin(fade * juce::MathConstants<float>::halfPi);

            leftChannel[i] = (oldLeft[i] * fadeOut) + (newLeft[i] * fadeIn);
            rightChannel[i] = (oldRight[i] * fadeOut) + (newRight[i] * fadeIn);
        }
    }
    else
    {
        switch (currentRouting) {
        case 0: // Left
            juce::FloatVectorOperations::copy(rightChannel, leftChannel, numSamples);
            break;
        case 1: // Stereo
            // Keep both the same
            break;
        case 2: // Right
            juce::FloatVectorOperations::copy(leftChannel, rightChannel, numSamples);
            break;
        case 3: // Swap
            for (int i = 0; i < numSamples; ++i) {
                std::swap(leftChannel[i], rightChannel[i]);
            }
            break;
        default:
            break;
        }
    }

    // Width, Gain and Pan
    float width = chainSettings.widthDial / 100.0f;
    float gain = juce::Decibels::decibelsToGain(chainSettings.gainDial, -100.0f);

    float normPan = ((chainSettings.panDial / 50.0f) + 1.0f) * 0.5f; // [-50, 50] -> [0., 1.]
    float angle = normPan * juce::MathConstants<float>::halfPi;

    widthSmoother.setTargetValue(width);
    // Pan + Gain
    leftGainSmoother.setTargetValue(gain * std::cos(angle));
    rightGainSmoother.setTargetValue(gain* std::sin(angle));

    for (int i = 0; i < numSamples; ++i) {
        float currentWidth = widthSmoother.getNextValue();
        float currentLeftGain = leftGainSmoother.getNextValue();
        float currentRightGain = rightGainSmoother.getNextValue();

        float left = leftChannel[i];
        float right = rightChannel[i];

        float mid = 0.5f * (left + right);
        float side = 0.5f * (left - right);

        if (chainSettings.bassMonoToggle) {
            // Mono Bass
            float sideLow = onePole.processSample(0, side);

            // Bass Listen
            if (chainSettings.bassMonoListenerToggle) {
                leftChannel[i] = sideLow;
                rightChannel[i] = sideLow;
                continue;
            }
            side -= sideLow;
        }

        if (chainSettings.monoToggle) {
            // Mono
            side = 0.0f;
        }
        else
        {
            side *= currentWidth;
        }

        left = mid + side;
        right = mid - side;

        // Gain + Pan
        left = left * currentLeftGain;
        right = right * currentRightGain;

        // DC Offset
        if (chainSettings.dcToggle) {
            left = onePoleDC.processSample(0, left);
            right = onePoleDC.processSample(0, right);
        }

        leftChannel[i] = left;
        rightChannel[i] = right;
    }
}

//==============================================================================
bool AbletonUtilityAudioProcessor::hasEditor() const
{
    return true; // (change this to false if you choose to not supply an editor)
}

juce::AudioProcessorEditor* AbletonUtilityAudioProcessor::createEditor()
{
    return new AbletonUtilityAudioProcessorEditor (*this);
}

//==============================================================================
void AbletonUtilityAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    // You should use this method to store your parameters in the memory block.
    // You could do that either as raw data, or use the XML or ValueTree classes
    // as intermediaries to make it easy to save and load complex data.

    juce::MemoryOutputStream mos(destData, true);
    apvts.state.writeToStream(mos);
}

void AbletonUtilityAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    // You should use this method to restore your parameters from this memory block,
    // whose contents will have been created by the getStateInformation() call.
    auto tree = juce::ValueTree::readFromData(data, sizeInBytes);
    if (tree.isValid()) {
        apvts.replaceState(tree);
    }
}

ChainSettings getChainSetting(juce::AudioProcessorValueTreeState& apvts) {
    ChainSettings settings;

    settings.leftPhaseToggle = apvts.getRawParameterValue("LEFT_PHASE")->load();
    settings.rightPhaseToggle = apvts.getRawParameterValue("RIGHT_PHASE")->load();
    settings.routingControlDropDown = apvts.getRawParameterValue("ROUTING")->load();
    settings.widthDial = apvts.getRawParameterValue("WIDTH")->load();
    settings.monoToggle = apvts.getRawParameterValue("MONO")->load();
    settings.bassMonoToggle = apvts.getRawParameterValue("BASS_MONO")->load();
    settings.bassFrequencySlider = apvts.getRawParameterValue("BASS_FREQ")->load();
    settings.bassMonoListenerToggle = apvts.getRawParameterValue("BASS_MONO_LIS")->load();
    settings.gainDial = apvts.getRawParameterValue("GAIN")->load();
    settings.panDial = apvts.getRawParameterValue("PAN")->load();
    settings.muteToggle = apvts.getRawParameterValue("MUTE")->load();
    settings.dcToggle = apvts.getRawParameterValue("DC")->load();

    return settings;
}

juce::AudioProcessorValueTreeState::ParameterLayout AbletonUtilityAudioProcessor::createParameterLayout() {
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    
    // input Chain
    // Left Phase - Toggle
    layout.add(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID("LEFT_PHASE", 1), "Left Phase Toggle", false
    ));

    // Right Phase - Toggle
    layout.add(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID("RIGHT_PHASE", 1), "Right Phase Toggle", false
    ));

    // Routing Control - Drop down [Left, Stereo, Right, Swap]
    layout.add(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID("ROUTING", 1), "Routing Control",
        juce::StringArray{ "Left", "Stereo", "Right", "Swap"}, 1
    ));

    // Width - Dial [0%, 400%]
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("WIDTH", 1), "Width",
        juce::NormalisableRange<float>(0.0f, 400.0f, 1.0f, 0.5f), 100.0f
    ));

    // Mono - Toggle
    layout.add(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID("MONO", 1), "Mono", false
    ));

    // Bass Mono - Toggle
    layout.add(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID("BASS_MONO", 1), "Bass Mono", false
    ));

    // Bass Mono Frequency - Slider [50Hz, 500Hz]
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("BASS_FREQ", 1), "Bass Mono Frequency", 50.0f, 500.0f, 120.0f
    ));

    // Listen Bass Mono - Toggle
    layout.add(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID("BASS_MONO_LIS", 1), "Bass Mono Listening", false
    ));

    // Output Chain
    // Gain - Dial [-70 dB, 35 dB]
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("GAIN", 1), "Gain",
        juce::NormalisableRange<float>(-70.0f, 35.0f, 1.0f, 1.7095113f), 0.0f
    ));

    // Pan - Dial [50L, 50R]
    layout.add(std::make_unique<juce::AudioParameterInt>(
        juce::ParameterID("PAN", 1), "Pan", -50, 50, 0
    ));

    // Mute - Toggle
    layout.add(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID("MUTE", 1), "Mute", false
    ));

    // DC - Toggle
    layout.add(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID("DC", 1), "DC Off Set", false
    ));

    return layout;
}

//==============================================================================
// This creates new instances of the plugin..
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AbletonUtilityAudioProcessor();
}
