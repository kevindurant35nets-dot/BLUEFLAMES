#include "PluginEditor.h"

BlueflamesEditor::BlueflamesEditor (BlueflamesProcessor& p) : AudioProcessorEditor (p), proc (p)
{
    for (auto* b : { &capture, &play })
    {
        b->setColour (juce::TextButton::buttonColourId, juce::Colour (0xff1c3a6e));
        addAndMakeVisible (b);
    }
    capture.onClick = [this]
    {
        if (proc.capturing) { proc.stopCapture(); apply(); }
        else { selStart = selEnd = 0; proc.startCapture(); }
    };
    play.onClick = [this] { if (proc.playing) proc.playing = false; else { apply(); proc.play(); } };

    for (int d : { 4, 8, 16, 32 })
        division.addItem ("Stutter 1/" + juce::String (d), d);
    division.setSelectedId (8);
    division.onChange = [this] { apply(); };
    addAndMakeVisible (division);

    setSize (720, 320);
    startTimerHz (30);
}

void BlueflamesEditor::apply()
{
    if (! proc.capturing) proc.render (selStart, selEnd, division.getSelectedId());
}

void BlueflamesEditor::resized()
{
    auto area = getLocalBounds().reduced (16);
    auto top = area.removeFromTop (36);
    top.removeFromLeft (190);
    capture.setBounds (top.removeFromLeft (100));
    top.removeFromLeft (8);
    play.setBounds (top.removeFromLeft (80));
    top.removeFromLeft (8);
    division.setBounds (top.removeFromLeft (140));
    dragOut = top.removeFromRight (100);
    area.removeFromTop (12);
    wave = area;
}

void BlueflamesEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff070b1a));
    g.setColour (juce::Colour (0xff4cc9ff));
    g.setFont (juce::Font (24.0f, juce::Font::bold | juce::Font::italic));
    g.drawText ("BLUEFLAMES", 16, 16, 180, 36, juce::Justification::centredLeft);

    g.setFont (juce::Font (15.0f));
    g.drawRoundedRectangle (dragOut.toFloat(), 6.0f, 1.5f);
    g.drawText ("Drag out", dragOut, juce::Justification::centred);

    g.setColour (juce::Colour (0xff101a35));
    g.fillRoundedRectangle (wave.toFloat(), 8.0f);
    const int total = proc.length.load();
    if (total == 0)
    {
        g.setColour (juce::Colours::white);
        g.drawText ("Press Capture, play your vocal, then press Stop", wave, juce::Justification::centred);
        return;
    }

    for (int x = 0; x < wave.getWidth(); ++x)
    {
        const int a = (int) ((juce::int64) x * total / wave.getWidth());
        const int b = (int) ((juce::int64) (x + 1) * total / wave.getWidth());
        const float peak = proc.source.getMagnitude (0, a, juce::jmax (1, juce::jmin (b, total) - a));
        const float h = juce::jmin (1.0f, peak) * wave.getHeight() * 0.48f;
        const bool selected = a >= juce::jmin (selStart, selEnd) && a < juce::jmax (selStart, selEnd);
        g.setColour (juce::Colour (selected ? 0xffffa033 : 0xff4cc9ff));
        g.drawVerticalLine (wave.getX() + x, wave.getCentreY() - h, wave.getCentreY() + h + 1.0f);
    }
}

int BlueflamesEditor::sampleAt (int x) const
{
    const double t = juce::jlimit (0.0, 1.0, (x - wave.getX()) / (double) wave.getWidth());
    return (int) (t * proc.length.load());
}

void BlueflamesEditor::mouseDown (const juce::MouseEvent& e)
{
    dragging = wave.contains (e.getPosition()) && ! proc.capturing;
    if (dragging) selStart = selEnd = sampleAt (e.x);
}

void BlueflamesEditor::mouseDrag (const juce::MouseEvent& e)
{
    if (dragging) { selEnd = sampleAt (e.x); return; }

    if (dragOut.contains (e.getMouseDownPosition()) && proc.length > 0 && ! proc.capturing
        && ! isDragAndDropActive())
    {
        apply();
        auto file = proc.exportWav();
        if (file.existsAsFile())
            performExternalDragDropOfFiles ({ file.getFullPathName() }, false, this);
    }
}

void BlueflamesEditor::mouseUp (const juce::MouseEvent&)
{
    if (! dragging) return;
    dragging = false;
    if (selStart > selEnd) std::swap (selStart, selEnd);
    apply();
}

void BlueflamesEditor::timerCallback()
{
    capture.setButtonText (proc.capturing ? "Stop" : "Capture");
    play.setButtonText (proc.playing ? "Stop" : "Play");
    repaint();
}
