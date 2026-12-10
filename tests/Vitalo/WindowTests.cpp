#include "helpers/test_helpers.h"

#include <CelineUI/Vitalo/AboutPanel.h>
#include <CelineUI/Vitalo/ThemePanel.h>
#include <CelineUI/Vitalo/Windows.h>
#include <CelineUI/Theme.h>
#include <CelineUI/ThemePalette.h>

#include <catch2/catch_test_macros.hpp>

/*
    VITALO's windows, drawn without opening them: a desktop window is not something a test
    runner on a build machine can be relied on to have. Each is written to the temp folder as a
    picture to look at -- vitalo-about.png, vitalo-theme.png and vitalo-prompt.png -- at the size
    its window opens at.
*/
namespace
{
    juce::File save (juce::Component& c, const juce::String& name)
    {
        const auto image = c.createComponentSnapshot (c.getLocalBounds(), true, 2.0f);
        const auto file = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile (name);
        file.deleteFile();

        if (auto stream = std::unique_ptr<juce::FileOutputStream> (file.createOutputStream()))
            juce::PNGImageFormat().writeImageToStream (image, *stream);

        return file;
    }
}

TEST_CASE ("VITALO's About window draws", "[ui][windows]")
{
    juce::ScopedJuceInitialiser_GUI gui;

    Celine::Vitalo::AboutPanel about;
    REQUIRE (about.getWidth() > 0);
    CHECK (save (about, "vitalo-about.png").existsAsFile());
}

TEST_CASE ("VITALO's theme editor draws", "[ui][windows]")
{
    juce::ScopedJuceInitialiser_GUI gui;

    // From the shipped colours, saved: a test before this one may have left the palette edited,
    // and the editor's status line and Save button say so.
    Celine::Theme::palette().revert();

    using Celine::Vitalo::ThemePanel;
    ThemePanel theme;
    theme.setSize (ThemePanel::fixedWidth, ThemePanel::defaultHeight);
    CHECK (save (theme, "vitalo-theme.png").existsAsFile());
}

TEST_CASE ("VITALO's prompt draws", "[ui][windows]")
{
    juce::ScopedJuceInitialiser_GUI gui;

    Celine::Vitalo::PromptPanel prompt ("Update available", "GALLERY 1.5.0 is out. You have 1.4.0.",
                                        { "Download", "Remind me later", "Turn off update checks" }, {});
    REQUIRE (prompt.getWidth() > 0);
    CHECK (save (prompt, "vitalo-prompt.png").existsAsFile());
}

TEST_CASE ("VITALO's prompt is answered once, and closing it is an answer", "[ui][windows]")
{
    juce::ScopedJuceInitialiser_GUI gui;

    juce::Array<int> answers;
    const auto record = [&] (int choice) { answers.add (choice); };

    {
        Celine::Vitalo::PromptPanel prompt ("", "Words.", { "Yes", "No" }, record);
        prompt.choose (1);
        prompt.choose (0);
    }

    CHECK (answers == juce::Array<int> { 1 });

    // Closed without an answer: the window deletes its content.
    answers.clear();
    {
        Celine::Vitalo::PromptPanel prompt ("Question", "Words.", { "Yes", "No" }, record);
    }

    CHECK (answers == juce::Array<int> { -1 });
}

TEST_CASE ("Every skin offers the house's windows", "[ui][windows]")
{
    // The set is a constant: a skin whose window changed shape would not have compiled.
    CHECK (Celine::Vitalo::skin.showPrompt == &Celine::Vitalo::showPrompt);
    CHECK (Celine::Vitalo::skin.showAboutWindow != nullptr);
    CHECK (Celine::Vitalo::skin.showThemeWindow != nullptr);
}
