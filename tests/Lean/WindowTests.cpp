#include "helpers/test_helpers.h"

#include <CelineUI/Lean/Windows.h>
#include <CelineUI/LookAndFeelBase.h>
#include <CelineUI/ThemePalette.h>
#include <ui/PluginLookAndFeel.h>

#include <catch2/catch_test_macros.hpp>

#include <map>

/*
    LEAN's windows, drawn without opening them: a desktop window is not
    something a test runner on a build machine can be relied on to have. Each is rendered in the
    look its window gives it, written out as a picture to look at, and held to the same rule the
    kit's ThemeReachTests holds the editor to -- every colour on it follows the theme.
*/
namespace
{
    juce::Image render (juce::Component& c)
    {
        return c.createComponentSnapshot (c.getLocalBounds(), true, 2.0f);
    }

    juce::File save (const juce::Image& image, const juce::String& name)
    {
        const auto file = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile (name);
        file.deleteFile();

        if (auto stream = std::unique_ptr<juce::FileOutputStream> (file.createOutputStream()))
            juce::PNGImageFormat().writeImageToStream (image, *stream);

        return file;
    }

    /** As ThemeReachTests moves a colour: somewhere no role ships and no two roles collide. */
    juce::Colour movedFrom (juce::Colour c)
    {
        return juce::Colour (c.getGreen(), c.getBlue(), (juce::uint8) (255 - c.getRed()));
    }

    /** The shipped colours still on screen once every role has been moved, by name. Only roles
        that cover a few pixels count: one pixel of a shipped grey is an anti-aliased edge between
        two moved ones, not a colour somebody forgot. */
    juce::StringArray stuckColours (juce::Component& c, const juce::RectangleList<int>& asSupplied = {})
    {
        using namespace Celine::Theme;

        for (size_t i = 0; i < numRoles; ++i)
            palette().set ((Role) i, movedFrom (juce::Colour (info()[i].shipped)));

        palette().sendSynchronousChangeMessage();

        // What the window does on a theme change: the look re-reads what JUCE is told rather
        // than asks for, then every child hears of it.
        if (auto* look = dynamic_cast<LookAndFeelBase*> (&c.getLookAndFeel()))
            look->applyPalette();

        c.sendLookAndFeelChange();

        const auto shot = c.createComponentSnapshot (c.getLocalBounds(), true, 1.0f);

        // How many pixels of each colour, and the box round them, so a failure says where to look.
        std::map<juce::uint32, std::pair<int, juce::Rectangle<int>>> counts;
        {
            const juce::Image::BitmapData data (shot, juce::Image::BitmapData::readOnly);

            for (int y = 0; y < shot.getHeight(); ++y)
                for (int x = 0; x < shot.getWidth(); ++x)
                {
                    // Other people's artwork keeps its own colours, and its anti-aliasing can land
                    // on a shipped grey by coincidence -- Linux's renderer does, on the LV2 mark.
                    if (asSupplied.containsPoint ({ x, y }))
                        continue;

                    auto& [count, box] = counts[data.getPixelColour (x, y).getARGB()];
                    box = count++ == 0 ? juce::Rectangle<int> (x, y, 1, 1) : box.getUnion ({ x, y, 1, 1 });
                }
        }

        juce::StringArray stuck;

        for (size_t i = 0; i < numRoles; ++i)
            if (auto it = counts.find (juce::Colour (info()[i].shipped).getARGB()); it != counts.end() && it->second.first > 20)
                stuck.add (juce::String (info()[i].key) + " (" + juce::String (it->second.first) + " px in "
                           + it->second.second.toString() + ")");

        palette().reset();
        palette().sendSynchronousChangeMessage();

        if (auto* look = dynamic_cast<LookAndFeelBase*> (&c.getLookAndFeel()))
            look->applyPalette();

        return stuck;
    }

    /** A page in the look its window gives it. */
    template <typename Page>
    struct Shown
    {
        template <typename... Args>
        explicit Shown (Args&&... args) : page (std::forward<Args> (args)...) { page.setLookAndFeel (&look); }
        ~Shown() { page.setLookAndFeel (nullptr); }

        PluginLookAndFeel look;
        Page page;
    };
}

TEST_CASE ("The windows draw in the page's look", "[ui][windows]")
{
    SECTION ("About")
    {
        Shown<Celine::Lean::AboutPage> about;
        WARN (save (render (about.page), "window-about.png").getFullPathName());
        CHECK (stuckColours (about.page, about.page.getMarkAreas()).joinIntoString (", ") == "");
    }

    SECTION ("Theme")
    {
        Shown<Celine::Lean::ThemePage> theme;
        WARN (save (render (theme.page), "window-theme.png").getFullPathName());
        CHECK (stuckColours (theme.page).joinIntoString (", ") == "");
    }

    SECTION ("A question")
    {
        Shown<Celine::Lean::PromptPage> prompt ("Unsaved theme",
                                      "The theme has been changed and not saved. Closing without saving will discard the changes.",
                                      juce::StringArray { "Save", "Discard", "Cancel" });
        WARN (save (render (prompt.page), "window-prompt.png").getFullPathName());
        CHECK (stuckColours (prompt.page).joinIntoString (", ") == "");
    }

    SECTION ("The update question")
    {
        Shown<Celine::Lean::PromptPage> prompt ("Check for updates?",
                                      "Check for a newer version of " + juce::String (JucePlugin_Name) + " when it starts?\n\n"
                                      "You can change this later in the settings menu.",
                                      juce::StringArray { "Check for updates", "No thanks" });
        WARN (save (render (prompt.page), "window-updates.png").getFullPathName());
    }
}

