#pragma once
#include "PluginProcessor.h"

class BlueflamesEditor : public juce::AudioProcessorEditor,
                         public juce::DragAndDropContainer,
                         private juce::Timer
{
public:
    explicit BlueflamesEditor (BlueflamesProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    void timerCallback() override;
    int sampleAt (int x) const;
    void apply();

    BlueflamesProcessor& proc;
    juce::TextButton capture { "Capture" }, play { "Play" };
    juce::ComboBox division;
    juce::Rectangle<int> wave, dragOut;
    int selStart = 0, selEnd = 0;
    bool dragging = false;
};
