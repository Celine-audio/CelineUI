#include "Windows.h"

#include <CelineUI/EmbeddedAssets.h>
#include <CelineUI/ThemePalette.h>

#include "ProductInfo.h"

#include <cmath>

namespace Celine::Lean
{
    namespace
    {
        /** The page's edge, from the window's: the main window's, so the two frames agree. */
        constexpr int pageInset = 10;

        /** The section title's row, and the air under it before the content starts. */
        constexpr int titleRow = 24;

        /** Between two footer buttons. */
        constexpr int buttonGap = 6;

        juce::Font sectionFont() { return spaced (heavy (11.0f), 2.0f); }
        juce::Font asideFont() { return spaced (medium (8.0f), 1.2f); }
        juce::Font buttonFont() { return spaced (medium (9.0f), 1.0f); }

        /** The words of a question, and of anything else a window says in sentences: Inter, in
            ink, at the size the page's tooltips are set in. */
        juce::Font proseFont() { return medium (9.0f); }
    }

    //==========================================================================
    WindowButton::WindowButton (const juce::String& words, bool isPrimary)
        : juce::Button (words), primary (isPrimary)
    {
        setWantsKeyboardFocus (false);
        setMouseClickGrabsKeyboardFocus (false);
    }

    void WindowButton::setPrimary (bool shouldBePrimary)
    {
        if (primary != shouldBePrimary)
        {
            primary = shouldBePrimary;
            repaint();
        }
    }

    int WindowButton::idealWidth() const
    {
        const auto words = juce::GlyphArrangement::getStringWidth (buttonFont(), upper (getButtonText()));
        return juce::jmax (76, (int) std::ceil (words) + 28);
    }

    void WindowButton::paintButton (juce::Graphics& g, bool hovered, bool down)
    {
        const auto bounds = getLocalBounds().toFloat();
        const auto enabled = isEnabled();

        auto fill = Theme::underPointer (primary ? Theme::phTrack() : Theme::phControl(), enabled && hovered, enabled && down);

        if (! enabled)
            fill = fill.withMultipliedAlpha (0.5f);

        g.setColour (fill);
        g.fillRect (bounds);

        const auto ink = ! enabled ? Theme::phFaint() : (primary ? Theme::phInk() : Theme::phDim());
        Lean::text (g, upper (getButtonText()), bounds.reduced (6.0f, 0.0f), buttonFont(), ink, juce::Justification::centred);
    }

    //==========================================================================
    WindowPage::WindowPage (const juce::String& title) : sectionTitle (upper (title))
    {
        setWantsKeyboardFocus (true);
        setOpaque (true);
    }

    WindowPage::~WindowPage() = default;

    int WindowPage::mastheadHeight() { return Theme::toolbarHeight; }

    int WindowPage::heightFor (int contentHeight)
    {
        return mastheadHeight() + pageInset + Space::outer + titleRow + Space::gutter + contentHeight
             + Space::outer + WindowButton::height + Space::outer + pageInset;
    }

    int WindowPage::widthFor (int contentWidth)
    {
        return pageInset * 2 + Space::outer * 2 + contentWidth;
    }

    WindowButton& WindowPage::addFooterButton (const juce::String& words, bool primary, std::function<void()> onClick)
    {
        auto button = std::make_unique<WindowButton> (words, primary);
        button->onClick = std::move (onClick);
        button->setSize (button->idealWidth(), WindowButton::height);
        addAndMakeVisible (*button);

        footer.push_back (std::move (button));
        return *footer.back();
    }

    void WindowPage::setAside (const juce::String& words, bool emphasised)
    {
        aside = upper (words);
        asideEmphasised = emphasised;
        repaint();
    }

    bool WindowPage::keyPressed (const juce::KeyPress& key)
    {
        if (key != juce::KeyPress::returnKey)
            return false;

        for (auto& button : footer)
        {
            if (button->isPrimary() && button->isEnabled())
            {
                button->triggerClick();
                return true;
            }
        }

        return false;
    }

    void WindowPage::closeWindow()
    {
        if (auto* window = findParentComponentOfClass<juce::DocumentWindow>())
            window->closeButtonPressed();
    }

    void WindowPage::lookAndFeelChanged()
    {
        // The ink the mark is tinted with may be a different one now.
        logo.reset();
        repaint();
    }

    void WindowPage::paint (juce::Graphics& g)
    {
        const auto width = (float) getWidth();
        const auto masthead = (float) mastheadHeight();

        g.fillAll (Theme::phWindow());

        // The toolbar's masthead, drawn as the toolbar draws it.
        if (logo == nullptr || logoInk != Theme::phInk())
        {
            logo = Celine::Assets::drawable ("logo.svg");
            logoInk = Theme::phInk();

            if (logo != nullptr)
                Celine::Assets::tint (*logo, logoInk);
        }

        drawMasthead (g, width, masthead, logo.get());

        // The page, and on it the section title, with what it reports on the same line.
        const auto page = getLocalBounds().withTrimmedTop (mastheadHeight()).reduced (pageInset).toFloat();

        g.setColour (Theme::phPage());
        g.fillRect (page);

        const auto title = page.reduced ((float) Space::outer).removeFromTop ((float) titleRow);
        textOnCaps (g, sectionTitle, title, sectionFont(), Theme::phInk());

        if (aside.isNotEmpty())
        {
            const auto titleWidth = juce::GlyphArrangement::getStringWidth (sectionFont(), sectionTitle);
            text (g, aside, title.withTrimmedLeft (titleWidth + 24.0f), asideFont(),
                  asideEmphasised ? Theme::phInk() : Theme::phLabel(), juce::Justification::centredRight);
        }

        paintContent (g);
    }

