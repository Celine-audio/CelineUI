#include "helpers/test_helpers.h"

#include <CelineUI/Vitalo/AboutPanel.h>
#include <CelineUI/Vitalo/ThemePanel.h>
#include <CelineUI/Theme.h>
#include <CelineUI/ThemePalette.h>

#include <catch2/catch_test_macros.hpp>

/*
    VITALO's two windows, drawn without opening them: a desktop window is not something a test
    runner on a build machine can be relied on to have. Each is written to the temp folder as a
    picture to look at, vitalo-about.png and vitalo-theme.png, at the size its window opens at.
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
