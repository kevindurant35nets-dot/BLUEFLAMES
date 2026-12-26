#include "PluginProcessor.h"
#include "PluginEditor.h"

void BlueflamesProcessor::prepareToPlay (double sampleRate, int)
{
    const juce::SpinLock::ScopedLockType sl (lock);
    capturing = false;
    playing = false;
    if (sampleRate != rate || source.getNumSamples() == 0)
    {
        rate = sampleRate;
        source.setSize (2, (int) (rate * 60.0));   // toi da 60 giay
        source.clear();
        rendered.makeCopyOf (source);
        length = 0;
    }
}

void BlueflamesProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    if (auto* head = getPlayHead())
        if (auto pos = head->getPosition())
            if (auto tempo = pos->getBpm())
                bpm = *tempo;

    const juce::SpinLock::ScopedTryLockType sl (lock);
    const int chans = buffer.getNumChannels();
    if (! sl.isLocked() || chans == 0) return;

    if (capturing)
    {
        const int start = length.load();
        const int n = juce::jmin (buffer.getNumSamples(), source.getNumSamples() - start);
        for (int ch = 0; ch < 2; ++ch)
            source.copyFrom (ch, start, buffer, juce::jmin (ch, chans - 1), 0, n);
        length = start + n;
        if (n < buffer.getNumSamples()) capturing = false;
    }
    else if (playing)
    {
        const int n = juce::jmax (0, juce::jmin (buffer.getNumSamples(), length.load() - playPos));
        buffer.clear();
        for (int ch = 0; ch < chans; ++ch)
            buffer.copyFrom (ch, 0, rendered, juce::jmin (ch, 1), playPos, n);
        playPos += n;
        if (playPos >= length.load()) playing = false;
    }
}

void BlueflamesProcessor::startCapture()
{
    const juce::SpinLock::ScopedLockType sl (lock);
    playing = false;
    length = 0;
    capturing = true;
}

void BlueflamesProcessor::render (int a, int b, int division)
{
    const juce::SpinLock::ScopedLockType sl (lock);
    rendered.makeCopyOf (source);
    const int total = length.load();
    a = juce::jlimit (0, total, a);
    b = juce::jlimit (a, total, b);
    const int slice = juce::jmin (b - a, (int) (rate * 240.0 / bpm.load() / division));
    if (slice < 2) return;

    const int fade = juce::jmin (64, slice / 2);
    for (int ch = 0; ch < 2; ++ch)
        for (int i = a; i < b; ++i)
        {
            const int p = (i - a) % slice;
            const float g = juce::jmin (1.0f, (float) juce::jmin (p, slice - 1 - p) / (float) fade);
            rendered.setSample (ch, i, source.getSample (ch, a + p) * g);
        }
}

void BlueflamesProcessor::play()
{
    const juce::SpinLock::ScopedLockType sl (lock);
    capturing = false;
    playPos = 0;
    playing = length.load() > 0;
}

juce::File BlueflamesProcessor::exportWav()
{
    auto dir = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("BLUEFLAMES");
    dir.createDirectory();
    auto file = dir.getNonexistentChildFile ("BLUEFLAMES_" + juce::String (juce::Time::currentTimeMillis()), ".wav");

    juce::WavAudioFormat wav;
    auto stream = file.createOutputStream();
    if (stream == nullptr) return {};
    std::unique_ptr<juce::AudioFormatWriter> writer (wav.createWriterFor (stream.get(), rate, 2, 24, {}, 0));
    if (writer == nullptr) return {};
    stream.release();   // writer giu stream
    writer->writeFromAudioSampleBuffer (rendered, 0, length.load());
    return file;
}

juce::AudioProcessorEditor* BlueflamesProcessor::createEditor() { return new BlueflamesEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new BlueflamesProcessor(); }
