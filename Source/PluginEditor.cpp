#include "PluginEditor.h"
#include "ArtLayout.h"
#include <BinaryData.h>

namespace
{
    juce::Image asset (const char* name)
    {
        int size = 0;
        auto* data = BinaryData::getNamedResource (name, size);
        return data != nullptr && size > 0
                   ? juce::ImageFileFormat::loadFrom (data, (size_t) size)
                   : juce::Image();
    }

    const auto ink = juce::Colour (0xffdcecff);

    juce::String formatted (int id, float value)
    {
        using namespace dream;

        switch (id)
        {
            case Decay:  return juce::String (value, 2) + " s";
            case Pre:    return juce::String (value, 0) + " ms";
            case High:
            case Low:    return value >= 1000.0f ? juce::String (value / 1000.0f, 1) + " kHz"
                                                 : juce::String (value, 0) + " Hz";
            case Tone:
            case Output: return (value > 0.0f ? juce::String ("+") : juce::String())
                                + juce::String (value, 1) + " dB";
            default:     return juce::String (value, 0) + " %";
        }
    }
}

DreamLook::DreamLook()
    : main  (asset ("knob_main_png")),
      small (asset ("knob_small_png")),
      trim  (asset ("knob_trim_png"))
{
    setColour (juce::TextButton::textColourOffId, ink);
    setColour (juce::TextButton::textColourOnId, juce::Colour (0xff86a4cb));
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff182940));
    setColour (juce::PopupMenu::textColourId, ink);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, juce::Colour (0xff314c70));
}

void DreamLook::drawButtonBackground (juce::Graphics& g, juce::Button& button,
                                      const juce::Colour&, bool isMouseOver, bool isMouseDown)
{
    if (isMouseOver || isMouseDown)
    {
        g.setColour (ink.withAlpha (isMouseDown ? 0.18f : 0.09f));
        g.fillRoundedRectangle (button.getLocalBounds().toFloat().reduced (2.0f), 7.0f);
    }
}

juce::Font DreamLook::getTextButtonFont (juce::TextButton&, int buttonHeight)
{
    return juce::Font (juce::FontOptions (juce::jlimit (12.0f, 20.0f, (float) buttonHeight * 0.36f)));
}

void DreamLook::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                  float position, float startAngle, float endAngle,
                                  juce::Slider& slider)
{
    auto area = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height);
    auto centre = area.getCentre();
    const float diameter = std::min (area.getWidth(), area.getHeight());
    const float radius = diameter * 0.46f;
    const bool isMain = slider.getName() == "dream";
    const bool isTiny = slider.getName() == "depth";
    const float thickness = diameter * (isMain ? 0.025f : 0.044f);

    juce::Path base, active;
    base.addCentredArc (centre.x, centre.y, radius, radius, 0.0f, startAngle, endAngle, true);
    active.addCentredArc (centre.x, centre.y, radius, radius, 0.0f, startAngle,
                          startAngle + (endAngle - startAngle) * position, true);

    g.setColour (juce::Colour (0xff344969));
    g.strokePath (base, juce::PathStrokeType (thickness));

    for (int i = 4; i > 0; --i)
    {
        g.setColour (juce::Colour (0xff92bdff).withAlpha (0.025f * (float) (5 - i)));
        g.strokePath (active, juce::PathStrokeType (thickness + diameter * 0.026f * (float) i));
    }

    g.setGradientFill (juce::ColourGradient (juce::Colour (0xffffdfc3), centre.x - radius, centre.y,
                                             juce::Colour (0xffa4d6ff), centre.x + radius, centre.y, false));
    g.strokePath (active, juce::PathStrokeType (thickness,
                                                juce::PathStrokeType::curved,
                                                juce::PathStrokeType::rounded));

    if (! isTiny)
    {
        const float face = diameter * (isMain ? 0.92f : 0.86f);

        const auto& image = isMain ? main : (diameter > 65.0f ? small : trim);

        if (image.isValid())
        {
            g.drawImage (image, juce::Rectangle<float> (centre.x - face * 0.5f, centre.y - face * 0.5f,
                                                        face, face),
                         juce::RectanglePlacement::stretchToFit);
        }
        else
        {
            g.setColour (juce::Colour (0xff2a3d5c));
            g.fillEllipse (centre.x - face * 0.5f, centre.y - face * 0.5f, face, face);
        }

        const float angle = startAngle + (endAngle - startAngle) * position;
        g.setColour (ink);
        g.drawLine (centre.x + std::sin (angle) * face * 0.31f,
                    centre.y - std::cos (angle) * face * 0.31f,
                    centre.x + std::sin (angle) * face * 0.43f,
                    centre.y - std::cos (angle) * face * 0.43f,
                    std::max (1.7f, diameter * 0.018f));
    }
}

