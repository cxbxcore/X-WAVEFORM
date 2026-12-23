#pragma once

#include <JuceHeader.h>
#include <juce_dsp/juce_dsp.h>
#include <mutex>
#include <juce_opengl/juce_opengl.h>
#include "PluginProcessor.h"

class OszillosMegaScopeAudioProcessorEditor : public juce::AudioProcessorEditor,
                                              public juce::Timer
{
public:
    OszillosMegaScopeAudioProcessorEditor(OszillosMegaScopeAudioProcessor&);
    ~OszillosMegaScopeAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;
    void timerCallback() override;

private:
    OszillosMegaScopeAudioProcessor& processor;

    // Settings (collapsible mini panel): audio source, speed, gain
    juce::Slider speedSlider, gainSlider;
    juce::Label speedLabel, gainLabel, audioSourceLabel;
    juce::ComboBox audioSourceCombo;
    juce::TextButton refreshDevicesButton, settingsButton, freezeButton;
    bool settingsOpen = false;
    bool frozen = false;
    float lastGain = 1.0f;

    juce::Rectangle<int> waveformArea;

    // FPS counter
    int frameCount = 0;
    double fpsWindowStart = 0.0;
    double fps = 0.0;

    // Static snapshot (held per page) and cached render
    std::vector<float> snapL, snapR;
    int snapWindowSamples = 0;
    int64_t shownPage = -1;
    juce::Image renderedImage;
    juce::Image waveImage;
    std::mutex imageMutex;
    int64_t lastTotalWritten = 0;
    float scrollAccum = 0.0f;
    int scrollW = 0, scrollH = 0, scrollWs = 0;
    float lastSpeed = -1.0f;
    bool haveWaveImage = false;
    std::atomic<bool> renderInProgress { false };
    float currentRenderGain = 1.0f;
    int cachedW = 0, cachedH = 0;
    float cachedSpeed = -1.0f, cachedGain = -1.0f;
    float agcPeak = 0.01f; // auto-gain envelope (normalizes the waveform height)
    float peakDb = -120.0f, rmsDb = -120.0f;

    // 8-band FFT analysis for Serato-style frequency colouring
    static constexpr int fftOrder = 10;
    static constexpr int fftSize = 1 << fftOrder; // 1024
    static constexpr int fftHop = 128;
    juce::dsp::FFT fft { fftOrder };
    std::vector<float> fftBuffer, fftWindow, frameBands;
    std::vector<int> bandOf;
    double bandSampleRate = 0.0;

    void updateSnapshot(int windowSamples);
    void renderWaveform(int w, int h, bool full);
    void rebuildBandMap(double sr);

    void populateAudioSources();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(OszillosMegaScopeAudioProcessorEditor)
};
