#include "UpdatePrompts.h"

#include "UpdateCheck.h"
#include "Windows.h"

namespace Celine::Lean
{
    namespace
    {
        /** Starts this launch's check if the user said yes and it has not started already. */
        void startIfEnabled()
        {
            if (UpdateCheck::Session::hasStarted() || ! UpdateCheck::Preferences().isEnabled())
                return;

            UpdateCheck::Session::startIfNeeded();
        }
    }

    UpdatePrompts::UpdatePrompts (juce::Component& owner) : editor (owner)
    {
    }

    UpdatePrompts::~UpdatePrompts()
    {
        // The modal manager sees the deletion and does not delete it again.
        if (openPrompt != nullptr)
            delete openPrompt.getComponent();
    }

    void UpdatePrompts::poll()
    {
        // Only with the window on screen, and one question at a time.
        if (! editor.isShowing() || openPrompt != nullptr)
            return;

        if (! questionChecked)
        {
            questionChecked = true;
            offerOnFirstRun();
            startIfEnabled();
        }
        else if (const auto release = UpdateCheck::Session::takeUpdateToAnnounce())
        {
            announce (release->version);
        }
    }

    juce::PopupMenu::Item UpdatePrompts::menuItem()
    {
        // Whether to look for a newer version once each time the plugin starts.
        juce::PopupMenu::Item item ("Check for updates at launch");
        item.isTicked = UpdateCheck::Preferences().isEnabled();
        item.setAction ([wasOn = item.isTicked]
        {
            UpdateCheck::Preferences().setEnabled (! wasOn);

            // This launch too, if it has not checked already.
            if (! wasOn)
                startIfEnabled();
        });

        return item;
    }

    void UpdatePrompts::offerOnFirstRun()
    {
        UpdateCheck::Preferences preferences;

        if (preferences.hasBeenOffered())
            return;

        // Marked as soon as it is asked: closing the question leaves the checks off, and it is
        // not asked again.
        preferences.markOffered();

        const auto name = UpdateCheck::productName();

        openPrompt = showPrompt (
            &editor, name + " updates", "Check for updates?",
            "Check for a newer version of " + name + " when it starts?\n\n"
                "You can change this later in the settings menu.",
            { "Check for updates", "No thanks" },
            [] (int choice)
            {
                if (choice != 0)
                    return;

                UpdateCheck::Preferences().setEnabled (true);

                // And this launch too.
                startIfEnabled();
            });
    }

    void UpdatePrompts::announce (const juce::String& version)
    {
        // Turned off in another window meanwhile.
        if (! UpdateCheck::Preferences().isEnabled())
            return;

        const auto name = UpdateCheck::productName();

        openPrompt = showPrompt (
            &editor, name + " update", "Update available",
            name + " " + version + " is out. You have " + UpdateCheck::installedVersion() + ".",
            { "Download", "Remind me later", "Turn off update checks" },
            [] (int choice)
            {
                // The releases page rather than a file: the right download depends on the machine.
                if (choice == 0)
                    UpdateCheck::releasesPage().launchInDefaultBrowser();
                else if (choice == 2)
                    UpdateCheck::Preferences().setEnabled (false);

                // "Remind me later", or closing it, does nothing: the next launch asks again.
            });
    }
}
