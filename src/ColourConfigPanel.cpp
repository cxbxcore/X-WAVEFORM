#include "ColourConfigPanel.h"

ColourConfigPanel::ColourConfigPanel(OszillosMegaScopeAudioProcessor& proc)
    : processor(proc)
{
    auto& cc = processor.colourConfig;

    struct Entry { const char* name; juce::Colour* ptr; const char* label; };
    std::vector<Entry> entries = {
        { "backgroundColour", &cc.backgroundColour, "Background" },
        { "barLineColour", &cc.barLineColour, "Bar Line" },
        { "beatLineColour", &cc.beatLineColour, "Beat Line" },
        { "subLineColour", &cc.subLineColour, "Sub Line" },
        { "cursorColour", &cc.cursorColour, "Cursor" },
        { "decibelBaseLineColour", &cc.decibelBaseLineColour, "dB Base" },
        { "decibelLineColour", &cc.decibelLineColour, "dB Line" },
        { "zeroDecibelsLineColour", &cc.zeroDecibelsLineColour, "0 dB Line" },
    };

    for (auto& e : entries)
    {
        auto row = std::make_unique<ColourRow>();
        row->name = e.name;
        row->colourPtr = e.ptr;
        row->label.setText(e.label, juce::dontSendNotification);
        row->label.setColour(juce::Label::textColourId, juce::Colours::white);
        addAndMakeVisible(row->label);

        row->colourButton.setButtonText("");
        row->colourButton.setColour(juce::TextButton::buttonColourId, *e.ptr);
        auto ptr = e.ptr;
        auto* btn = &row->colourButton;
        row->colourButton.onClick = [this, ptr, btn]() { openColourSelector(ptr, btn); };
        addAndMakeVisible(row->colourButton);

        rows.push_back(std::move(row));
    }

    setSize(220, (int)rows.size() * 32 + 10);
}

ColourConfigPanel::~ColourConfigPanel() {}

void ColourConfigPanel::openColourSelector(juce::Colour* colourPtr, juce::TextButton* button)
{
    juce::DialogWindow::LaunchOptions options;
    options.dialogTitle = "Pick Colour";
    options.dialogBackgroundColour = juce::Colour(0xFF2A2A2A);
    options.content.setOwned (new juce::Component());
    options.content->setSize(280, 300);
    options.componentToCentreAround = button;

    auto* selector = new juce::ColourSelector(
        juce::ColourSelector::showColourAtTop
        | juce::ColourSelector::showSliders
        | juce::ColourSelector::showColourspace);
    selector->setSize(280, 260);
    selector->setCurrentColour(*colourPtr);
    options.content->addAndMakeVisible(selector);

    auto* okBtn = new juce::TextButton("OK");
    okBtn->setBounds(100, 265, 80, 28);
    okBtn->onClick = [selector, colourPtr, button, this]() {
        *colourPtr = selector->getCurrentColour();
        button->setColour(juce::TextButton::buttonColourId, *colourPtr);
        if (onColoursChanged) onColoursChanged();
        repaint();
        if (auto* dw = button->findParentComponentOfClass<juce::DialogWindow>())
            dw->exitModalState(0);
    };
    options.content->addAndMakeVisible(okBtn);

    options.launchAsync();
}

void ColourConfigPanel::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xFF1A1A1A));
    g.setColour(juce::Colours::white);
    g.setFont(juce::Font(14.0f).boldened());
    g.drawText("Colour Config", getLocalBounds().removeFromTop(24), juce::Justification::centred);
}

void ColourConfigPanel::resized()
{
    auto bounds = getLocalBounds().reduced(8);
    bounds.removeFromTop(24);
    int rowH = 28;
    for (auto& row : rows)
    {
        auto r = bounds.removeFromTop(rowH);
        row->label.setBounds(r.removeFromLeft(100));
        r.removeFromLeft(8);
        row->colourButton.setBounds(r.removeFromLeft(40));
        bounds.removeFromTop(4);
    }
}