DreamEditor::DreamEditor (DreamProcessor& proc)
    : AudioProcessorEditor (proc), p (proc)
{
    setOpaque (true);
    setLookAndFeel (&look);
    setWantsKeyboardFocus (true);

    using namespace dream;
    add (Dream, 704, 580, 344);
    add (Size, 197, 540, 119);
    add (Decay, 395, 540, 119);
    add (Pre, 197, 713, 119);
    add (Damp, 395, 713, 119);
    add (Chorus, 1017, 540, 119);
    add (Drift, 1216, 540, 119);
    add (Width, 1017, 713, 119);
    add (Mix, 1216, 713, 119);
    add (Tone, 235, 883, 77);
    add (Low, 427, 883, 77);
    add (High, 985, 883, 77);
    add (Output, 1182, 883, 77);
    add (Depth, 916, 340, 50);

    for (auto* button : { &previous, &next, &preset, &save, &copy, &undo, &redo, &power })
        addAndMakeVisible (button);

    previous.setTooltip ("Previous factory preset");
    next.setTooltip ("Next factory preset");
    preset.setTooltip ("Open preset browser");
    save.setTitle ("Save user preset");
    copy.setTitle ("Copy state");
    undo.setTitle ("Undo");
    redo.setTitle ("Redo");
    power.setTitle ("Bypass");
    save.setTooltip ("Save user preset");
    copy.setTooltip ("Copy current parameter state as XML");
    undo.setTooltip ("Undo parameter edit (Ctrl/Cmd+Z)");
    redo.setTooltip ("Redo parameter edit (Ctrl/Cmd+Shift+Z)");
    power.setTooltip ("Bypass effect");
    power.setClickingTogglesState (true);

    bypassAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        p.state, "bypass", power);

    previous.onClick = [this] { p.undo.beginNewTransaction(); p.setCurrentProgram ((p.getCurrentProgram() + DreamProcessor::numPrograms - 1) % DreamProcessor::numPrograms); };
    next.onClick     = [this] { p.undo.beginNewTransaction(); p.setCurrentProgram ((p.getCurrentProgram() + 1) % DreamProcessor::numPrograms); };
    preset.onClick   = [this] { showPresets(); };
    save.onClick     = [this] { savePreset(); };
    copy.onClick     = [this]
    {
        if (auto xml = p.createStateXml())
            juce::SystemClipboard::copyTextToClipboard (xml->toString());
    };
    undo.onClick = [this] { p.undo.undo(); };
    redo.onClick = [this] { p.undo.redo(); };

    buildBackground();

    setResizable (true, true);
    setResizeLimits (704, 528, 1408, 1056);

    if (auto* boundsConstrainer = getConstrainer())
        boundsConstrainer->setFixedAspectRatio (4.0 / 3.0);

    setSize (1056, 792);
    lastBypass = bypassed();
    updatePresetText();
    startTimerHz (30);
}

DreamEditor::~DreamEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void DreamEditor::buildBackground()
{
    background = juce::Image (juce::Image::ARGB, 1408, 1056, true);
    juce::Graphics g (background);
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);

    if (auto room = asset ("room_png"); room.isValid())
        g.drawImage (room, juce::Rectangle<float> (0.0f, 0.0f, 1408.0f, 1056.0f),
                     juce::RectanglePlacement::stretchToFit);

    for (const auto& item : artItems)
    {
        if (auto image = asset (item.file); image.isValid())
            g.drawImage (image, juce::Rectangle<float> (item.x, item.y, item.w, item.h),
                         juce::RectanglePlacement::stretchToFit);
    }

    g.setColour (juce::Colour (0xff98b6dd).withAlpha (0.7f));
    g.drawRoundedRectangle (10.0f, 12.0f, 1388.0f, 1032.0f, 30.0f, 1.3f);
}