TEST_CASE ("A question is answered once, and closing it is an answer", "[ui][windows]")
{
    Celine::Lean::PromptPage prompt ("Question", "Words.", { "Yes", "No" });

    juce::Array<int> answers;
    prompt.onChoice = [&] (int choice) { answers.add (choice); };

    // Not in a window, so nothing closes; the page still says what was chosen, once.
    bool closed = false;
    prompt.confirmClose ([&] (bool allowed) { closed = allowed; });
    prompt.confirmClose ([&] (bool allowed) { closed = allowed; });

    CHECK (closed);
    CHECK (answers == juce::Array<int> { -1 });
}

TEST_CASE ("ThemePage lists LEAN roles first, mirrors edits live, and updates while typing hex", "[ui][windows][theme]")
{
    using namespace Celine::Theme;

    const auto suiteFile = Palette::storedFile();
    const auto tempFile = juce::File::getSpecialLocation (juce::File::tempDirectory)
                              .getChildFile ("celine-lean-theme-live-test.celthm");
    tempFile.deleteFile();
    Palette::useFileForTesting (tempFile);

    const struct Cleanup
    {
        juce::File orig, tmp;
        ~Cleanup()
        {
            palette().reset();
            Palette::useFileForTesting (orig);
            tmp.deleteFile();
        }
    } cleanup { suiteFile, tempFile };

    const auto flushAsync = []
    {
        bool done = false;
        juce::MessageManager::callAsync ([&done] { done = true; });
        const auto deadline = juce::Time::getMillisecondCounter() + 2000;

        while (! done && juce::Time::getMillisecondCounter() < deadline)
            juce::MessageManager::getInstance()->runDispatchLoopUntil (10);
    };

    palette().reset();
    palette().store();
    palette().dispatchPendingMessages();
    flushAsync();
    REQUIRE_FALSE (palette().hasUnsavedChanges());

    Shown<Celine::Lean::ThemePage> theme;

    // Find every TextEditor inside the theme list: the first row must be phWindow ("Window"),
    // not a legacy VITALO shared role, and the count must omit the 18 VITALO-only shared roles.
    std::vector<juce::TextEditor*> editors;
    std::function<void (juce::Component&)> collectEditors = [&] (juce::Component& c)
    {
        if (auto* ed = dynamic_cast<juce::TextEditor*> (&c))
            editors.push_back (ed);

        for (auto* child : c.getChildren())
            collectEditors (*child);
    };
    collectEditors (theme.page);

    REQUIRE (editors.size() == numRoles - 18);

    // First row corresponds to phWindow: typing a 6-digit hex updates phWindow AND its paired
    // legacy role (headerBackground) immediately without pressing Return.
    const auto shippedWindowHex = "#" + juce::Colour (info()[(size_t) Role::phWindow].shipped).toDisplayString (false).toLowerCase();
    CHECK (editors.front()->getText() == shippedWindowHex);

    editors.front()->setText ("#243546", true);
    flushAsync();

    CHECK (palette().get (Role::phWindow) == juce::Colour (0xff243546));
    CHECK (palette().get (Role::headerBackground) == juce::Colour (0xff243546));
    CHECK (palette().hasUnsavedChanges());

    // Typing a partial 3-digit prefix must NOT flash an expanded 3-digit colour mid-typing.
    editors.front()->setText ("#abc", true);
    flushAsync();
    CHECK (palette().get (Role::phWindow) == juce::Colour (0xff243546));

    // Pressing Return commits valid 3-digit shorthand as well.
    if (editors.front()->onReturnKey)
        editors.front()->onReturnKey();

    CHECK (palette().get (Role::phWindow) == juce::Colour (0xffaabbcc));
    CHECK (palette().get (Role::headerBackground) == juce::Colour (0xffaabbcc));
}

TEST_CASE ("ThemePage confirmClose does not stack duplicate prompts", "[ui][windows]")
{
    if (juce::Desktop::getInstance().getDisplays().displays.isEmpty())
        return;

    using namespace Celine::Theme;

    const auto suiteFile = Palette::storedFile();
    const auto tempFile = juce::File::getSpecialLocation (juce::File::tempDirectory)
                              .getChildFile ("celine-lean-theme-close-test.celthm");
    tempFile.deleteFile();
    Palette::useFileForTesting (tempFile);

    const struct Cleanup
    {
        juce::File orig, tmp;
        ~Cleanup()
        {
            juce::ModalComponentManager::getInstance()->cancelAllModalComponents();
            palette().reset();
            Palette::useFileForTesting (orig);
            tmp.deleteFile();
        }
    } cleanup { suiteFile, tempFile };

    palette().reset();
    palette().store();
    palette().set (Role::phPage, juce::Colour (0xff334455));
    REQUIRE (palette().hasUnsavedChanges());

    auto* themeWin = Celine::Lean::openWindow ("Theme", std::make_unique<Celine::Lean::ThemePage>(), nullptr, true);
    REQUIRE (themeWin != nullptr);
    CHECK (themeWin->isCurrentlyModal (true));

    // Closing with unsaved changes opens the prompt on top of the theme window as the new
    // foremost modal component (never buried behind it).
    themeWin->closeButtonPressed();
    auto* prompt = juce::Component::getCurrentlyModalComponent();
    REQUIRE (prompt != nullptr);
    CHECK (prompt != themeWin);
    CHECK (prompt->isVisible());
    CHECK (juce::ModalComponentManager::getInstance()->getNumModalComponents() == 2);

    // Clicking close a second time must not stack a third modal prompt.
    themeWin->closeButtonPressed();
    CHECK (juce::ModalComponentManager::getInstance()->getNumModalComponents() == 2);
    CHECK (juce::Component::getCurrentlyModalComponent() == prompt);

    juce::ModalComponentManager::getInstance()->cancelAllModalComponents();
    juce::MessageManager::getInstance()->runDispatchLoopUntil (50);
}
