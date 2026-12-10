#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace Celine::Lean
{
    /**
        The update check's two questions, for an editor to hold: whether to check at all, asked
        once per machine the first time a window is on screen, and "a new version is out" when
        this launch's check found one. Both in LEAN's prompt window (`showPrompt`), one at a time.

        The editor holds one, calls `poll()` from a timer it already runs, and adds `menuItem()`
        to its settings menu. Nothing is asked from a constructor: a window not yet on screen has
        nobody in front of it, and a test editor never is, so tests never touch the network.

        The rules are UpdateCheck's: off until the user says yes, closing the question is a no,
        one request per process at most.
    */
    class UpdatePrompts
    {
    public:
        /** `editor` is what the windows are centred on and what has to be showing before
            anything is asked. It has to outlive this. */
        explicit UpdatePrompts (juce::Component& editor);

        /** A question still up goes with the window: it is a desktop window of its own, and
            nothing else would close it. */
        ~UpdatePrompts();

        /** Asks the first-run question once the editor is on screen, then announces a newer
            release when the check finds one. Cheap: call it from the editor's timer. */
        void poll();

        /** "Check for updates at launch", ticked as the preference stands. Turning it on also
            starts this launch's check, if it has not run. */
        juce::PopupMenu::Item menuItem();

        /** True while a question or notice is on screen. */
        bool isPromptOpen() const noexcept { return openPrompt != nullptr; }

    private:
        void offerOnFirstRun();
        void announce (const juce::String& version);

        juce::Component& editor;
        bool questionChecked = false;
        juce::Component::SafePointer<juce::DocumentWindow> openPrompt;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (UpdatePrompts)
    };
}
