#include "PluginEditor.h"

#if JUCE_WINDOWS
 #ifndef WIN32_LEAN_AND_MEAN
  #define WIN32_LEAN_AND_MEAN
 #endif
 #ifndef NOMINMAX
  #define NOMINMAX
 #endif
 #include <windows.h>
 #include <timeapi.h>
 #pragma comment(lib, "winmm.lib")
#endif

namespace
{
juce::Colour hsvToColour(float hue, float sat, float val)
{
    hue = std::fmod(hue, 360.0f);
    if (hue < 0.0f) hue += 360.0f;
    float c = val * sat;
    float hp = hue / 60.0f;
    float x = c * (1.0f - std::abs(std::fmod(hp, 2.0f) - 1.0f));
    float r = 0.0f, g = 0.0f, b = 0.0f;
    if (hp < 1.0f)      { r = c; g = x; }
    else if (hp < 2.0f) { r = x; g = c; }
    else if (hp < 3.0f) { g = c; b = x; }
    else if (hp < 4.0f) { g = x; b = c; }
    else if (hp < 5.0f) { r = x; b = c; }
    else                { r = c; b = x; }
    float m = val - c;
    return juce::Colour::fromFloatRGBA(r + m, g + m, b + m, 1.0f);
}

// X-Player classic Serato palette: 8 frequency bands -> 3 weights -> pastel colour.
juce::Colour seratoColourFromBands(const float* b8)
{
    static const float overlap[3][8] = {
        { 1.0f, 1.0f, 0.65f, 0.42f, 0.15f, 0.0f, 0.0f, 0.0f },
        { 0.0f, 0.0f, 0.35f, 0.58f, 0.85f, 0.72f, 0.0f, 0.0f },
        { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.28f, 1.0f, 1.0f }
    };
    static const float emphasis[3] = { 1.0f, 1.05f, 2.5f };
    static const float basis[3][3] = {
        { 1.0f, 0.10f, 0.24f },
        { 0.55f, 1.0f, 0.46f },
        { 0.40f, 0.42f, 1.0f }
    };

    float a[8];
    for (int j = 0; j < 8; ++j)
        a[j] = juce::jlimit(0.0f, 1.0f, b8[j] / 255.0f);

    float w[3] = { 0.0f, 0.0f, 0.0f };
    for (int g = 0; g < 3; ++g)
        for (int j = 0; j < 8; ++j)
            w[g] += (a[j] * a[j]) * overlap[g][j];

    float tot = 0.0f;
    for (int g = 0; g < 3; ++g)
    {
        w[g] = std::sqrt(juce::jmax(0.0f, w[g]));
        tot += w[g];
    }
    if (tot > 1e-9f)
    {
        for (int g = 0; g < 3; ++g) w[g] /= tot;
    }
    else
    {
        w[0] = w[1] = w[2] = 0.34f;
    }

    tot = 0.0f;
    for (int g = 0; g < 3; ++g) { w[g] *= emphasis[g]; tot += w[g]; }
    if (tot > 1e-9f)
        for (int g = 0; g < 3; ++g) w[g] /= tot;

    tot = 0.0f;
    for (int g = 0; g < 3; ++g) { w[g] = std::pow(juce::jmax(w[g], 0.0f), 1.35f); tot += w[g]; }
    if (tot > 1e-9f)
        for (int g = 0; g < 3; ++g) w[g] /= tot;

    float v[3] = { 0.0f, 0.0f, 0.0f };
    for (int g = 0; g < 3; ++g)
        for (int c = 0; c < 3; ++c)
            v[c] += w[g] * basis[g][c];

    float mx = juce::jmax(v[0], v[1], v[2]);
    float mn = juce::jmin(v[0], v[1], v[2]);
    float d = mx - mn;
    float hue = 0.0f;
    if (d > 1e-6f)
    {
        if (mx == v[0])      hue = std::fmod((v[1] - v[2]) / d, 6.0f);
        else if (mx == v[1]) hue = (v[2] - v[0]) / d + 2.0f;
        else                 hue = (v[0] - v[1]) / d + 4.0f;
        hue *= 60.0f;
        if (hue < 0.0f) hue += 360.0f;
    }

    float sat = d / juce::jmax(mx, 1e-6f);
    float lowW = juce::jlimit(0.0f, 1.0f, w[0]);
    float satMax = 0.58f + (0.85f - 0.58f) * std::pow(lowW, 1.5f);
    sat = juce::jmin(sat * 1.6f, satMax);
    return hsvToColour(hue, juce::jlimit(0.0f, 1.0f, sat), 1.0f);
}
} // namespace

