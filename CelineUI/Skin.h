#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>

namespace Celine
{
    /**
        The windows every skin draws, and the one shape each is opened with. A skin (LEAN,
        VITALO) is free in how its windows look and not in which windows there are: the house's
        own machinery -- the update check's questions today -- opens them through this, and so
        works in every skin without knowing which one it is in.

        A skin declares its set as `inline constexpr Celine::Skin skin { ... }` beside the
        functions, which is also what checks their signatures: one that drifts stops compiling.
    */
    struct Skin
    {
        /** About: the product, its version, its build and the notices. Centred on `around`. */
        using ShowWindow = void (*) (juce::Component* around);

        /** A question with `choices` for answers, the first the one Return presses and the one a
            skin puts forward. `onChoice` is called exactly once: with the index chosen, or -1
            when the window is closed without an answer. `sectionTitle` heads the message, as the
            skin heads things. Returns the window, which deletes itself. */
        using ShowPrompt = juce::DocumentWindow* (*) (juce::Component* around, const juce::String& windowTitle,
                                                      const juce::String& sectionTitle, const juce::String& message,
                                                      const juce::StringArray& choices, std::function<void (int)> onChoice);

        ShowWindow showAboutWindow;
        ShowWindow showThemeWindow;
        ShowPrompt showPrompt;
    };
}
