#include "PluginProcessor.h"
#include "PluginEditor.h"

#if JUCE_WINDOWS
 #ifndef WIN32_LEAN_AND_MEAN
  #define WIN32_LEAN_AND_MEAN
 #endif
 #include <windows.h>
 #include <mmdeviceapi.h>
 #include <audioclient.h>
 #include <functiondiscoverykeys_devpkey.h>
#endif

OszillosMegaScopeAudioProcessor::OszillosMegaScopeAudioProcessor()
{
    // Create parameters
    gammaParam = new juce::AudioParameterFloat("gamma", "Gamma", 0.1f, 5.0f, 1.0f);
    saturationParam = new juce::AudioParameterFloat("saturation", "Saturation", 0.0f, 2.0f, 1.0f);
    lightnessParam = new juce::AudioParameterFloat("lightness", "Lightness", 0.0f, 2.0f, 1.0f);
    bandPassFrequencyParam = new juce::AudioParameterFloat("bandPassFreq", "Band Pass Freq", 20.0f, 20000.0f, 1000.0f);
    useLogScaleParam = new juce::AudioParameterBool("useLogScale", "Log Scale", false);
    continuousScrollParam = new juce::AudioParameterBool("continuousScroll", "Continuous Scroll", true);
    combinedWavesParam = new juce::AudioParameterBool("combinedWaves", "Combined Waves", false);
    showCursorParam = new juce::AudioParameterBool("showCursor", "Show Cursor", true);
    bandPassParam = new juce::AudioParameterBool("bandPass", "Band Pass", false);
    soloParam = new juce::AudioParameterBool("solo", "Solo", false);
    channelParam = new juce::AudioParameterInt("channel", "Channel", 0, 2, 0);
    drawModeParam = new juce::AudioParameterInt("drawMode", "Draw Mode", 0, 4, 4);
    gridModeParam = new juce::AudioParameterInt("gridMode", "Grid Mode", 0, 8, 0);
    beatsToShowParam = new juce::AudioParameterInt("beatsToShow", "Beats To Show", 1, 32, 4);
    detectionVolumeParam = new juce::AudioParameterFloat("detectionVolume", "Detection Volume", 0.0f, 4.0f, 1.0f);

    addParameter(gammaParam);
    addParameter(saturationParam);
    addParameter(lightnessParam);
    addParameter(bandPassFrequencyParam);
    addParameter(useLogScaleParam);
    addParameter(continuousScrollParam);
    addParameter(combinedWavesParam);
    addParameter(showCursorParam);
    addParameter(bandPassParam);
    addParameter(soloParam);
    addParameter(channelParam);
    addParameter(drawModeParam);
    addParameter(gridModeParam);
    addParameter(beatsToShowParam);
    addParameter(detectionVolumeParam);

    instanceId = juce::Uuid().toString();
}

OszillosMegaScopeAudioProcessor::~OszillosMegaScopeAudioProcessor() { stopLoopbackCapture(); }

void OszillosMegaScopeAudioProcessor::prepareToPlay(double sampleRate, int)
{
    currentSampleRate = sampleRate;
    ringLeft.assign(RING_BUFFER_SIZE, 0.0f);
    ringRight.assign(RING_BUFFER_SIZE, 0.0f);
    ringWritePos = 0;
    ringSampleCount = 0;
    totalWritten.store(0);
    bpLowState = 0.0f;
    bpHighState = 0.0f;

    if (wrapperType == wrapperType_Standalone)
        startLoopbackCapture();
}

void OszillosMegaScopeAudioProcessor::releaseResources() { stopLoopbackCapture(); }

bool OszillosMegaScopeAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    // Accept any combination of mono/stereo input and output so the plugin
    // works both as a mixer insert (audio in + out) and as a standalone.
    auto inSet = layouts.getMainInputChannelSet();
    auto outSet = layouts.getMainOutputChannelSet();
    bool inOk = inSet == juce::AudioChannelSet::disabled()
             || inSet == juce::AudioChannelSet::mono()
             || inSet == juce::AudioChannelSet::stereo();
    bool outOk = outSet == juce::AudioChannelSet::disabled()
              || outSet == juce::AudioChannelSet::mono()
              || outSet == juce::AudioChannelSet::stereo();
    return inOk && outOk;
}

void OszillosMegaScopeAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    // Pass-through: this plugin is a visualization tool, does not modify audio.
    // We capture samples for visualization but leave the buffer untouched so
    // audio flows through to the output (fixes "no sound in mixer").

    const int numChannels = buffer.getNumChannels();
    const int numSamples = buffer.getNumSamples();
    if (numChannels == 0 || numSamples == 0) return;

    if (frozen.load()) return; // freeze visualization, pass-through untouched

    // Standalone has 0 inputs: its output callback must not write into the
    // capture ring, because the WASAPI loopback thread feeds that ring.
    if (wrapperType == wrapperType_Standalone) return;

    // Explicit pass-through: ensure audio flows to output even in hosts that
    // expect the plugin to write the output buffer (fixes "no sound in mixer").
    // We capture samples for visualization but do NOT modify the buffer, so
    // the input audio passes through unchanged to the output.
    // (JUCE buffer is both input and output; leaving it untouched = pass-through.)

    // Capture stereo L/R for the meter waveform (Serato style).
    const int chL = 0;
    const int chR = numChannels > 1 ? 1 : 0;
    const float detVol = *detectionVolumeParam;

    // Lock-free write: single writer (audio thread). Atomic index publish.
    int wp = ringWritePos.load(std::memory_order_relaxed);
    int sc = ringSampleCount.load(std::memory_order_relaxed);
    for (int i = 0; i < numSamples; ++i)
    {
        ringLeft[(size_t)wp] = buffer.getSample(chL, i) * detVol;
        ringRight[(size_t)wp] = buffer.getSample(chR, i) * detVol;
        wp = (wp + 1) % RING_BUFFER_SIZE;
        if (sc < RING_BUFFER_SIZE) ++sc;
    }
    ringWritePos.store(wp, std::memory_order_release);
    ringSampleCount.store(sc, std::memory_order_release);
    totalWritten += numSamples;
}

void OszillosMegaScopeAudioProcessor::getCapturedAudio(std::vector<float>& out, int numSamples)
{
    std::vector<float> right;
    getCapturedStereo(out, right, numSamples);
    for (int i = 0; i < numSamples; ++i)
        out[(size_t)i] = 0.5f * (out[(size_t)i] + right[(size_t)i]);
}

void OszillosMegaScopeAudioProcessor::getCapturedStereo(std::vector<float>& outL, std::vector<float>& outR, int numSamples)
{
    int wp = ringWritePos.load(std::memory_order_acquire);
    int sc = ringSampleCount.load(std::memory_order_acquire);
    if (ringLeft.empty() || sc == 0)
    {
        outL.assign((size_t)numSamples, 0.0f);
        outR.assign((size_t)numSamples, 0.0f);
        return;
    }
    outL.resize((size_t)numSamples);
    outR.resize((size_t)numSamples);
    int start = (wp - numSamples + RING_BUFFER_SIZE) % RING_BUFFER_SIZE;
    if (start + numSamples <= RING_BUFFER_SIZE)
    {
        std::copy(ringLeft.begin() + start, ringLeft.begin() + start + numSamples, outL.begin());
        std::copy(ringRight.begin() + start, ringRight.begin() + start + numSamples, outR.begin());
    }
    else
    {
        int first = RING_BUFFER_SIZE - start;
        std::copy(ringLeft.begin() + start, ringLeft.end(), outL.begin());
        std::copy(ringLeft.begin(), ringLeft.begin() + (numSamples - first), outL.begin() + first);
        std::copy(ringRight.begin() + start, ringRight.end(), outR.begin());
        std::copy(ringRight.begin(), ringRight.begin() + (numSamples - first), outR.begin() + first);
    }
}

juce::AudioProcessorEditor* OszillosMegaScopeAudioProcessor::createEditor()
{
    // Standalone: no audio device is opened (passive loopback), so prepareToPlay
    // is never called. Start loopback capture here instead.
    if (wrapperType == wrapperType_Standalone)
        startLoopbackCapture();
    return new OszillosMegaScopeAudioProcessorEditor(*this);
}

void OszillosMegaScopeAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    // Only persist colour config (MiniMeters style: no cache except colour).
    juce::ValueTree state("XWaveformState");
    juce::ValueTree colours("ColourConfig");
    colours.setProperty("backgroundColour", colourConfig.backgroundColour.toString(), nullptr);
    colours.setProperty("barLineColour", colourConfig.barLineColour.toString(), nullptr);
    colours.setProperty("beatLineColour", colourConfig.beatLineColour.toString(), nullptr);
    colours.setProperty("subLineColour", colourConfig.subLineColour.toString(), nullptr);
    colours.setProperty("cursorColour", colourConfig.cursorColour.toString(), nullptr);
    colours.setProperty("decibelBaseLineColour", colourConfig.decibelBaseLineColour.toString(), nullptr);
    colours.setProperty("decibelLineColour", colourConfig.decibelLineColour.toString(), nullptr);
    colours.setProperty("zeroDecibelsLineColour", colourConfig.zeroDecibelsLineColour.toString(), nullptr);
    state.addChild(colours, -1, nullptr);

    juce::MemoryOutputStream stream(destData, true);
    state.writeToStream(stream);
}

void OszillosMegaScopeAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    // Only load colour config (MiniMeters style: no cache except colour).
    auto state = juce::ValueTree::readFromData(data, (size_t)sizeInBytes);
    if (state.isValid())
    {
        auto colours = state.getChildWithName("ColourConfig");
        if (colours.isValid())
        {
            colourConfig.backgroundColour = juce::Colour::fromString(colours.getProperty("backgroundColour", "#000000").toString());
            colourConfig.barLineColour = juce::Colour::fromString(colours.getProperty("barLineColour", "#818181").toString());
            colourConfig.beatLineColour = juce::Colour::fromString(colours.getProperty("beatLineColour", "#888888").toString());
            colourConfig.subLineColour = juce::Colour::fromString(colours.getProperty("subLineColour", "#929292").toString());
            colourConfig.cursorColour = juce::Colour::fromString(colours.getProperty("cursorColour", "#00FF00").toString());
            colourConfig.decibelBaseLineColour = juce::Colour::fromString(colours.getProperty("decibelBaseLineColour", "#8B9EA7").toString());
            colourConfig.decibelLineColour = juce::Colour::fromString(colours.getProperty("decibelLineColour", "#C8D7DF").toString());
            colourConfig.zeroDecibelsLineColour = juce::Colour::fromString(colours.getProperty("zeroDecibelsLineColour", "#B144C8").toString());
        }
    }
}

#if JUCE_WINDOWS
void OszillosMegaScopeAudioProcessor::getLoopbackDevices(juce::StringArray& names, juce::StringArray& ids)
{
    names.clear(); ids.clear();
    HRESULT hr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    bool comInit = SUCCEEDED(hr);
    IMMDeviceEnumerator* enumerator = nullptr;
    hr = CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, __uuidof(IMMDeviceEnumerator), (void**)&enumerator);
    // Find the default render endpoint id first so it can be listed first.
    juce::String defaultId;
    if (SUCCEEDED(hr) && enumerator)
    {
        IMMDevice* def = nullptr;
        if (SUCCEEDED(enumerator->GetDefaultAudioEndpoint(eRender, eConsole, &def)) && def)
        {
            LPWSTR did = nullptr;
            if (SUCCEEDED(def->GetId(&did)) && did) { defaultId = juce::String(did); CoTaskMemFree(did); }
            def->Release();
        }
    }
    if (SUCCEEDED(hr) && enumerator)
    {
        IMMDeviceCollection* collection = nullptr;
        enumerator->EnumAudioEndpoints(eRender, DEVICE_STATE_ACTIVE, &collection);
        if (collection)
        {
            // Collect into temp arrays, then put default first.
            juce::StringArray tNames, tIds;
            UINT count = 0;
            collection->GetCount(&count);
            for (UINT i = 0; i < count; ++i)
            {
                IMMDevice* dev = nullptr;
                collection->Item(i, &dev);
                if (!dev) continue;
                LPWSTR id = nullptr;
                dev->GetId(&id);
                IPropertyStore* props = nullptr;
                dev->OpenPropertyStore(STGM_READ, &props);
                juce::String name = "Device " + juce::String((int)i);
                if (props)
                {
                    PROPVARIANT var; PropVariantInit(&var);
                    props->GetValue(PKEY_Device_FriendlyName, &var);
                    if (var.vt == VT_LPWSTR && var.pwszVal)
                        name = juce::String(var.pwszVal);
                    PropVariantClear(&var);
                    props->Release();
                }
                juce::String sid;
                if (id) { sid = juce::String(id); CoTaskMemFree(id); }
                tNames.add(name);
                tIds.add(sid);
                dev->Release();
            }
            // Reorder: default first.
            for (int i = 0; i < tIds.size(); ++i)
            {
                if (tIds[i] == defaultId)
                {
                    names.add(tNames[i]);
                    ids.add(tIds[i]);
                    tNames.remove(i); tIds.remove(i);
                    break;
                }
            }
            for (int i = 0; i < tNames.size(); ++i)
            {
                names.add(tNames[i]);
                ids.add(tIds[i]);
            }
            collection->Release();
        }
        enumerator->Release();
    }
    if (comInit) CoUninitialize();
}