OszillosMegaScopeAudioProcessorEditor::OszillosMegaScopeAudioProcessorEditor(OszillosMegaScopeAudioProcessor& p)
    : AudioProcessorEditor(&p), processor(p)
{
    auto setupSlider = [&](juce::Slider& s, juce::Label& l, const juce::String& text, double minV, double maxV, double step, double init) {
        s.setSliderStyle(juce::Slider::LinearHorizontal);
        s.setRange(minV, maxV, step);
        s.setValue(init);
        s.setTextBoxStyle(juce::Slider::TextBoxRight, false, 44, 16);
        l.setText(text, juce::dontSendNotification);
        l.setColour(juce::Label::textColourId, juce::Colours::white);
    };

    setupSlider(speedSlider, speedLabel, "Speed", 0.1, 10.0, 0.1, 1.0);
    setupSlider(gainSlider, gainLabel, "Gain", 0.0, 4.0, 0.01, 1.0);

    audioSourceLabel.setText("Audio Src", juce::dontSendNotification);
    audioSourceLabel.setColour(juce::Label::textColourId, juce::Colours::white);
    refreshDevicesButton.setButtonText("Ref");
    populateAudioSources();

    audioSourceCombo.onChange = [this]() {
        int idx = audioSourceCombo.getSelectedId() - 1;
        juce::StringArray names, ids;
        processor.getLoopbackDevices(names, ids);
        if (idx >= 0 && idx < ids.size())
        {
            processor.loopbackDeviceId = ids[idx];
            processor.stopLoopbackCapture();
            processor.startLoopbackCapture();
        }
    };
    refreshDevicesButton.onClick = [this]() { populateAudioSources(); };

    settingsButton.setButtonText("Settings");
    settingsButton.onClick = [this]() {
        settingsOpen = !settingsOpen;
        settingsButton.setButtonText(settingsOpen ? "Close" : "Settings");
        resized();
        repaint();
    };

    freezeButton.setButtonText("Freeze");
    freezeButton.onClick = [this]() {
        frozen = !frozen;
        processor.frozen.store(frozen);
        freezeButton.setButtonText(frozen ? "Unfreeze" : "Freeze");
        repaint();
    };

    auto add = [&](juce::Component* c) { addAndMakeVisible(c); };
    add(&speedSlider); add(&gainSlider);
    add(&speedLabel); add(&gainLabel);
    add(&audioSourceLabel); add(&audioSourceCombo); add(&refreshDevicesButton);
    add(&settingsButton); add(&freezeButton);

    setSize(processor.windowWidth, processor.windowHeight);
    setResizable(true, true);
    setResizeLimits(360, 180, 3000, 2000);

    fftBuffer.assign((size_t)fftSize * 2, 0.0f);
    fftWindow.resize((size_t)fftSize);
    for (int i = 0; i < fftSize; ++i)
        fftWindow[(size_t)i] = 0.5f - 0.5f * std::cos(2.0f * juce::MathConstants<float>::pi * (float)i / (float)(fftSize - 1));

    // Fixed visual mode: set once, never spammed every tick (host notifications
    // from parameter writes are expensive inside a DAW).
    *processor.useLogScaleParam = false;
    *processor.continuousScrollParam = true;
    *processor.combinedWavesParam = false;
    *processor.showCursorParam = false;
    *processor.bandPassParam = false;
    *processor.soloParam = false;
    *processor.gridModeParam = 0;
    *processor.drawModeParam = 4;
    *processor.detectionVolumeParam = (float)gainSlider.getValue();
    lastGain = (float)gainSlider.getValue();

    fpsWindowStart = juce::Time::getMillisecondCounterHiRes();
    startTimerHz(60);

    // 1 ms system timer resolution: without it Windows wakes the 60 Hz timer
    // at ~15 ms steps and the real repaint rate drops to ~50 fps.
   #if JUCE_WINDOWS
    timeBeginPeriod (1);
   #endif
}

