#if JucePlugin_Build_Standalone

#define JUCE_USE_CUSTOM_PLUGIN_STANDALONE_APP 1

#include <juce_core/system/juce_TargetPlatform.h>
#include <juce_audio_plugin_client/detail/juce_IncludeSystemHeaders.h>
#include <juce_audio_plugin_client/detail/juce_IncludeModuleHeaders.h>
#include <juce_gui_basics/native/juce_WindowsHooks_windows.h>
#include <juce_audio_plugin_client/detail/juce_PluginUtilities.h>
#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include "juce_StandaloneFilterWindow.h" // project copy: hides MIDI input options

namespace juce
{

class StandaloneFilterApp final : public JUCEApplication
{
public:
    StandaloneFilterApp()
    {
        PropertiesFile::Options options;
        options.applicationName     = CharPointer_UTF8 (JucePlugin_Name);
        options.filenameSuffix      = ".settings";
        options.osxLibrarySubFolder = "Application Support";
#if JUCE_LINUX || JUCE_BSD
        options.folderName          = "~/.config";
#else
        options.folderName          = "";
#endif
        appProperties.setStorageParameters (options);
    }

    const String getApplicationName() override              { return CharPointer_UTF8 (JucePlugin_Name); }
    const String getApplicationVersion() override           { return JucePlugin_VersionString; }
    bool moreThanOneInstanceAllowed() override              { return true; }
    void anotherInstanceStarted (const String&) override    {}

    StandaloneFilterWindow* createWindow()
    {
        if (Desktop::getInstance().getDisplays().displays.isEmpty())
        {
            jassertfalse;
            return nullptr;
        }
        return new StandaloneFilterWindow (getApplicationName(),
                                           LookAndFeel::getDefaultLookAndFeel().findColour (ResizableWindow::backgroundColourId),
                                           createPluginHolder());
    }

    std::unique_ptr<StandalonePluginHolder> createPluginHolder()
    {
        constexpr auto autoOpenMidiDevices = false;
        const Array<StandalonePluginHolder::PluginInOuts> channelConfig; // default 2/2, but we want no feedback
        // Override: force 0 input channels to avoid feedback/mute UI; keep 1 output.
        StandalonePluginHolder::PluginInOuts io { 0, 1 };
        const Array<StandalonePluginHolder::PluginInOuts> cfg (&io, 1);

        auto holder = std::make_unique<StandalonePluginHolder> (appProperties.getUserSettings(),
                                                               false,
                                                               String{},
                                                               nullptr,
                                                               cfg,
                                                               autoOpenMidiDevices);
        // Ensure input is not muted notification irrelevant (no input)
        holder->getMuteInputValue().setValue (false);
        return holder;
    }

    void initialise (const String&) override
    {
        mainWindow = rawToUniquePtr (createWindow());
        if (mainWindow != nullptr)
        {
            mainWindow->setVisible (true);
        }
        else
        {
            pluginHolder = createPluginHolder();
        }
    }

    void shutdown() override
    {
        pluginHolder = nullptr;
        mainWindow = nullptr;
        appProperties.saveIfNeeded();
    }

    void systemRequestedQuit() override
    {
        if (pluginHolder != nullptr)
            pluginHolder->savePluginState();
        if (mainWindow != nullptr)
            mainWindow->pluginHolder->savePluginState();
        if (ModalComponentManager::getInstance()->cancelAllModalComponents())
        {
            Timer::callAfterDelay (100, []()
            {
                if (auto app = JUCEApplicationBase::getInstance())
                    app->systemRequestedQuit();
            });
        }
        else
        {
            quit();
        }
    }

protected:
    ApplicationProperties appProperties;
    std::unique_ptr<StandaloneFilterWindow> mainWindow;
private:
    std::unique_ptr<StandalonePluginHolder> pluginHolder;
};

} // namespace juce

JUCE_CREATE_APPLICATION_DEFINE (juce::StandaloneFilterApp)

#endif