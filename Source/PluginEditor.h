#pragma once
#include "PluginProcessor.h"

class DreamLook final : public juce::LookAndFeel_V4
{
public:
    DreamLook();

    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float position, float startAngle, float endAngle,
                           juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&,
                               bool isMouseOver, bool isMouseDown) override;
    juce::Font getTextButtonFont (juce::TextButton&, int buttonHeight) override;

private:
    juce::Image main, small, trim;
};

class DreamEditor final : public juce::AudioProcessorEditor,
                          private juce::Timer
{
public:
    explicit DreamEditor (DreamProcessor&);
    ~DreamEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;

private:
    struct Control
    {
        int param = 0;
        float x = 0.0f, y = 0.0f, d = 0.0f;
        std::unique_ptr<juce::Slider> slider;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
        float shownValue = -1.0e9f;
        juce::Rectangle<int> valueArea;
    };

    DreamProcessor& p;
    DreamLook look;
    std::vector<Control> controls;

    juce::Image background, scaledBackground;
    juce::Rectangle<int> motionArea, spectrumArea, powerArea;
    juce::String lastPresetText;

    juce::TextButton previous { "‹" }, next { "›" }, preset { "PRESETS" },
                     save, copy, undo, redo, power;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAttach;
    std::unique_ptr<juce::FileChooser> chooser;
    juce::TooltipWindow tooltip { this, 700 };

    juce::dsp::FFT fft { 9 };
    std::array<float, 1024> fftData {};
    std::array<float, 50> bars {};
    std::array<float, 100> motionHistory {};
    int historyPosition = 0;
    bool lastBypass = false;

    void timerCallback() override;
    void showPresets();
    void savePreset();
    void loadPreset();
    void add (int param, float x, float y, float d);
    void buildBackground();
    void updatePresetText();
    bool bypassed() const;
    juce::Rectangle<int> at (float x, float y, float w, float h) const;
    juce::Rectangle<int> valueAreaFor (const Control&) const;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DreamEditor)
};