OszillosMegaScopeAudioProcessorEditor::~OszillosMegaScopeAudioProcessorEditor()
{
   #if JUCE_WINDOWS
    timeEndPeriod (1);
   #endif
}

void OszillosMegaScopeAudioProcessorEditor::populateAudioSources()
{
    juce::StringArray names, ids;
    processor.getLoopbackDevices(names, ids);
    audioSourceCombo.clear();
    for (int i = 0; i < names.size(); ++i)
        audioSourceCombo.addItem(names[i], i + 1);
    if (audioSourceCombo.getNumItems() > 0)
        audioSourceCombo.setSelectedId(1, juce::dontSendNotification);
}

void OszillosMegaScopeAudioProcessorEditor::paint(juce::Graphics& g)
{
    // FPS measurement: count real paints per second.
    const double now = juce::Time::getMillisecondCounterHiRes();
    ++frameCount;
    if (now - fpsWindowStart >= 500.0)
    {
        fps = (double)frameCount * 1000.0 / (now - fpsWindowStart);
        frameCount = 0;
        fpsWindowStart = now;
    }

    g.fillAll(processor.colourConfig.backgroundColour);

    auto top = getLocalBounds().reduced(6).removeFromTop(24);
    g.setColour(juce::Colours::white.withAlpha(0.9f));
    g.setFont(juce::Font(14.0f).boldened());
    g.drawText("X WAVEFORM", top, juce::Justification::centred);

    g.setFont(11.0f);
    g.setColour(juce::Colours::white.withAlpha(0.75f));
    juce::String info;
    info << "Peak " << juce::String(peakDb, 1) << " dB   RMS " << juce::String(rmsDb, 1) << " dB   "
         << juce::String(fps, 0) << " FPS";
    g.drawText(info, top.removeFromRight(260), juce::Justification::centredRight);

    juce::Image img;
    {
        std::lock_guard<std::mutex> lk(imageMutex);
        img = renderedImage;
    }
    if (waveformArea.getWidth() > 0 && waveformArea.getHeight() > 0 && img.isValid())
    {
        juce::Graphics::ScopedSaveState ss(g);
        g.reduceClipRegion(waveformArea);
        g.drawImageAt(img, waveformArea.getX(), waveformArea.getY());
    }
}

void OszillosMegaScopeAudioProcessorEditor::resized()
{
    auto bounds = getLocalBounds().reduced(6);
    auto top = bounds.removeFromTop(24);
    settingsButton.setBounds(top.getX(), top.getY() + 1, 72, 22);
    freezeButton.setBounds(top.getX() + 76, top.getY() + 1, 72, 22);

    auto panelVisible = settingsOpen;
    auto setPanelVisible = [&](bool v) {
        speedSlider.setVisible(v); gainSlider.setVisible(v);
        speedLabel.setVisible(v); gainLabel.setVisible(v);
        audioSourceLabel.setVisible(v); audioSourceCombo.setVisible(v);
        refreshDevicesButton.setVisible(v);
    };
    setPanelVisible(panelVisible);

    if (settingsOpen)
    {
        auto row = bounds.removeFromTop(32);
        int x = row.getX();
        int y = row.getY() + 4;
        int comboW = juce::jlimit(90, 200, row.getWidth() / 4);
        audioSourceLabel.setBounds(x, y, 58, 18); x += 58;
        audioSourceCombo.setBounds(x, y, comboW, 22); x += comboW + 2;
        refreshDevicesButton.setBounds(x, y, 32, 22); x += 32 + 10;
        int remaining = juce::jmax(160, row.getRight() - x);
        int groupW = remaining / 2;
        speedLabel.setBounds(x, y, 38, 22); x += 38;
        speedSlider.setBounds(x, y, juce::jmax(40, groupW - 46), 22); x += groupW - 38;
        gainLabel.setBounds(x, y, 32, 22); x += 32;
        gainSlider.setBounds(x, y, juce::jmax(40, row.getRight() - x), 22);
        bounds.removeFromTop(4);
    }

    waveformArea = bounds.reduced(4);
    if (waveformArea.getWidth() < 0) waveformArea.setWidth(0);
    if (waveformArea.getHeight() < 0) waveformArea.setHeight(0);

    processor.windowWidth = getWidth();
    processor.windowHeight = getHeight();
}