    void WindowPage::resized()
    {
        auto area = getLocalBounds().withTrimmedTop (mastheadHeight()).reduced (pageInset).reduced (Space::outer);

        area.removeFromTop (titleRow + Space::gutter);

        auto footerRow = area.removeFromBottom (WindowButton::height);
        area.removeFromBottom (Space::outer);

        for (auto& button : footer)
        {
            button->setBounds (footerRow.removeFromRight (button->getWidth()));
            footerRow.removeFromRight (buttonGap);
        }

        layoutContent (area, footerRow);
    }

    //==========================================================================
    namespace
    {
        /** The window every page opens in. A DialogWindow for what one gives a plugin -- it stays
            on top of a host that keeps its own windows on top, and centres on the editor -- with
            the page's look of its own, since a desktop window inherits none from the editor. */
        class Window final : public juce::DialogWindow,
                             private juce::ChangeListener
        {
        public:
            Window (const juce::String& title, WindowPage* page, juce::Component* around, bool resizable)
                : juce::DialogWindow (title, Theme::phWindow(), true, true,
                                      // The scale the editor is shown at: a window opened from a
                                      // plugin on a scaled display and told nothing comes up the
                                      // wrong size.
                                      around != nullptr ? juce::Component::getApproximateScaleFactorForComponent (around) : 1.0f)
            {
                setLookAndFeel (&look);
                setUsingNativeTitleBar (true);
                setContentOwned (page, true);
                setResizable (resizable, false);

                if (around != nullptr)
                    centreAroundComponent (around, getWidth(), getHeight());
                else
                    centreWithSize (getWidth(), getHeight());

                // Without this the window opens behind the plugin in a host that keeps its own
                // windows on top -- Ableton does -- and cannot then be reached. Also follow the
                // parent window directly when opening a prompt over an already-floating dialog.
                const auto* parentTop = around != nullptr ? around->getTopLevelComponent() : nullptr;
                setAlwaysOnTop ((parentTop != nullptr && parentTop->isAlwaysOnTop())
                                || juce::WindowUtils::areThereAnyAlwaysOnTopWindows());

                Theme::palette().addChangeListener (this);
            }

            ~Window() override
            {
                Theme::palette().removeChangeListener (this);

                // The page first, while the look it is drawn with is still here.
                clearContentComponent();
                setLookAndFeel (nullptr);
            }

            void closeButtonPressed() override
            {
                auto* page = dynamic_cast<WindowPage*> (getContentComponent());

                if (page == nullptr)
                {
                    exitModalState (0);
                    return;
                }

                page->confirmClose ([safe = juce::Component::SafePointer<Window> (this)] (bool allowed)
                {
                    if (allowed && safe != nullptr)
                        safe->exitModalState (0);
                });
            }

            // Escape is a way out like any other, and asks the same question.
            bool escapeKeyPressed() override
            {
                closeButtonPressed();
                return true;
            }

        private:
            void changeListenerCallback (juce::ChangeBroadcaster*) override
            {
                // A desktop window of its own, so the editor's own theme change never reaches it.
                look.applyPalette();
                setBackgroundColour (Theme::phWindow());
                sendLookAndFeelChange();
                repaint();
            }

            PluginLookAndFeel look;

            JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Window)
        };
    }

    juce::DocumentWindow* openWindow (const juce::String& title, std::unique_ptr<WindowPage> page,
                                      juce::Component* around, bool resizable)
    {
        auto* content = page.get();
        auto* window = new Window (title, page.release(), around, resizable);

        // Self-deleting once dismissed. Never a blocking loop: inside a host that is a hang.
        // Become modal before showing so Component::internalBroughtToFront() treats this window
        // as the foremost modal component instead of ordering a parent modal window back over it.
        window->enterModalState (true, nullptr, true);
        window->toFront (true);

        if (content->isShowing())
            content->grabKeyboardFocus();

        // When opened synchronously from a native close-button event (macOS windowShouldClose:)
        // or a dismissing PopupMenu, AppKit / JUCE can finish activating the triggering window
        // right after this returns. Re-assert foreground on the next message-loop pass while
        // this window is still the foremost modal window.
        juce::MessageManager::callAsync ([safe = juce::Component::SafePointer<Window> (window)]
        {
            if (safe == nullptr || ! safe->isVisible())
                return;

            if (safe->isCurrentlyModal (true))
            {
                safe->toFront (true);

                if (auto* pageContent = safe->getContentComponent(); pageContent != nullptr && pageContent->isShowing())
                    pageContent->grabKeyboardFocus();
            }
        });

        return window;
    }

    //==========================================================================
    PromptPage::PromptPage (const juce::String& title, const juce::String& words, const juce::StringArray& choices)
        : WindowPage (title), message (words)
    {
        // The first answer is the one Return presses, and sits rightmost, where the eye ends.
        auto buttonsWidth = 0;

        for (int i = 0; i < choices.size(); ++i)
        {
            auto& button = addFooterButton (choices[i], i == 0, [this, i] { choose (i); });
            buttonsWidth += button.getWidth() + (i > 0 ? buttonGap : 0);
        }

        const auto contentWidth = juce::jmax (width - widthFor (0), buttonsWidth);
        const auto laidOut = layoutMessage ((float) contentWidth);

        setSize (widthFor (contentWidth), heightFor ((int) std::ceil (laidOut.getHeight())));
    }

    juce::TextLayout PromptPage::layoutMessage (float wrapWidth) const
    {
        juce::AttributedString attributed;
        attributed.setWordWrap (juce::AttributedString::WordWrap::byWord);
        attributed.append (message, proseFont(), Theme::phInk());

        juce::TextLayout layout;
        layout.createLayout (attributed, wrapWidth);
        return layout;
    }

    void PromptPage::choose (int index)
    {
        if (answered)
            return;

        answered = true;

        // Taken before the window goes, and called after: an answer may open another window.
        const auto callback = onChoice;
        closeWindow();

        if (callback)
            callback (index);
    }

    void PromptPage::confirmClose (std::function<void (bool)> decided)
    {
        // Closed without an answer: that is an answer too.
        if (! answered)
        {
            answered = true;

            if (onChoice)
                onChoice (-1);
        }

        decided (true);
    }

    void PromptPage::layoutContent (juce::Rectangle<int> area, juce::Rectangle<int>)
    {
        messageArea = area;
    }

    void PromptPage::paintContent (juce::Graphics& g)
    {
        layoutMessage ((float) messageArea.getWidth()).draw (g, messageArea.toFloat());
    }

    juce::DocumentWindow* showPrompt (juce::Component* around, const juce::String& windowTitle,
                                      const juce::String& sectionTitle, const juce::String& message,
                                      const juce::StringArray& choices, std::function<void (int)> onChoice)
    {
        auto page = std::make_unique<PromptPage> (sectionTitle, message, choices);
        page->onChoice = std::move (onChoice);
        return openWindow (windowTitle, std::move (page), around, false);
    }

    //==========================================================================
    namespace
    {
        /** The About window's notices. One string rather than a stack of labels: a licence summary
            trimmed to fit a layout is a licence summary that has been changed. Built from
            ProductInfo and JucePlugin_Name, so a plugin inherits a correct notice without editing
            a word of it. The kit's own, with Inter added: these plugins set every label in it. */
        juce::String noticesText()
        {
            const juce::String product { JucePlugin_Name };
            const juce::String company = juce::String::fromUTF8 (ProductInfo::companyName);

            juce::String notices;

            notices
                << juce::String::fromUTF8 ("Copyright \xc2\xa9 ") << ProductInfo::copyrightYear << " " << company << ".\n"
                << "\n"
                << "LICENCE\n"
                << "\n"
                << product << " is free software: you may redistribute it and modify it under the terms of the GNU Affero General Public Licence, version 3.\n"
                << "\n"
                << "It comes with ABSOLUTELY NO WARRANTY, to the extent permitted by law.\n"
                << "\n"
                << "Source, including the exact commit this build came from:\n"
                << "    " << ProductInfo::repositoryUrl << "\n"
                << "\n"
                << "Full licence text:\n"
                << "    https://www.gnu.org/licenses/agpl-3.0.html\n"
                << "\n"
                << "\n"
                << "WHY AGPL\n"
                << "\n"
                << product << " being free open-source software using the JUCE framework, using its free licence, it inherits its AGPLv3 terms. "
                << product << " is then under the GNU AGPL v3 licence.\n"
                << "\n"
                << "In practice:\n"
                << "\n"
                << "  * Using it costs nothing and obliges nothing. The licence governs distributing the software, not what you make with it. Audio you process through "
                << product << ", and anything you make with it, are your own work.\n"
                << "\n"
                << "  * You may fork, modify and redistribute it, provided you do so under the AGPLv3 licence and pass the source on. You may not relicense it or ship a closed-source build of it.\n"
                << "\n"
                << "  * Anyone you give a binary to is entitled to the corresponding source for that exact build. Development happens in public and each release is built from a tagged commit, which is how that right is served.\n"
                << "\n"
                << "\n"
                << "THIRD-PARTY COMPONENTS\n"
                << "\n"
                << "Bundled inside every build, keeping their own licences rather than " << product << "'s:\n"
                << "\n"
                << juce::String::fromUTF8 (
                       "  JUCE ......................... AGPLv3, \xc2\xa9 Raw Material Software Limited\n"
                       "  clap-juce-extensions ......... MIT, \xc2\xa9 2019-2020 Paul Walker\n"
                       "  Font Awesome Free icons ...... CC BY 4.0, \xc2\xa9 Fonticons, Inc.\n"
                       "  Inter typeface ............... SIL Open Font Licence 1.1, \xc2\xa9 2016 The Inter Project Authors\n"
                       "  JetBrains Mono typeface ...... SIL Open Font Licence 1.1, \xc2\xa9 2020 The JetBrains Mono Project Authors\n"
                       "  Jura typeface ................ SIL Open Font Licence 1.1, \xc2\xa9 2019 The Jura Project Authors\n"
                       "  Nico Moji typeface ........... SIL Open Font Licence 1.1, \xc2\xa9 2016 The Nico Moji Project Authors\n"
                       "\n"
                       "Libraries JUCE vendors inside its own modules, compiled in as part of JUCE and all permissively licensed:\n"
                       "\n"
                       "  VST\xc2\xae" "3 SDK .................... MIT, \xc2\xa9 2025 Steinberg Media Technologies GmbH\n"
                       "  LunaSVG and PlutoVG .......... MIT. JUCE 9's SVG parser\n"
                       "  LV2 SDK ...................... ISC\n"
                       "  HarfBuzz ..................... MIT\n"
                       "  SheenBidi .................... Apache 2.0\n"
                       "  zlib, pnglib ................. zlib\n"
                       "  jpeglib ...................... Independent JPEG Group\n"
                       "  FLAC, Ogg Vorbis ............. BSD\n"
                       "  AudioUnitSDK ................. Apache 2.0 (macOS builds only)\n"
                       "\n"
                       "VST is a registered trademark of Steinberg Media Technologies GmbH.\n"
                       "\n")
               #if JUCE_ASIO
                // Only when the build has it: the SDK is dual-licensed, and taking the GPL option
                // is what keeps an ASIO-enabled build distributable under the AGPL at all.
                << juce::String::fromUTF8 (
                       "  ASIO\xc2\xae SDK .................... GPLv3 option, \xc2\xa9 2025 Steinberg Media Technologies GmbH\n"
                       "\n"
                       "ASIO is a registered trademark of Steinberg Media Technologies GmbH. This build takes the\n"
                       "SDK's GPL option, which is what keeps an ASIO-enabled build AGPLv3.\n"
                       "\n")
               #endif
                << "Font Awesome Free is CC BY 4.0, which makes attribution a condition of use rather than a courtesy.\n"
                << "\n"
                << "Used only to build and test " << product << ":\n"
                << "\n"
                << juce::String::fromUTF8 (
                       "  Pamplejuce ................... MIT, \xc2\xa9 2022 Sudara Williams. The CMake setup\n"
                       "                                 and CI started as this template\n"
                       "  cmake-includes ............... MIT, \xc2\xa9 Sudara Williams. The shared CMake\n"
                       "                                 modules in cmake/, carried as a submodule\n"
                       "  Catch2 ....................... Boost Software Licence 1.0\n"
                       "  CPM.cmake .................... MIT\n"
                       "\n")
                << "The repository's LICENSE and THIRD-PARTY-NOTICES files carry the full account, including the verbatim licence of every bundled work.\n"
                << juce::String::fromUTF8 (ProductInfo::extraNotices);

            return notices;
        }

        /** The left column's width: the readouts and the format marks. */
        constexpr int aboutColumn = 250;
        constexpr int aboutGap = 28;

        /** What a square mark would stand. Each is given the height that puts the same area on the
            page rather than the same height, so the row is evenly weighted. Small on purpose: the
            AU mark is to be subordinate to the product's own identity, which is the masthead. */
        constexpr float markSize = 34.0f;
    }

    AboutPage::AboutPage() : WindowPage ("About")
    {
        // Which build this is is the first thing anyone opens the window to find, and under the
        // AGPL it identifies the source the binary corresponds to: a readout, set in mono.
        build = { { "VERSION", JucePlugin_VersionString },
                  { "BUILT", upper (juce::String (__DATE__).replace ("  ", " ")) },
                  { "JUCE", ProductInfo::juceVersion } };

        maker = { { "BY", upper (juce::String::fromUTF8 (ProductInfo::companyName)) },
                  { "LICENCE", "AGPL-3.0" },
                  { "YEAR", ProductInfo::copyrightYear } };

        for (const auto* name : { "vst-compatible.png", "format-au.svg", "format-clap.png", "format-lv2.svg" })
            marks.push_back ({ Celine::Assets::drawable (name), {} });

        // A driver API rather than a format, and a mark only a build with it ships.
        if (auto asio = Celine::Assets::drawable ("asio-compatible.png", Celine::Assets::IfMissing::returnNull))
            marks.push_back ({ std::move (asio), {} });

        notices.setMultiLine (true, true);
        notices.setReadOnly (true);
        notices.setCaretVisible (false);   // read, never typed in
        notices.setScrollbarsShown (true);
        notices.setCaretVisible (false);

        // Read-only still allows Select All and Copy, which is how the source address gets out.
        notices.setPopupMenuEnabled (true);

        // Mono: the notices are a dot-leader table, which a proportional face turns into prose.
        notices.setFont (mono (7.5f));
        notices.setBorder ({});
        notices.setIndents (0, 0);
        notices.setText (noticesText(), false);
        addAndMakeVisible (notices);

        addFooterButton ("Close", true, [this] { closeWindow(); });

        applyColours();

        // Last: setSize fires resized(), which measures the marks.
        setSize (defaultWidth, defaultHeight);
    }

    void AboutPage::applyColours()
    {
        // Plain text on the page, not a field: the look draws no rule round a read-only editor.
        notices.setColour (juce::TextEditor::backgroundColourId, juce::Colours::transparentBlack);
        notices.setColour (juce::TextEditor::textColourId, Theme::phDim());
        notices.setColour (juce::TextEditor::highlightColourId, Theme::accent().withAlpha (0.4f));
        notices.setColour (juce::TextEditor::highlightedTextColourId, Theme::phInk());

        // Already in the editor's text: colours are stored per character when it is set.
        notices.applyColourToAllText (Theme::phDim());
    }

    void AboutPage::lookAndFeelChanged()
    {
        WindowPage::lookAndFeelChanged();
        applyColours();
    }

    juce::RectangleList<int> AboutPage::getMarkAreas() const
    {
        juce::RectangleList<int> areas;

        for (const auto& mark : marks)
            areas.add (mark.bounds);

        return areas;
    }

    void AboutPage::layoutContent (juce::Rectangle<int> area, juce::Rectangle<int>)
    {
        auto left = area.removeFromLeft (aboutColumn);
        area.removeFromLeft (aboutGap);

        const auto rowsFor = [] (size_t n) { return Space::sectionHeader + (int) n * Space::row; };

        buildArea = left.removeFromTop (rowsFor (build.size()));
        left.removeFromTop (Space::gutter * 2);
        makerArea = left.removeFromTop (rowsFor (maker.size()));

        // The marks along the column's foot, on one centre line.
        auto row = left.removeFromBottom ((int) markSize + 4);

        for (auto& mark : marks)
        {
            if (mark.art == nullptr)
                continue;

            const auto ink = mark.art->getDrawableBounds();
            const auto aspect = ink.getHeight() > 0.0f ? ink.getWidth() / ink.getHeight() : 1.0f;
            const auto height = juce::roundToInt (markSize / std::sqrt (aspect));
            const auto width = juce::roundToInt ((float) height * aspect);

            mark.bounds = row.removeFromLeft (width).withSizeKeepingCentre (width, height);
            row.removeFromLeft (14);
        }

        noticesHeading = area.removeFromTop (Space::sectionHeader);
        area.removeFromTop (Space::inner);
        notices.setBounds (area);
    }

    void AboutPage::paintContent (juce::Graphics& g)
    {
        const auto readouts = [&g] (juce::Rectangle<int> block, const juce::String& heading, const std::vector<Readout>& rows)
        {
            auto area = block.toFloat();
            Sheet::drawHeading (g, area.removeFromTop ((float) Space::sectionHeader), heading);

            for (const auto& row : rows)
                drawReadout (g, area.removeFromTop ((float) Space::row), row.label, row.value, Theme::phInk());
        };

        readouts (buildArea, "BUILD", build);
        readouts (makerArea, "MADE BY", maker);

        Sheet::drawHeading (g, noticesHeading.toFloat(), "LICENCE AND NOTICES");

        for (const auto& mark : marks)
            if (mark.art != nullptr && ! mark.bounds.isEmpty())
                mark.art->drawWithin (g, mark.bounds.toFloat(), juce::RectanglePlacement::centred, 1.0f);
    }

    void showAboutWindow (juce::Component* around)
    {
        auto* window = openWindow ("About " + juce::String (JucePlugin_Name), std::make_unique<AboutPage>(), around, true);

        // The window's, not the page's: a DialogWindow sizes itself round its content, so a limit
        // set on the page alone is one the drag never consults.
        window->setResizeLimits (AboutPage::minimumWidth, AboutPage::minimumHeight, 1600, 1400);
    }

    //==========================================================================
    namespace
    {
        constexpr int hexWidth = 84;
        constexpr int swatchWidth = 40;

        /** Shared roles owned by VITALO's chrome that LEAN replaces with its `ph*` greys.
            Hidden from LEAN's theme editor so every row shown moves colours actually drawn on
            screen, and kept mirrored from the `ph*` edits so exported `.celthm` files stay
            cross-compatible with VITALO plugins and shared kit drawing. */
        bool isLegacySharedRole (Theme::Role role) noexcept
        {
            static constexpr Theme::Role legacy[] {
                Theme::Role::consoleBackground,
                Theme::Role::background,
                Theme::Role::line,
                Theme::Role::headerBackground,
                Theme::Role::headerText,
                Theme::Role::graphText,
                Theme::Role::grid,
                Theme::Role::button,
                Theme::Role::field,
                Theme::Role::surface,
                Theme::Role::surfaceBright,
                Theme::Role::track,
                Theme::Role::handle,
                Theme::Role::text,
                Theme::Role::textDim,
                Theme::Role::comment,
                Theme::Role::textDisabled,
                Theme::Role::chrome
            };

            for (const auto candidate : legacy)
                if (role == candidate)
                    return true;

            return false;
        }

        /** LEAN's own page greys, lifted to the top of the editor so the first rows visible are
            the window, page, well, tile, control and ink colours the user actually sees. */
        bool isLeanPageRole (Theme::Role role) noexcept
        {
            static constexpr Theme::Role pageRoles[] {
                Theme::Role::phWindow,
                Theme::Role::phPage,
                Theme::Role::phWell,
                Theme::Role::phTile,
                Theme::Role::phControl,
                Theme::Role::phTrack,
                Theme::Role::phRule,
                Theme::Role::phInk,
                Theme::Role::phDim,
                Theme::Role::phLabel,
                Theme::Role::phFaint,
                Theme::Role::phIndex,
                Theme::Role::phFill
            };

            for (const auto candidate : pageRoles)
                if (role == candidate)
                    return true;

            return false;
        }

        /** Applies an edit in LEAN's theme editor and mirrors `ph*` edits onto their paired
            shared roles (see `CELINE_LEAN_SHARED_ROLE_VALUES` in `LeanThemeRoles.h`). */
        void applyLeanRole (Theme::Role role, juce::Colour colour)
        {
            auto& palette = Theme::palette();
            palette.set (role, colour);

            struct Mirror { Theme::Role from, to; };
            static constexpr Mirror mirrors[] {
                { Theme::Role::phWindow,  Theme::Role::headerBackground },
                { Theme::Role::phPage,    Theme::Role::consoleBackground },
                { Theme::Role::phWell,    Theme::Role::background },
                { Theme::Role::phWell,    Theme::Role::field },
                { Theme::Role::phTile,    Theme::Role::chrome },
                { Theme::Role::phControl, Theme::Role::button },
                { Theme::Role::phControl, Theme::Role::surface },
                { Theme::Role::phTrack,   Theme::Role::grid },
                { Theme::Role::phTrack,   Theme::Role::surfaceBright },
                { Theme::Role::phTrack,   Theme::Role::track },
                { Theme::Role::phRule,    Theme::Role::line },
                { Theme::Role::phInk,     Theme::Role::headerText },
                { Theme::Role::phInk,     Theme::Role::handle },
                { Theme::Role::phInk,     Theme::Role::text },
                { Theme::Role::phDim,     Theme::Role::graphText },
                { Theme::Role::phDim,     Theme::Role::textDim },
                { Theme::Role::phLabel,   Theme::Role::comment },
                { Theme::Role::phFaint,   Theme::Role::textDisabled }
            };

            for (const auto& pair : mirrors)
                if (role == pair.from)
                    palette.set (pair.to, colour);
        }

        /** Strictly 6 hex digits (optional `#`), for live preview while typing so typing the
            first three characters of `#123456` does not flash `#112233`. */
        bool parseLiveHex (const juce::String& raw, juce::Colour& out)
        {
            const auto digits = raw.trim().removeCharacters ("#").toLowerCase();

            if (digits.length() != 6 || ! digits.containsOnly ("0123456789abcdef"))
                return false;

            out = juce::Colour (0xff000000u | (juce::uint32) digits.getHexValue32());
            return true;
        }

        /** The hex field's editor, which tells its row when it takes and gives up the keyboard, so
            the field's rule can say which one is being typed into. */
        struct HexEditor final : juce::TextEditor
        {
            std::function<void (bool)> onFocusChange;

            void focusGained (FocusChangeType cause) override
            {
                juce::TextEditor::focusGained (cause);

                if (onFocusChange)
                    onFocusChange (true);
            }

            void focusLost (FocusChangeType cause) override
            {
                juce::TextEditor::focusLost (cause);

                if (onFocusChange)
                    onFocusChange (false);
            }
        };
    }

    /** One colour: its name, its value as hex in a field to type into, and a swatch that opens a
        picker. */
    class ThemePage::Row final : public juce::Component
    {
    public:
        Row (Theme::Role roleToEdit, ThemePage& page) : role (roleToEdit), owner (page)
        {
            setRepaintsOnMouseActivity (true);

            // Typed as well as picked: a hex from a palette somebody likes should not have to be
            // found by eye in a colour wheel.
            hex.setFont (mono (9.5f));
            hex.setJustification (juce::Justification::centred);
            hex.setBorder ({});
            hex.setIndents (0, 0);
            hex.setTooltip ("The colour as a hex value.");
            hex.onTextChange = [this] { previewTypedText(); };
            hex.onReturnKey = [this] { commit(); };
            hex.onEscapeKey = [this] { refresh (true); hex.giveAwayKeyboardFocus(); };
            hex.onFocusLost = [this] { applyTypedText(); };
            hex.onFocusChange = [this] (bool focused)
            {
                // Nothing else in the window takes the keyboard, so clicking away would leave the
                // field holding it: a click anywhere else is the end of the typing.
                if (focused)
                    clickAway = std::make_unique<ClickAway> (hex, [this] { commit(); });
                else
                    clickAway.reset();

                repaint();
            };
            addAndMakeVisible (hex);

            applyColours();
            refresh (true);
        }

        ~Row() override { clickAway.reset(); }

        Theme::Role getRole() const noexcept { return role; }

        void refresh (bool forceEditor = false)
        {
            if (forceEditor || ! hex.hasKeyboardFocus (true))
            {
                const auto shown = "#" + Theme::colour (role).toDisplayString (false).toLowerCase();

                if (hex.getText() != shown)
                    hex.setText (shown, juce::dontSendNotification);
            }

            repaint();
        }

        void applyColours()
        {
            hex.setColour (juce::TextEditor::backgroundColourId, juce::Colours::transparentBlack);
            hex.setColour (juce::TextEditor::outlineColourId, juce::Colours::transparentBlack);
            hex.setColour (juce::TextEditor::focusedOutlineColourId, juce::Colours::transparentBlack);
            hex.setColour (juce::TextEditor::textColourId, Theme::phInk());
            hex.setColour (juce::TextEditor::highlightColourId, Theme::accent().withAlpha (0.4f));
            hex.setColour (juce::TextEditor::highlightedTextColourId, Theme::phInk());
            hex.setColour (juce::CaretComponent::caretColourId, Theme::accent());
            hex.applyColourToAllText (Theme::phInk());
        }

        void lookAndFeelChanged() override { applyColours(); }

        void paint (juce::Graphics& g) override
        {
            Sheet::drawLabel (g, labelArea().toFloat(), upper (Theme::info()[(size_t) role].label));

            drawField (g, hexArea().toFloat(), hexArea().contains (getMouseXYRelative()), hex.hasKeyboardFocus (true));

            // The swatch is the colour itself, in a field's rule: the accent while its picker is
            // open, the label grey under the pointer.
            const auto swatch = swatchArea().toFloat();
            const auto beingPicked = owner.picking == role && owner.picker != nullptr;

            g.setColour (Theme::colour (role));
            g.fillRect (swatch);

            g.setColour (beingPicked ? Theme::accent() : (swatch.contains (getMouseXYRelative().toFloat()) ? Theme::phLabel() : Theme::phRule()));
            g.drawRect (swatch.reduced (0.5f), 1.0f);
        }

        void resized() override
        {
            hex.setBounds (hexArea().reduced (2, 1));
        }

        void mouseMove (const juce::MouseEvent&) override { repaint(); }

        void mouseDown (const juce::MouseEvent& e) override
        {
            if (swatchArea().contains (e.getPosition()))
                owner.openPickerFor (role, localAreaToGlobal (swatchArea()));
        }

    private:
        // Each cell inset by half the grid's gap, as the page's fields are.
        juce::Rectangle<int> swatchArea() const
        {
            return getLocalBounds().removeFromRight (swatchWidth).reduced (Space::cell / 2);
        }

        juce::Rectangle<int> hexArea() const
        {
            return getLocalBounds().withTrimmedRight (swatchWidth).removeFromRight (hexWidth).reduced (Space::cell / 2);
        }

        juce::Rectangle<int> labelArea() const
        {
            return getLocalBounds().withTrimmedRight (swatchWidth + hexWidth + Space::inner);
        }

        void commit()
        {
            applyTypedText();
            hex.giveAwayKeyboardFocus();
        }

        void previewTypedText()
        {
            juce::Colour typed;

            if (parseLiveHex (hex.getText(), typed) && typed != Theme::colour (role))
                owner.setRoleColour (role, typed);
        }

        void applyTypedText()
        {
            // Through the palette's own reader, so the field and a file accept the same spellings.
            // Anything it will not take puts the field back, rather than leaving a value on screen
            // that is not the one in force.
            juce::Colour typed;

            if (Theme::Palette::parseColour (hex.getText(), typed) && typed != Theme::colour (role))
                owner.setRoleColour (role, typed);

            refresh (true);
        }

        Theme::Role role;
        ThemePage& owner;
        HexEditor hex;
        std::unique_ptr<ClickAway> clickAway;
    };

    /** The rows, under a heading wherever the group changes: LEAN's own page greys first, then
        accents, states and the plugin's own groups, leaving out the VITALO-only shared roles that
        LEAN does not paint with. */
    class ThemePage::List final : public juce::Component
    {
    public:
        explicit List (ThemePage& page)
        {
            std::vector<Theme::Role> ordered;
            ordered.reserve (Theme::numRoles);

            for (size_t i = 0; i < Theme::numRoles; ++i)
                if (isLeanPageRole ((Theme::Role) i))
                    ordered.push_back ((Theme::Role) i);

            for (size_t i = 0; i < Theme::numRoles; ++i)
            {
                const auto role = (Theme::Role) i;

                if (! isLegacySharedRole (role) && ! isLeanPageRole (role))
                    ordered.push_back (role);
            }

            juce::String group;

            for (const auto role : ordered)
            {
                const juce::String rowGroup { Theme::info()[(size_t) role].group };

                if (rowGroup != group)
                {
                    group = rowGroup;
                    headings.push_back ({ upper (group), {} });
                }

                rows.push_back (std::make_unique<Row> (role, page));
                addAndMakeVisible (*rows.back());
            }
        }

        void layOut (int width)
        {
            auto y = 0;
            size_t heading = 0;
            juce::String group;

            for (const auto& row : rows)
            {
                const juce::String rowGroup { Theme::info()[(size_t) row->getRole()].group };

                if (rowGroup != group)
                {
                    if (group.isNotEmpty())
                        y += Space::gutter * 2;

                    group = rowGroup;
                    headings[heading++].bounds = { 0, y, width, Space::sectionHeader };
                    y += Space::sectionHeader + Space::cell;
                }

                row->setBounds (0, y, width, Space::row);
                y += Space::row;
            }

            setSize (width, y + Space::outer);
        }

        void paint (juce::Graphics& g) override
        {
            for (const auto& heading : headings)
                Sheet::drawHeading (g, heading.bounds.toFloat(), heading.text);
        }

        void refresh (bool forceEditors = false)
        {
            for (auto& row : rows)
                row->refresh (forceEditors);
        }

    private:
        struct Heading { juce::String text; juce::Rectangle<int> bounds; };
        std::vector<Heading> headings;
        std::vector<std::unique_ptr<Row>> rows;
    };

    ThemePage::ThemePage() : WindowPage ("Theme")
    {
        list = std::make_unique<List> (*this);

        scroller.setViewedComponent (list.get(), false);
        scroller.setScrollBarsShown (true, false);
        scroller.setScrollBarThickness (8);
        addAndMakeVisible (scroller);

        // Right to left: CLOSE, then what changes the file, then what changes the colours.
        addFooterButton ("Close", true, [this] { closeWindow(); });

        saveButton = &addFooterButton ("Save", false, [this] { saveTheme(); });
        saveButton->setTooltip ("Keep these colours. Until this is pressed a change is only on screen, "
                                "which is what lets you try one and walk away from it.");

        addFooterButton ("Reset", false, [this] { resetTheme(); })
            .setTooltip ("Put every colour back to the one the plugin ships with.");

        addFooterButton (juce::String::fromUTF8 ("Export\xe2\x80\xa6"), false, [this] { exportTheme(); })
            .setTooltip ("Write these colours to a .celthm file to keep or to share.");

        addFooterButton (juce::String::fromUTF8 ("Import\xe2\x80\xa6"), false, [this] { importTheme(); })
            .setTooltip ("Open a .celthm file and use the colours in it.");

        Theme::palette().addChangeListener (this);
        refreshRows();

        // Last: setSize fires resized(), which lays out the rows.
        setSize (fixedWidth, defaultHeight);
    }

    ThemePage::~ThemePage()
    {
        // Detach listener and lookAndFeel before dismissing: CallOutBox::dismiss() deletes
        // asynchronously on the message loop, after this page and pickerLook are gone.
        detachPicker();

        if (closePrompt != nullptr)
            closePrompt->exitModalState (0);

        Theme::palette().removeChangeListener (this);
        scroller.setViewedComponent (nullptr, false);
    }

    void ThemePage::detachPicker()
    {
        if (pickerSelector != nullptr)
        {
            pickerSelector->removeChangeListener (this);
            pickerSelector->setLookAndFeel (nullptr);
            pickerSelector = nullptr;
        }

        if (picker != nullptr)
        {
            picker->setLookAndFeel (nullptr);
            picker->dismiss();
            picker = nullptr;
        }

        picking = Theme::Role::count;
    }

    void ThemePage::setRoleColour (Theme::Role role, juce::Colour colour)
    {
        pinnedAside.clear();
        editing = true;
        applyLeanRole (role, colour);
        editing = false;
        refreshRows (false);
    }

    void ThemePage::layoutContent (juce::Rectangle<int> area, juce::Rectangle<int>)
    {
        scroller.setBounds (area);
        list->layOut (juce::jmax (1, area.getWidth() - scroller.getScrollBarThickness() - Space::inner));
    }

    void ThemePage::refreshRows (bool forceEditors)
    {
        list->refresh (forceEditors);

        // Only what needs saying: colours not yet kept, or an explicit report just posted.
        const auto unsaved = Theme::palette().hasUnsavedChanges();

        if (pinnedAside.isNotEmpty())
        {
            setAside (pinnedAside, pinnedAsideEmphasised);
            pinnedAside.clear();
            pinnedAsideEmphasised = false;
        }
        else
        {
            setAside (unsaved ? juce::String ("Unsaved changes") : juce::String(), unsaved);
        }

        // Lit only while there is something to keep.
        saveButton->setEnabled (unsaved);
    }

    void ThemePage::report (const juce::String& message, bool emphasised)
    {
        pinnedAside = message;
        pinnedAsideEmphasised = emphasised;
        setAside (message, emphasised);
    }

    void ThemePage::changeListenerCallback (juce::ChangeBroadcaster* source)
    {
        // The picker moving its colour. Live on purpose: the window behind repaints as the pointer
        // moves, which is the only way to judge a colour against the thing it is for.
        if (auto* selector = dynamic_cast<juce::ColourSelector*> (source))
        {
            if (picking != Theme::Role::count)
                setRoleColour (picking, selector->getCurrentColour().withAlpha (1.0f));

            return;
        }

        pickerLook.applyPalette();

        if (pickerSelector != nullptr)
        {
            pickerSelector->setColour (juce::ColourSelector::labelTextColourId, Theme::phInk());
            pickerSelector->sendLookAndFeelChange();
            pickerSelector->repaint();
        }

        if (picker != nullptr)
            picker->repaint();

        // Its own edits already show; anything else -- a file, a reset, another window -- means
        // the rows are out of date.
        if (! editing)
            refreshRows (false);

        repaint();
    }

    void ThemePage::openPickerFor (Theme::Role role, juce::Rectangle<int> swatchOnScreen)
    {
        detachPicker();
        picking = role;

        auto selector = std::make_unique<juce::ColourSelector> (juce::ColourSelector::showColourAtTop
                                                                    | juce::ColourSelector::showSliders
                                                                    | juce::ColourSelector::showColourspace,
                                                                12, 8);

        selector->setName (Theme::info()[(size_t) role].label);
        selector->setCurrentColour (Theme::colour (role), juce::dontSendNotification);
        selector->setSize (280, 336);
        selector->setLookAndFeel (&pickerLook);

        // The call-out is the only ground.
        selector->setColour (juce::ColourSelector::backgroundColourId, juce::Colours::transparentBlack);
        selector->setColour (juce::ColourSelector::labelTextColourId, Theme::phInk());
        selector->addChangeListener (this);
        pickerSelector = selector.get();

        picker = &juce::CallOutBox::launchAsynchronously (std::move (selector), swatchOnScreen, nullptr);

        if (picker != nullptr)
        {
            picker->setLookAndFeel (&pickerLook);
            picker->toFront (true);
        }

        repaint();
        scroller.repaint();
    }

    void ThemePage::importTheme()
    {
        chooser = std::make_unique<juce::FileChooser> ("Open a theme", Theme::Palette::storedFile().getParentDirectory(),
                                                       Theme::Palette::fileWildcard);

        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                              [safe = juce::Component::SafePointer<ThemePage> (this)] (const juce::FileChooser& browser)
                              {
                                  if (safe == nullptr)
                                      return;

                                  if (auto* top = safe->getTopLevelComponent())
                                      top->toFront (true);

                                  const auto file = browser.getResult();

                                  if (! file.existsAsFile())
                                      return;

                                  juce::Component::unfocusAllComponents();
                                  const auto result = Theme::palette().loadFrom (file);
                                  safe->report (result.wasOk() ? "Loaded " + file.getFileName() : result.getErrorMessage());
                                  safe->refreshRows (true);
                              });
    }

    void ThemePage::exportTheme()
    {
        const auto suggested = Theme::palette().getName().isNotEmpty() ? Theme::palette().getName()
                                                                       : juce::String (JucePlugin_Name).toLowerCase();

        chooser = std::make_unique<juce::FileChooser> (
            "Save this theme",
            Theme::Palette::storedFile().getParentDirectory().getChildFile (juce::File::createLegalFileName (suggested)
                                                                            + Theme::Palette::fileExtension),
            Theme::Palette::fileWildcard);

        chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                                  | juce::FileBrowserComponent::warnAboutOverwriting,
                              [safe = juce::Component::SafePointer<ThemePage> (this)] (const juce::FileChooser& browser)
                              {
                                  if (safe == nullptr)
                                      return;

                                  if (auto* top = safe->getTopLevelComponent())
                                      top->toFront (true);

                                  const auto file = browser.getResult();

                                  if (file.getFullPathName().isEmpty())
                                      return;

                                  // Write the exported filename as the theme's name without dirtying
                                  // the live palette's unsaved state.
                                  auto data = Theme::palette().toVar();

                                  if (auto* obj = data.getDynamicObject())
                                      obj->setProperty ("name", file.getFileNameWithoutExtension());

                                  const bool ok = file.getParentDirectory().createDirectory()
                                               && file.replaceWithText (juce::JSON::toString (data, false, 6));
                                  safe->report (ok ? "Saved " + file.getFileName() : "That file could not be written to.");
                              });
    }

    bool ThemePage::saveTheme()
    {
        pinnedAside.clear();
        const auto result = Theme::palette().store();
        refreshRows (false);

        // After the refresh, which would otherwise write over the reason.
        if (result.failed())
            report (result.getErrorMessage(), true);

        return result.wasOk();
    }

    void ThemePage::resetTheme()
    {
        // An edit like any other: it changes what is on screen, and SAVE is still what writes it.
        juce::Component::unfocusAllComponents();
        pinnedAside.clear();
        Theme::palette().reset();
        refreshRows (true);
    }

    void ThemePage::confirmClose (std::function<void (bool)> decided)
    {
        detachPicker();

        if (! Theme::palette().hasUnsavedChanges())
        {
            decided (true);
            return;
        }

        if (closePrompt != nullptr)
        {
            closePrompt->toFront (true);
            decided (false);
            return;
        }

        closePrompt = showPrompt (this, "Theme", "Unsaved theme",
                                  "The theme has been changed and not saved. Closing without saving will discard the changes.",
                                  { "Save", "Discard", "Cancel" },
                                  [safe = juce::Component::SafePointer<ThemePage> (this), decided] (int chosen)
                                  {
                                      if (safe == nullptr)
                                          return;

                                      safe->closePrompt = nullptr;

                                      if (chosen == 0)
                                      {
                                          // A save that failed is no reason to close: that would discard the very
                                          // colours just asked to be kept. The window stays, the reason beside its title.
                                          decided (safe->saveTheme());
                                          return;
                                      }

                                      if (chosen == 1)
                                          Theme::palette().revert();   // back to the last saved theme

                                      decided (chosen == 1);
                                  });
    }

    void showThemeWindow (juce::Component* around)
    {
        // Another format's instance may have saved since this one last looked.
        Theme::palette().refreshFromDisk();

        auto* window = openWindow ("Theme", std::make_unique<ThemePage>(), around, true);

        // Taller is useful, the rows scroll; wider only pulls a name away from its swatch.
        window->setResizeLimits (ThemePage::fixedWidth, ThemePage::minimumHeight,
                                 ThemePage::fixedWidth, ThemePage::maximumHeight);
    }
}
