#pragma once
#include "PluginProcessor.h"
class DreamLook final:public juce::LookAndFeel_V4 {
public:
 DreamLook();void drawRotarySlider(juce::Graphics&,int,int,int,int,float,float,float,juce::Slider&) override;
 void drawButtonBackground(juce::Graphics&,juce::Button&,const juce::Colour&,bool,bool) override;
private: juce::Image main,small,trim;
};
class DreamEditor final:public juce::AudioProcessorEditor,private juce::Timer {
public: explicit DreamEditor(DreamProcessor&);~DreamEditor() override;void paint(juce::Graphics&) override;void resized() override;
private:
 DreamProcessor& p;DreamLook look;struct Control{int param;float x,y,d;std::unique_ptr<juce::Slider> slider;std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;};std::vector<Control> controls;
 struct Item{juce::Image image;juce::Rectangle<float> rect;};std::vector<Item> art;juce::Image room;
 juce::TextButton previous{"‹"},next{"›"},preset{"PRESETS"},save{""},copy{""},undo{""},redo{""},power{""};std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAttach;std::unique_ptr<juce::FileChooser> chooser;
 juce::dsp::FFT fft{9};std::array<float,1024> fftData{};std::array<float,50> bars{};std::array<float,100> motionHistory{};int hist=0;
 void timerCallback() override;void showPresets();void savePreset();void loadPreset();void add(int,float,float,float);juce::Rectangle<int> at(float,float,float,float) const;
 JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DreamEditor)
};