void OszillosMegaScopeAudioProcessor::startLoopbackCapture()
{
    if (loopbackRunning.load()) return;
    loopbackRunning = true;
    loopbackThread = std::thread([this]()
    {
        CoInitializeEx(nullptr, COINIT_MULTITHREADED);
        IMMDeviceEnumerator* enumerator = nullptr;
        CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, __uuidof(IMMDeviceEnumerator), (void**)&enumerator);
        IMMDevice* device = nullptr;
        if (enumerator)
        {
            if (!loopbackDeviceId.isEmpty())
            {
                HRESULT hr = enumerator->GetDevice(loopbackDeviceId.toWideCharPointer(), &device);
                if (FAILED(hr) || !device)
                    enumerator->GetDefaultAudioEndpoint(eRender, eConsole, &device);
            }
            else
                enumerator->GetDefaultAudioEndpoint(eRender, eConsole, &device);
        }

        IAudioClient* audioClient = nullptr;
        if (device)
            device->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, (void**)&audioClient);

        WAVEFORMATEX* pwfx = nullptr;
        if (audioClient)
            audioClient->GetMixFormat(&pwfx);

        int channels = pwfx ? (int)pwfx->nChannels : 2;
        int sampleRate = pwfx ? (int)pwfx->nSamplesPerSec : 44100;
        int bits = pwfx ? (int)pwfx->wBitsPerSample : 32;
        int blockAlign = pwfx ? (int)pwfx->nBlockAlign : channels * (bits / 8);
        int bytesPerSample = (channels > 0) ? (blockAlign / channels) : (bits / 8);
        if (bytesPerSample < 1) bytesPerSample = bits / 8;
        if (bytesPerSample < 1) bytesPerSample = 2;
        bool isFloat = false;
        if (pwfx)
        {
            if (pwfx->wFormatTag == WAVE_FORMAT_IEEE_FLOAT) isFloat = true;
            else if (pwfx->wFormatTag == WAVE_FORMAT_EXTENSIBLE)
            {
                auto* ext = reinterpret_cast<WAVEFORMATEXTENSIBLE*>(pwfx);
                if (ext->SubFormat == KSDATAFORMAT_SUBTYPE_IEEE_FLOAT) isFloat = true;
                else if (ext->SubFormat == KSDATAFORMAT_SUBTYPE_PCM) isFloat = false;
            }
        }

        bool ok = false;
        if (audioClient && pwfx)
        {
            REFERENCE_TIME dur = 10000000;
            HRESULT hr = audioClient->Initialize(AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_LOOPBACK, dur, 0, pwfx, nullptr);
            ok = SUCCEEDED(hr);
        }

        IAudioCaptureClient* capture = nullptr;
        if (ok)
            audioClient->GetService(__uuidof(IAudioCaptureClient), (void**)&capture);
        if (ok && capture)
            audioClient->Start();

        currentSampleRate = sampleRate;
        {
            ringLeft.assign(RING_BUFFER_SIZE, 0.0f);
            ringRight.assign(RING_BUFFER_SIZE, 0.0f);
            ringWritePos.store(0, std::memory_order_release);
            ringSampleCount.store(0, std::memory_order_release);
            totalWritten.store(0);
        }

        while (loopbackRunning.load() && ok)
        {
            if (frozen.load()) { Sleep(2); continue; }
            UINT32 packetLength = 0;
            if (capture) capture->GetNextPacketSize(&packetLength);
            while (packetLength != 0 && loopbackRunning.load())
            {
                BYTE* pData = nullptr;
                UINT32 numFrames = 0;
                DWORD flags = 0;
                if (capture)
                    capture->GetBuffer(&pData, &numFrames, &flags, nullptr, nullptr);
                if (numFrames > 0)
                {
                    int wp = ringWritePos.load(std::memory_order_relaxed);
                    int sc = ringSampleCount.load(std::memory_order_relaxed);
                    const float detVol = *detectionVolumeParam;
                    const bool silent = (flags & AUDCLNT_BUFFERFLAGS_SILENT) != 0;
                    for (UINT32 i = 0; i < numFrames; ++i)
                    {
                        float l = 0.0f, r = 0.0f;
                        if (!silent && pData)
                        {
                            BYTE* base = pData + (size_t)i * (size_t)blockAlign;
                            if (isFloat && bits == 32)
                            {
                                float* f = reinterpret_cast<float*>(base);
                                l = f[0];
                                r = (channels > 1) ? f[1] : l;
                            }
                            else if (bits == 16)
                            {
                                short* s = reinterpret_cast<short*>(base);
                                l = s[0] / 32768.0f;
                                r = (channels > 1) ? (s[1] / 32768.0f) : l;
                            }
                            else if (bits == 24)
                            {
                                auto read24 = [&](int ch) -> float {
                                    BYTE* p = base + (size_t)ch * (size_t)bytesPerSample;
                                    int v = 0;
                                    if (bytesPerSample >= 3)
                                    {
                                        v = (int)p[0] | ((int)p[1] << 8) | ((int)p[2] << 16);
                                        if (v & 0x800000) v |= 0xFF000000;
                                    }
                                    return (float)v / 8388608.0f;
                                };
                                l = read24(0);
                                r = (channels > 1) ? read24(1) : l;
                            }
                            else if (bits == 32)
                            {
                                int* s = reinterpret_cast<int*>(base);
                                l = (float)((double)s[0] / 2147483648.0);
                                r = (channels > 1) ? (float)((double)s[1] / 2147483648.0) : l;
                            }
                            else if (bits == 8)
                            {
                                signed char* s = reinterpret_cast<signed char*>(base);
                                l = s[0] / 128.0f;
                                r = (channels > 1) ? (s[1] / 128.0f) : l;
                            }
                        }
                        ringLeft[(size_t)wp] = l * detVol;
                        ringRight[(size_t)wp] = r * detVol;
                        wp = (wp + 1) % RING_BUFFER_SIZE;
                        if (sc < RING_BUFFER_SIZE) ++sc;
                    }
                    ringWritePos.store(wp, std::memory_order_release);
                    ringSampleCount.store(sc, std::memory_order_release);
                    totalWritten += (int64_t)numFrames;
                }
                if (capture)
                    capture->ReleaseBuffer(numFrames);
                if (capture)
                    capture->GetNextPacketSize(&packetLength);
                else
                    packetLength = 0;
            }
            Sleep(2);
        }

        if (!ok)
            loopbackRunning.store(false);

        if (audioClient) audioClient->Stop();
        if (capture) capture->Release();
        if (audioClient) audioClient->Release();
        if (device) device->Release();
        if (enumerator) enumerator->Release();
        if (pwfx) CoTaskMemFree(pwfx);
        CoUninitialize();
    });
}

void OszillosMegaScopeAudioProcessor::stopLoopbackCapture()
{
    loopbackRunning = false;
    if (loopbackThread.joinable()) loopbackThread.join();
}
#else
void OszillosMegaScopeAudioProcessor::getLoopbackDevices(juce::StringArray& names, juce::StringArray& ids)
{
    names.clear(); ids.clear();
}
void OszillosMegaScopeAudioProcessor::startLoopbackCapture() {}
void OszillosMegaScopeAudioProcessor::stopLoopbackCapture() {}
#endif

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new OszillosMegaScopeAudioProcessor();
}