void DreamEditor::add (int param, float x, float y, float d)
{
    Control control;
    control.param = param;
    control.x = x;
    control.y = y;
    control.d = d;

    auto slider = std::make_unique<juce::Slider>();
    auto& s = *slider;
    s.setName (dream::specs[param].id);
    s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    s.setRotaryParameters (juce::degreesToRadians (225.0f), juce::degreesToRadians (495.0f), true);
    s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    s.setDoubleClickReturnValue (true, dream::specs[param].def);
    s.setTitle (dream::specs[param].name);
    s.setTooltip (dream::specs[param].name);
    s.onDragStart = [this] { p.undo.beginNewTransaction(); };
    addAndMakeVisible (s);

    control.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        p.state, dream::specs[param].id, s);

    // The editor owns the slider; without this the local unique_ptr deleted it
    // at the end of this function, leaving dangling children and a null pointer
    // in resized(). FL Studio creates the editor while restoring state, which
    // made that show up as "crashed while loading its settings".
    control.slider = std::move (slider);
    control.shownValue = (float) control.slider->getValue();

    controls.push_back (std::move (control));
}

juce::Rectangle<int> DreamEditor::at (float x, float y, float w, float h) const
{
    const float sx = (float) getWidth()  / 1408.0f;
    const float sy = (float) getHeight() / 1056.0f;
    return juce::Rectangle<float> (x * sx, y * sy, w * sx, h * sy).toNearestInt();
}

juce::Rectangle<int> DreamEditor::valueAreaFor (const Control& c) const
{
    if (c.param == dream::Depth)
        return at (945.0f, 307.0f, 81.0f, 61.0f);

    const bool isMain = c.param == dream::Dream;
    return at (c.x - 92.0f, c.y + c.d * 0.5f + (isMain ? 41.0f : 21.0f), 184.0f, 27.0f);
}

void DreamEditor::resized()
{
    for (auto& c : controls)
    {
        c.slider->setBounds (at (c.x - c.d * 0.5f, c.y - c.d * 0.5f, c.d, c.d));
        c.valueArea = valueAreaFor (c);
    }

    previous.setBounds (at (444, 31, 48, 49));
    next.setBounds     (at (870, 31, 48, 49));
    preset.setBounds   (at (494, 31, 374, 49));
    save.setBounds     (at (950, 29, 52, 53));
    copy.setBounds     (at (1015, 29, 52, 53));
    undo.setBounds     (at (1134, 29, 52, 53));
    redo.setBounds     (at (1200, 29, 52, 53));
    power.setBounds    (at (1320, 29, 53, 53));

    if (background.isValid())
        scaledBackground = background.rescaled (juce::jmax (1, getWidth()),
                                                juce::jmax (1, getHeight()),
                                                juce::Graphics::mediumResamplingQuality);

    motionArea   = at (363, 293, 500, 96);
    spectrumArea = at (525, 855, 370, 95);
    powerArea    = at (1310, 22, 73, 68);
}

void DreamEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff080e1a));
    if (scaledBackground.isValid())
        g.drawImageAt (scaledBackground, 0, 0);
    else
        g.drawImage (background, 0, 0, getWidth(), getHeight(),
                     0, 0, background.getWidth(), background.getHeight());

    g.addTransform (juce::AffineTransform::scale ((float) getWidth()  / 1408.0f,
                                                  (float) getHeight() / 1056.0f));

    g.setColour (ink);

    for (auto& c : controls)
    {
        const auto value = (float) c.slider->getValue();

        if (c.param == dream::Depth)
        {
            g.setFont (15.0f);
            g.drawText ("DEPTH", 951, 307, 70, 23, juce::Justification::centred);
            g.setFont (19.0f);
            g.drawText (formatted (c.param, value), 945, 340, 81, 28, juce::Justification::centred);
            continue;
        }

        const bool isMain = c.param == dream::Dream;
        g.setFont (isMain ? 21.0f : 16.0f);
        g.drawText (formatted (c.param, value),
                    (int) (c.x - 92.0f),
                    (int) (c.y + c.d * 0.5f + (isMain ? 41.0f : 21.0f)),
                    184, 27, juce::Justification::centred);
    }

    juce::Path path;

    for (int i = 0; i < 100; ++i)
    {
        const float x = 385.0f + (float) i * 4.6f;
        const float y = 344.0f - 34.0f * motionHistory[(size_t) (historyPosition + i) % 100];

        if (i == 0)
            path.startNewSubPath (x, y);
        else
            path.lineTo (x, y);
    }

    g.setColour (juce::Colour (0xff80baff).withAlpha (0.16f));
    g.strokePath (path, juce::PathStrokeType (8));
    g.setColour (juce::Colour (0xffb3deff));
    g.strokePath (path, juce::PathStrokeType (2));

    for (int i = 0; i < 50; ++i)
    {
        const float x = 537.0f + (float) i * 7.0f;
        const float h = 2.0f + bars[(size_t) i] * 40.0f;
        g.setColour (juce::Colour (0xffa4d6ff).withAlpha (0.35f + 0.6f * bars[(size_t) i]));
        g.drawLine (x, 902.0f - h, x, 902.0f, 2.0f);
        g.setColour (juce::Colour (0xff79adf9).withAlpha (0.12f));
        g.drawLine (x, 902.0f, x, 902.0f + h * 0.6f, 2.0f);
    }

    if (! undo.isEnabled())
    {
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.fillRoundedRectangle (1136.0f, 31.0f, 48.0f, 49.0f, 7.0f);
    }

    if (! redo.isEnabled())
    {
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.fillRoundedRectangle (1202.0f, 31.0f, 48.0f, 49.0f, 7.0f);
    }

    if (bypassed())
    {
        const auto ring = juce::Rectangle<float> (1320.0f, 29.0f, 53.0f, 53.0f);
        g.setColour (juce::Colour (0xffff5f6d).withAlpha (0.16f));
        g.fillRoundedRectangle (ring, 10.0f);
        g.setColour (juce::Colour (0xffff8b95).withAlpha (0.95f));
        g.drawRoundedRectangle (ring.reduced (1.0f), 10.0f, 1.6f);
    }
}

void DreamEditor::timerCallback()
{
    updatePresetText();
    undo.setEnabled (p.undo.canUndo());
    redo.setEnabled (p.undo.canRedo());

    for (auto& c : controls)
    {
        const auto value = (float) c.slider->getValue();

        if (std::abs (value - c.shownValue) > 1.0e-5f)
        {
            c.shownValue = value;
            repaint (c.valueArea);
        }
    }

    motionHistory[(size_t) historyPosition] = p.motion.load (std::memory_order_relaxed);
    historyPosition = (historyPosition + 1) % 100;

    const unsigned pos = p.scopePos.load (std::memory_order_acquire);

    for (unsigned i = 0; i < 512; ++i)
        fftData[i] = p.scope[(pos + i) & 511u].load (std::memory_order_relaxed)
                     * (0.5f - 0.5f * std::cos (2.0f * dream::pi * (float) i / 511.0f));

    std::fill (fftData.begin() + 512, fftData.end(), 0.0f);
    fft.performFrequencyOnlyForwardTransform (fftData.data());

    for (int i = 0; i < 50; ++i)
    {
        const int bin = 1 + (int) (std::pow ((float) i / 49.0f, 2.0f) * 254.0f);
        const float level = juce::jlimit (0.0f, 1.0f,
                                          (20.0f * std::log10 (std::max (fftData[(size_t) bin] / 128.0f, 1.0e-6f)) + 65.0f) / 65.0f);
        bars[(size_t) i] = bars[(size_t) i] * 0.78f + level * 0.22f;
    }

    repaint (motionArea);
    repaint (spectrumArea);

    if (bypassed() != lastBypass)
    {
        lastBypass = bypassed();
        repaint (powerArea);
    }

}

bool DreamEditor::bypassed() const
{
    const auto* value = p.state.getRawParameterValue ("bypass");
    return value != nullptr && value->load() > 0.5f;
}

void DreamEditor::updatePresetText()
{
    const auto text = "PRESETS  ·  " + p.getProgramName (p.getCurrentProgram())
                      + (p.modified() ? " *" : "");

    if (text != lastPresetText)
    {
        lastPresetText = text;
        preset.setButtonText (text);
    }
}

