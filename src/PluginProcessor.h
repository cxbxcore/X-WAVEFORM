#pragma once

#include <JuceHeader.h>
#include <thread>
#include <atomic>

class OszillosMegaScopeAudioProcessor : public juce::AudioProcessor
{
public:
    OszillosMegaScopeAudioProcessor();
    ~OszillosMegaScopeAudioProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;

    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "X WAVEFORM"; }

    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    // Plugin parameters (state keys)
    juce::AudioParameterFloat* gammaParam = nullptr;
    juce::AudioParameterFloat* saturationParam = nullptr;
    juce::AudioParameterFloat* lightnessParam = nullptr;
    juce::AudioParameterFloat* bandPassFrequencyParam = nullptr;
    juce::AudioParameterBool* useLogScaleParam = nullptr;
    juce::AudioParameterBool* continuousScrollParam = nullptr;
    juce::AudioParameterBool* combinedWavesParam = nullptr;
    juce::AudioParameterBool* showCursorParam = nullptr;
    juce::AudioParameterBool* bandPassParam = nullptr;
    juce::AudioParameterBool* soloParam = nullptr;
    juce::AudioParameterInt* channelParam = nullptr;
    juce::AudioParameterInt* drawModeParam = nullptr;
    juce::AudioParameterInt* gridModeParam = nullptr;
    juce::AudioParameterInt* beatsToShowParam = nullptr;
    juce::AudioParameterFloat* detectionVolumeParam = nullptr;

    // Window size persistence
    int windowWidth = 900;
    int windowHeight = 450;

    // Colour config
    struct ColourConfig
    {
        juce::Colour backgroundColour = juce::Colour(0xFF000000);
        juce::Colour barLineColour = juce::Colour(0xFF818181);
        juce::Colour beatLineColour = juce::Colour(0xFF888888);
        juce::Colour subLineColour = juce::Colour(0xFF929292);
        juce::Colour cursorColour = juce::Colour(0xFF00FF00);
        juce::Colour decibelBaseLineColour = juce::Colour(0xFF8B9EA7);
        juce::Colour decibelLineColour = juce::Colour(0xFFC8D7DF);
        juce::Colour zeroDecibelsLineColour = juce::Colour(0xFFB144C8);
    } colourConfig;

    bool colourIsFromTrackProperties = false;
    juce::String instanceId;
    juce::String trackName;

    // Audio capture ring buffer for visualization (stereo L/R)
    static constexpr int RING_BUFFER_SIZE = 1 << 20; // ~1M samples
    std::vector<float> ringLeft, ringRight;
    std::atomic<int> ringWritePos { 0 };
    std::atomic<int> ringSampleCount { 0 };
    std::atomic<int64_t> totalWritten { 0 };
    double currentSampleRate = 44100.0;
    juce::CriticalSection audioLock;

    // Band-pass filter state
    float bpLowState = 0.0f, bpHighState = 0.0f;

    // Buffer management
    struct BufferInfo
    {
        juce::String name;
        bool hidden = false;
        int offsetInSamples = 0;
    };
    std::vector<BufferInfo> buffers;
    std::vector<int> hiddenBuffers;

    // Access captured audio (thread-safe copy)
    void getCapturedAudio(std::vector<float>& out, int numSamples);
    void getCapturedStereo(std::vector<float>& outL, std::vector<float>& outR, int numSamples);

    // System audio (loopback) capture for standalone
    juce::String loopbackDeviceId;
    std::atomic<bool> loopbackRunning { false };
    std::atomic<bool> frozen { false };
    std::thread loopbackThread;
    void startLoopbackCapture();
    void stopLoopbackCapture();
    static void getLoopbackDevices(juce::StringArray& names, juce::StringArray& ids);

    // Splitter
    int splitterPosition = 200;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(OszillosMegaScopeAudioProcessor)
};