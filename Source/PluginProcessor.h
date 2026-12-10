#pragma once
#include <JuceHeader.h>
#include "DreamEngine.h"
#include "FactoryPresets.h"

class DreamProcessor final : public juce::AudioProcessor
{
public:
    DreamProcessor();
    ~DreamProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override                             { return true; }
    const juce::String getName() const override                 { return "DREAM ROOM"; }
    bool acceptsMidi() const override                           { return false; }
    bool producesMidi() const override                          { return false; }
    bool isMidiEffect() const override                          { return false; }
    double getTailLengthSeconds() const override                { return 32.0; }

    static constexpr int numPrograms = (int) (sizeof (factoryPresets) / sizeof (factoryPresets[0]));

    int getNumPrograms() override                               { return numPrograms; }
    int getCurrentProgram() override                            { return program.load(); }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override  {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    /** Returns the full preset state as XML. Includes the factory program index so
        that the Copy button and saved user presets restore the same slot. */
    std::unique_ptr<juce::XmlElement> createStateXml();

    bool modified() const;

    juce::UndoManager undo;
    juce::AudioProcessorValueTreeState state;
    std::atomic<float> motion { 0.0f };
    std::array<std::atomic<float>, 512> scope {};
    std::atomic<unsigned> scopePos { 0 };
    std::atomic<double> activeRate { 48000.0 };

    juce::AudioProcessorParameter* getBypassParameter() const override
    {
        return state.getParameter ("bypass");
    }

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout makeLayout();

    dream::Engine engine;
    std::array<std::atomic<float>*, dream::Count> params {};
    std::atomic<int> program { 0 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DreamProcessor)
};
