#pragma once
#include <juce_audio_utils/juce_audio_utils.h>

class BlueflamesProcessor : public juce::AudioProcessor
{
public:
    BlueflamesProcessor() : AudioProcessor (BusesProperties()
        .withInput ("Input", juce::AudioChannelSet::stereo(), true)
        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)) {}

    void prepareToPlay (double sampleRate, int) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    bool isBusesLayoutSupported (const BusesLayout& l) const override
    {
        auto out = l.getMainOutputChannelSet();
        return out == l.getMainInputChannelSet()
            && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
    }

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "BLUEFLAMES"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override {}
    void setStateInformation (const void*, int) override {}

    void startCapture();
    void stopCapture() { capturing = false; }
    void render (int selStart, int selEnd, int division);
    void play();
    juce::File exportWav();

    juce::AudioBuffer<float> source, rendered;
    std::atomic<int> length { 0 };
    std::atomic<bool> capturing { false }, playing { false };
    std::atomic<double> bpm { 120.0 };
    double rate = 44100.0;

private:
    juce::SpinLock lock;
    int playPos = 0;
};
