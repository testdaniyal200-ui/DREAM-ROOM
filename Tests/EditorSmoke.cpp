#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "PluginEditor.h"

#include <iostream>
#include <utility>

/**
    Creates the real DREAM ROOM editor, resizes it and renders it offscreen.

    This is a Windows CI smoke test: pluginval is run with --skip-gui-tests, so
    without it an editor that crashes on creation (for example a component that
    is not owned by the editor) would only be found by a user opening the
    plug-in in a DAW. FL Studio creates the editor while restoring state, which
    is exactly where such a bug surfaces as "crashed while loading its settings".
*/
int main()
{
    juce::ScopedJuceInitialiser_GUI juceInitialiser;

    DreamProcessor processor;
    processor.prepareToPlay (48000.0, 512);

    std::unique_ptr<juce::AudioProcessorEditor> editor (processor.createEditor());

    if (editor == nullptr)
    {
        std::cerr << "createEditor returned nullptr\n";
        return 1;
    }

    for (const auto& size : { std::pair<int, int> { 1056, 792 },
                              std::pair<int, int> { 704, 528 },
                              std::pair<int, int> { 1408, 1056 } })
    {
        editor->setSize (size.first, size.second);

        juce::Image image (juce::Image::ARGB, size.first, size.second, true);
        juce::Graphics graphics (image);
        editor->paintEntireComponent (graphics, true);
    }

    // Exercise the program API the editor's preset controls use.
    processor.setCurrentProgram (17);
    editor->repaint();
    processor.setCurrentProgram (0);

    editor.reset();

    std::cout << "Editor smoke test passed\n";
    return 0;
}
