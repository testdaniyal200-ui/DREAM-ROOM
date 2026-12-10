#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    constexpr int maxStateBytes = 4 * 1024 * 1024;
}

juce::AudioProcessorValueTreeState::ParameterLayout DreamProcessor::makeLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    for (const auto& spec : dream::specs)
    {
        const juce::String id (spec.id);

        if (id == "bypass")
        {
            layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { id, 1 },
                                                                   spec.name, false));
        }
        else
        {
            // Frequencies feel much better on a logarithmic control, everything
            // else is linear with the step size declared by the DSP parameter table.
            juce::NormalisableRange<float> range (spec.lo, spec.hi, spec.step);

            if (id == "low" || id == "high")
                range.setSkewForCentre (std::sqrt (spec.lo * spec.hi));

            layout.add (std::make_unique<juce::AudioParameterFloat> (
                juce::ParameterID { id, 1 }, spec.name, range, spec.def,
                juce::AudioParameterFloatAttributes().withLabel (spec.unit)));
        }
    }

    return layout;
}

DreamProcessor::DreamProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      state (*this, &undo, "DREAM_ROOM_STATE", makeLayout())
{
    for (size_t i = 0; i < params.size(); ++i)
        params[i] = state.getRawParameterValue (dream::specs[i].id);

    for (auto& value : scope)
        value.store (0.0f);
}

void DreamProcessor::prepareToPlay (double sampleRate, int)
{
    activeRate.store (sampleRate);
    engine.prepare (sampleRate);

    dream::Values values;

    for (size_t i = 0; i < values.size(); ++i)
        values[i] = params[i] != nullptr ? params[i]->load() : dream::specs[i].def;

    engine.set (values);
    engine.reset();

    scopePos.store (0);
    for (auto& value : scope)
        value.store (0.0f);
}

bool DreamProcessor::isBusesLayoutSupported (const BusesLayout& layout) const
{
    const auto input  = layout.getMainInputChannelSet();
    const auto output = layout.getMainOutputChannelSet();

    if (input != output)
        return false;

    return input == juce::AudioChannelSet::mono()
        || input == juce::AudioChannelSet::stereo();
}

void DreamProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    juce::ignoreUnused (midi);

    const int numSamples = buffer.getNumSamples();

    if (buffer.getNumChannels() == 0 || numSamples == 0)
        return;

    dream::Values values;

    for (size_t i = 0; i < values.size(); ++i)
        values[i] = params[i] != nullptr ? params[i]->load (std::memory_order_relaxed)
                                         : dream::specs[i].def;

    engine.set (values);

    auto* left  = buffer.getWritePointer (0);
    auto* right = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;

    unsigned pos = scopePos.load (std::memory_order_relaxed);

    for (int i = 0; i < numSamples; ++i)
    {
        float a = left[i];
        float b = right != nullptr ? right[i] : a;

        engine.process (a, b);

        if (right != nullptr)
        {
            left[i]  = a;
            right[i] = b;
        }
        else
        {
            left[i] = (a + b) * 0.5f;
        }

        scope[pos++ & 511u].store ((a + b) * 0.5f, std::memory_order_relaxed);
    }

    scopePos.store (pos, std::memory_order_release);
    motion.store (engine.modulation(), std::memory_order_relaxed);
}

void DreamProcessor::setCurrentProgram (int index)
{
    if (index < 0 || index >= numPrograms)
        return;

    program.store (index);

    for (size_t i = 0; i < dream::Count; ++i)
    {
        if (auto* parameter = state.getParameter (dream::specs[i].id))
            parameter->setValueNotifyingHost (parameter->convertTo0to1 (factoryPresets[index].values[i]));
    }

    if (juce::MessageManager::existsAndIsCurrentThread())
        updateHostDisplay();
}

const juce::String DreamProcessor::getProgramName (int index)
{
    return juce::isPositiveAndBelow (index, numPrograms) ? juce::String (factoryPresets[index].name)
                                                         : juce::String();
}

bool DreamProcessor::modified() const
{
    const int index = juce::jlimit (0, numPrograms - 1, program.load());

    for (size_t i = 0; i < dream::Count; ++i)
    {
        if (juce::String (dream::specs[i].id) == "bypass")
            continue;

        const float current  = params[i] != nullptr ? params[i]->load() : dream::specs[i].def;
        const float expected = factoryPresets[index].values[i];
        const float tolerance = std::max (dream::specs[i].step * 0.6f, 1.0e-4f);

        if (std::abs (current - expected) > tolerance)
            return true;
    }

    return false;
}

std::unique_ptr<juce::XmlElement> DreamProcessor::createStateXml()
{
    auto tree = state.copyState();
    tree.setProperty ("program", program.load(), nullptr);
    tree.setProperty ("stateVersion", 1, nullptr);
    return tree.createXml();
}

void DreamProcessor::getStateInformation (juce::MemoryBlock& destination)
{
    if (auto xml = createStateXml())
        copyXmlToBinary (*xml, destination);
}

void DreamProcessor::setStateInformation (const void* data, int size)
{
    if (data == nullptr || size <= 0 || size > maxStateBytes)
        return;

    auto xml = getXmlFromBinary (data, size);

    if (xml == nullptr || ! xml->hasTagName (state.state.getType()))
        return;

    auto tree = juce::ValueTree::fromXml (*xml);

    if (! tree.isValid())
        return;

    program.store (juce::jlimit (0, numPrograms - 1, (int) tree.getProperty ("program", 0)));
    state.replaceState (tree);

    if (juce::MessageManager::existsAndIsCurrentThread())
        updateHostDisplay();
}

juce::AudioProcessorEditor* DreamProcessor::createEditor()
{
    return new DreamEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new DreamProcessor();
}