void OszillosMegaScopeAudioProcessorEditor::rebuildBandMap(double sr)
{
    const int numBins = fftSize / 2 + 1;
    static const double bandEdges[8] = { 20.0, 80.0, 160.0, 320.0, 640.0, 1280.0, 2560.0, 5120.0 };
    bandOf.assign((size_t)numBins, -1);
    int prevBand = 0;
    for (int b = 0; b < 8; ++b)
    {
        int lo = (int)std::ceil(bandEdges[b] * (double)fftSize / sr);
        int hi = (b < 7) ? (int)std::ceil(bandEdges[b + 1] * (double)fftSize / sr) : numBins;
        lo = juce::jmax(lo, prevBand);
        hi = juce::jmax(hi, lo + 1);
        hi = juce::jmin(hi, numBins);
        if (lo >= numBins) { lo = numBins - 1; hi = numBins; }
        for (int k = lo; k < hi; ++k) bandOf[(size_t)k] = b;
        prevBand = hi;
    }
    bandSampleRate = sr;
}

void OszillosMegaScopeAudioProcessorEditor::updateSnapshot(int windowSamples)
{
    processor.getCapturedStereo(snapL, snapR, windowSamples);
    snapWindowSamples = windowSamples;

    const int n = (int)snapL.size();

    float framePeak = 0.0f, peak = 0.0f;
    double sumSq = 0.0;
    for (int i = 0; i < n; ++i)
    {
        float l = snapL[(size_t)i];
        float r = snapR[(size_t)i];
        float al = std::abs(l), ar = std::abs(r);
        framePeak = juce::jmax(framePeak, juce::jmax(al, ar));
        peak = juce::jmax(peak, al);
        sumSq += (double)l * l;
    }
    peakDb = 20.0f * std::log10(peak + 1e-12f);
    rmsDb = 20.0f * std::log10((float)std::sqrt(sumSq / (double)juce::jmax(1, n)) + 1e-12f);

    if (framePeak > agcPeak) agcPeak = framePeak;
    else agcPeak = juce::jmax(framePeak, agcPeak * 0.99f);
    agcPeak = juce::jmax(agcPeak, 0.01f);
}

