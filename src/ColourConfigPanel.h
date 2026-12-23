#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

class ColourConfigPanel : public juce::Component
{
public:
    ColourConfigPanel(OszillosMegaScopeAudioProcessor& proc);
    ~ColourConfigPanel() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

    std::function<void()> onColoursChanged;

private:
    OszillosMegaScopeAudioProcessor& processor;

    struct ColourRow
    {
        juce::Label label;
        juce::TextButton colourButton;
        juce::String name;
        juce::Colour* colourPtr = nullptr;
    };

    std::vector<std::unique_ptr<ColourRow>> rows;

    void openColourSelector(juce::Colour* colourPtr, juce::TextButton* button);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ColourConfigPanel)
};