void DreamEditor::showPresets()
{
    juce::PopupMenu menu;

    for (auto category : { "Intimate", "Vocal", "Keys & Guitar", "Ambient", "Lo-Fi & Motion" })
    {
        juce::PopupMenu submenu;

        for (int i = 0; i < DreamProcessor::numPrograms; ++i)
            if (juce::String (factoryPresets[i].category) == category)
                submenu.addItem (i + 1, factoryPresets[i].name, true,
                                 i == p.getCurrentProgram());

        menu.addSubMenu (category, submenu);
    }

    menu.addSeparator();
    menu.addItem (100, "Load user preset…");
    menu.addItem (101, "Save user preset…");

    auto safe = juce::Component::SafePointer<DreamEditor> (this);

    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&preset),
                        [safe] (int result)
                        {
                            if (safe == nullptr)
                                return;

                            if (result >= 1 && result <= DreamProcessor::numPrograms)
                            {
                                safe->p.undo.beginNewTransaction();
                                safe->p.setCurrentProgram (result - 1);
                            }
                            else if (result == 100)
                            {
                                safe->loadPreset();
                            }
                            else if (result == 101)
                            {
                                safe->savePreset();
                            }
                        });
}

void DreamEditor::savePreset()
{
    chooser = std::make_unique<juce::FileChooser> (
        "Save DREAM ROOM preset",
        juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
            .getChildFile ("Dream Room.dreamroom"),
        "*.dreamroom");

    auto safe = juce::Component::SafePointer<DreamEditor> (this);

    chooser->launchAsync (juce::FileBrowserComponent::saveMode
                              | juce::FileBrowserComponent::canSelectFiles
                              | juce::FileBrowserComponent::warnAboutOverwriting,
                          [safe] (const juce::FileChooser& fc)
                          {
                              if (safe == nullptr || fc.getResult() == juce::File())
                                  return;

                              juce::MemoryBlock data;
                              safe->p.getStateInformation (data);

                              if (! fc.getResult().withFileExtension ("dreamroom")
                                       .replaceWithData (data.getData(), data.getSize()))
                                  juce::AlertWindow::showMessageBoxAsync (
                                      juce::MessageBoxIconType::WarningIcon, "DREAM ROOM",
                                      "Unable to save preset.");
                          });
}

void DreamEditor::loadPreset()
{
    chooser = std::make_unique<juce::FileChooser> (
        "Load DREAM ROOM preset",
        juce::File::getSpecialLocation (juce::File::userDocumentsDirectory),
        "*.dreamroom");

    auto safe = juce::Component::SafePointer<DreamEditor> (this);

    chooser->launchAsync (juce::FileBrowserComponent::openMode
                              | juce::FileBrowserComponent::canSelectFiles,
                          [safe] (const juce::FileChooser& fc)
                          {
                              if (safe == nullptr || fc.getResult() == juce::File())
                                  return;

                              juce::MemoryBlock data;

                              if (fc.getResult().loadFileAsData (data)
                                  && data.getSize() > 0 && data.getSize() < 4 * 1024 * 1024)
                              {
                                  safe->p.setStateInformation (data.getData(), (int) data.getSize());
                                  safe->p.updateHostDisplay();
                                  safe->updatePresetText();
                              }
                              else
                              {
                                  juce::AlertWindow::showMessageBoxAsync (
                                      juce::MessageBoxIconType::WarningIcon, "DREAM ROOM",
                                      "This file is not a valid DREAM ROOM preset.");
                              }
                          });
}

bool DreamEditor::keyPressed (const juce::KeyPress& key)
{
    const auto modifiers = key.getModifiers();

    if (modifiers.isCommandDown() && ! modifiers.isAltDown())
    {
        if (key.getKeyCode() == 'Z' || key.getKeyCode() == 'z')
        {
            modifiers.isShiftDown() ? p.undo.redo() : p.undo.undo();
            return true;
        }

        if (key.getKeyCode() == 'Y' || key.getKeyCode() == 'y')
        {
            p.undo.redo();
            return true;
        }
    }

    return false;
}