void OszillosMegaScopeAudioProcessorEditor::renderWaveform(int w, int h, bool full)
{
    const int n = (int)snapL.size();
    if (n <= 0 || w < 1 || h < 2) { renderInProgress.store(false); return; }

    const float sr = juce::jmax(1000.0f, (float)processor.currentSampleRate);
    if (bandOf.empty() || std::abs(bandSampleRate - (double)sr) > 1.0)
        rebuildBandMap((double)sr);

    const int windowSamples = snapWindowSamples;
    const float detVol = juce::jlimit(0.0f, 4.0f, currentRenderGain);
    const float autoGain = (0.95f / agcPeak) * detVol;

    const int64_t tw = processor.totalWritten.load();

    // Decide whether we need a full redraw or can scroll incrementally.
    bool doFull = full || !haveWaveImage || w != scrollW || h != scrollH
                  || windowSamples != scrollWs || std::abs(cachedSpeed - lastSpeed) > 1e-6f;

    int scrollK = 0;
    if (!doFull)
    {
        int64_t D = tw - lastTotalWritten;
        if (D <= 0) { renderInProgress.store(false); return; }
        scrollAccum += (float)D * (float)w / (float)windowSamples;
        scrollK = (int)scrollAccum;
        if (scrollK < 1) { renderInProgress.store(false); return; }
        if (scrollK >= w) { doFull = true; scrollK = 0; }
        else scrollAccum -= (float)scrollK;
    }

    // Ensure waveImage exists with correct size.
    if (doFull || !waveImage.isValid() || waveImage.getWidth() != w || waveImage.getHeight() != h)
    {
        waveImage = juce::Image(juce::Image::RGB, w, h, true);
        doFull = true;
    }

    juce::Image::BitmapData bmp(waveImage, juce::Image::BitmapData::writeOnly);
    if (doFull)
        std::memset(bmp.data, 0, (size_t)bmp.lineStride * (size_t)h);
    else
    {
        // Scroll existing content left by scrollK pixels.
        for (int y = 0; y < h; ++y)
        {
            uint8_t* row = bmp.getLinePointer(y);
            std::memmove(row, row + (size_t)scrollK * bmp.pixelStride,
                         (size_t)(w - scrollK) * bmp.pixelStride);
            std::memset(row + (size_t)(w - scrollK) * bmp.pixelStride, 0,
                        (size_t)scrollK * bmp.pixelStride);
        }
    }

    // ---- 8-band FFT analysis over the snapshot (X-Player model) ----
    const int numBins = fftSize / 2 + 1;
    float winSumSq = 0.0f;
    for (float s : fftWindow) winSumSq += s * s;
    const float norm = 2.0f / ((float)fftSize * juce::jmax(winSumSq, 1e-9f));

    const int hop = juce::jmax(fftHop, windowSamples / 96);
    const int numFrames = (windowSamples >= fftSize) ? (1 + (windowSamples - fftSize) / hop) : 1;
    frameBands.assign((size_t)numFrames * 8, 0.0f);
    const int frameLen = juce::jmin(windowSamples, fftSize);
    for (int f = 0; f < numFrames; ++f)
    {
        const int fs = f * hop;
        const int avail = juce::jlimit(0, frameLen, n - fs);
        std::fill(fftBuffer.begin(), fftBuffer.end(), 0.0f);
        for (int i = 0; i < avail; ++i)
        {
            float mono = 0.5f * (snapL[(size_t)(fs + i)] + snapR[(size_t)(fs + i)]);
            fftBuffer[(size_t)i] = mono * fftWindow[(size_t)i];
        }
        fft.performRealOnlyForwardTransform(fftBuffer.data(), true);

        float bp[8] = { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
        for (int k = 0; k < numBins; ++k)
        {
            int b = bandOf[(size_t)k];
            if (b < 0) continue;
            float re = fftBuffer[(size_t)(2 * k)];
            float im = fftBuffer[(size_t)(2 * k + 1)];
            bp[b] += (re * re + im * im) * norm;
        }
        for (int b = 0; b < 8; ++b)
        {
            float amp = std::sqrt(juce::jmax(bp[b] * 2.0f, 0.0f)) * 4.0f;
            frameBands[(size_t)(f * 8 + b)] = juce::jlimit(0.0f, 1.0f, amp) * 255.0f;
        }
    }

    // ---- Per-column peaks (L above centre, R below) and colours ----
    const int yc = h / 2;
    const int halfBase = juce::jmax(1, h / 2 - 2);
    const int gap = 1;

    int xStart = doFull ? 0 : (w - scrollK);
    int xEnd = w;

    float prevBcol[8] = { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
    bool havePrevBcol = false;
    // Seed prevBcol from the column just left of the new region for continuity.
    if (!doFull && xStart > 0)
    {
        // approximate: leave zero (smoothing still helps)
    }

    for (int x = xStart; x < xEnd; ++x)
    {
        int s0 = (int)((juce::int64)x * windowSamples / w);
        int s1 = (int)((juce::int64)(x + 1) * windowSamples / w);
        if (s1 <= s0) s1 = s0 + 1;
        s0 = juce::jlimit(0, windowSamples - 1, s0);
        s1 = juce::jlimit(s0 + 1, windowSamples, s1);

        float peakL = 0.0f, peakR = 0.0f;
        for (int i = s0; i < s1 && i < n; ++i)
        {
            peakL = juce::jmax(peakL, std::abs(snapL[(size_t)i]));
            peakR = juce::jmax(peakR, std::abs(snapR[(size_t)i]));
        }

        float shapedL = juce::jlimit(0.0f, 1.0f, peakL * autoGain / 1.2f);
        float shapedR = juce::jlimit(0.0f, 1.0f, peakR * autoGain / 1.2f);
        int hL = (int)std::round(juce::jmin(1.0f, shapedL * 1.5f) * (float)halfBase);
        int hR = (int)std::round(juce::jmin(1.0f, shapedR * 1.5f) * (float)halfBase);
        if (peakL <= 1e-4f) hL = 0;
        if (peakR <= 1e-4f) hR = 0;

        float bcol[8] = { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
        int f0 = (int)std::floor((s0 - fftSize * 0.5f) / (float)hop);
        int f1 = (int)std::ceil((s1 - fftSize * 0.5f) / (float)hop);
        f0 = juce::jlimit(0, juce::jmax(0, numFrames - 1), f0);
        f1 = juce::jlimit(0, numFrames, f1);
        f1 = juce::jmax(f1, f0 + 1);
        const int cnt = juce::jmax(1, f1 - f0);
        for (int f = f0; f < f1 && f < numFrames; ++f)
            for (int b = 0; b < 8; ++b)
                bcol[b] += frameBands[(size_t)(f * 8 + b)] / (float)cnt;

        if (havePrevBcol)
            for (int b = 0; b < 8; ++b)
                bcol[b] = 0.3f * bcol[b] + 0.7f * prevBcol[b];
        for (int b = 0; b < 8; ++b) prevBcol[b] = bcol[b];
        havePrevBcol = true;

        juce::Colour baseColour = seratoColourFromBands(bcol);

        auto plot = [&](int yTop, int yBottom, int height, bool leftSide)
        {
            if (height <= 0) return;
            for (int y = juce::jmax(0, yTop); y < juce::jmin(h, yBottom); ++y)
            {
                float d = leftSide ? (float)(yc - y) / (float)height
                                   : (float)(y - (yc + gap)) / (float)height;
                d = juce::jlimit(0.0f, 1.0f, d);
                float fade = 1.0f - 0.3f * d * d;
                juce::Colour c = baseColour.withMultipliedBrightness(fade);
                uint8_t* px = bmp.getLinePointer(y) + x * bmp.pixelStride;
                px[0] = c.getBlue();
                px[1] = c.getGreen();
                px[2] = c.getRed();
            }
        };

        plot(yc - hL, yc, hL, true);
        plot(yc + gap, yc + gap + hR, hR, false);
    }

    {

        std::lock_guard<std::mutex> lk(imageMutex);
        renderedImage = waveImage;
    }
    // Update scroll state.
    scrollW = w; scrollH = h; scrollWs = windowSamples; lastSpeed = cachedSpeed;
    lastTotalWritten = tw;
    haveWaveImage = true;
    renderInProgress.store(false);
    juce::MessageManager::callAsync([this]() { repaint(); });
}

void OszillosMegaScopeAudioProcessorEditor::timerCallback()
{
    const float currentGain = (float)gainSlider.getValue();
    if (currentGain != lastGain)
    {
        lastGain = currentGain;
        *processor.detectionVolumeParam = currentGain;
    }

    const int w = waveformArea.getWidth();
    const int h = waveformArea.getHeight();
    if (w < 2 || h < 2) { repaint(); return; }

    const float sr = juce::jmax(1000.0f, (float)processor.currentSampleRate);
    const float speed = juce::jmax(0.1f, (float)speedSlider.getValue());
    const float gain = (float)gainSlider.getValue();

    // Fixed visible window (~4 beats at 120 BPM divided by speed).
    int windowSamples = (int)(sr * 2.0f / speed);
    windowSamples = juce::jlimit(2048, 524288, windowSamples);

    // Sliding window: refresh the snapshot with the latest audio every frame
    // so the waveform scrolls smoothly instead of jumping every few seconds.

    if (w >= 2 && h >= 2 && !frozen)
    {
        if (!renderInProgress.load())
            updateSnapshot(windowSamples);
        if (!renderInProgress.load())
        {
            currentRenderGain = gain;
            renderInProgress.store(true);
            cachedW = w; cachedH = h; cachedSpeed = speed; cachedGain = gain;
            snapWindowSamples = windowSamples;
            std::thread([this, w, h]() { try { renderWaveform(w, h, false); } catch (...) { renderInProgress.store(false); } }).detach();
        }
    }

    repaint();
}
