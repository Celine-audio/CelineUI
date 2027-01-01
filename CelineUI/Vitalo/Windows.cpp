#include "Windows.h"

#include <CelineUI/Fonts.h>
#include <CelineUI/Theme.h>

namespace Celine::Vitalo
{
    juce::DocumentWindow* showPrompt (juce::Component* around, const juce::String& windowTitle,
                                      const juce::String& sectionTitle, const juce::String& message,
                                      const juce::StringArray& choices, std::function<void (int)> onChoice)
    {
        juce::DialogWindow::LaunchOptions options;
        options.dialogTitle = windowTitle;
        options.dialogBackgroundColour = Theme::chrome();
        options.escapeKeyTriggersCloseButton = true;
        options.useNativeTitleBar = true;
        options.resizable = false;
        options.componentToCentreAround = around;
        options.content.setOwned (new PromptPanel (sectionTitle, message, choices, std::move (onChoice)));

        // Async and self-deleting: a modal loop inside a host is how you hang a DAW.
        auto* window = options.launchAsync();

        if (window != nullptr)
        {
            window->toFront (true);

            juce::MessageManager::callAsync ([safe = juce::Component::SafePointer<juce::DialogWindow> (window)]
            {
                if (safe != nullptr && safe->isVisible() && safe->isCurrentlyModal (true))
                    safe->toFront (true);
            });
        }

        return window;
    }
}
