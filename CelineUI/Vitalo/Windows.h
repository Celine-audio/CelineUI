#pragma once

#include "AboutPanel.h"
#include "ThemePanel.h"

#include <CelineUI/Fonts.h>
#include <CelineUI/Skin.h>
#include <CelineUI/Theme.h>
#include <CelineUI/ThemePalette.h>

#include <functional>

/**
    VITALO's windows: About, the theme editor, and every question the plugin asks. Each a
    self-deleting dialog with the native title bar, drawn on `chrome()` in Jura, its buttons
    the look and feel's own with the first choice in the accent.

    The set is the house's (`CelineUI/Skin.h`), so the house's own questions -- the update
    check's -- come up in it without knowing which skin they are in.
*/
namespace Celine::Vitalo
{
    /** A prompt's content: an optional heading, the message, and a row of buttons at the
        bottom right. Answers once: a button, or -1 from the destructor when the window is
        closed without one. `showPrompt` opens one; public so it can be drawn and pressed
        without a window. */
    class PromptPanel : public juce::Component,
                        private juce::ChangeListener
    {
    public:
        PromptPanel (const juce::String& headingText, const juce::String& text,
                     const juce::StringArray& choices, std::function<void (int)> answer)
            : onChoice (std::move (answer))
        {
            setLookAndFeel (&lookAndFeel);
            Theme::palette().addChangeListener (this);

            heading.setText (headingText, juce::dontSendNotification);
            heading.setFont (Fonts::bold (17.0f));
            heading.setJustificationType (juce::Justification::topLeft);
            addChildComponent (heading);
            heading.setVisible (headingText.isNotEmpty());

            message.setText (text, juce::dontSendNotification);
            message.setFont (Fonts::light (14.0f));
            message.setJustificationType (juce::Justification::topLeft);
            addAndMakeVisible (message);

            for (int i = 0; i < choices.size(); ++i)
            {
                auto* button = buttons.add (new juce::TextButton (choices[i]));
                button->onClick = [this, i] { choose (i); };

                if (i == 0)
                    button->addShortcut (juce::KeyPress (juce::KeyPress::returnKey));

                addAndMakeVisible (button);
            }

            applyColours();

            // Wide enough for the buttons side by side, tall enough for the wrapped text.
            int rowWidth = 0;

            for (auto* button : buttons)
            {
                button->changeWidthToFitText (buttonHeight);
                button->setSize (juce::jmax (button->getWidth() + 16, 96), buttonHeight);
                rowWidth += button->getWidth() + buttonGap;
            }

            const int width = juce::jmax (360, rowWidth - buttonGap + 2 * margin);
            const int textWidth = width - 2 * margin - 10;

            setSize (width, 2 * margin + headingHeight() + textHeight (text, message.getFont(), textWidth)
                                + gapAboveButtons + buttonHeight);
        }

        ~PromptPanel() override
        {
            Theme::palette().removeChangeListener (this);

            // Closed without an answer.
            if (! answered && onChoice)
                onChoice (-1);

            setLookAndFeel (nullptr);
        }

        void paint (juce::Graphics& g) override { g.fillAll (Theme::chrome()); }

        void resized() override
        {
            auto area = getLocalBounds().reduced (margin);
            auto row = area.removeFromBottom (buttonHeight);

            // Right to left, so the first choice sits leftmost.
            for (int i = buttons.size(); --i >= 0;)
            {
                buttons[i]->setBounds (row.removeFromRight (buttons[i]->getWidth()));
                row.removeFromRight (buttonGap);
            }

            area.removeFromBottom (gapAboveButtons);
            heading.setBounds (area.removeFromTop (headingHeight()));
            message.setBounds (area);
        }

        /** Presses choice `index`, as its button does. */
        void choose (int index)
        {
            if (answered)
                return;

            answered = true;

            // Answered before the window goes: the answer may open the next one.
            auto answer = onChoice;

            if (auto* window = findParentComponentOfClass<juce::DialogWindow>())
                window->exitModalState (index);

            if (answer)
                answer (index);
        }

    private:
        static constexpr int margin = 18;
        static constexpr int buttonHeight = 32;
        static constexpr int buttonGap = 8;
        static constexpr int gapAboveButtons = 14;

        int headingHeight() const { return heading.isVisible() ? 28 : 0; }

        static int textHeight (const juce::String& text, const juce::Font& font, int width)
        {
            juce::AttributedString wrapped;
            wrapped.append (text, font);
            juce::TextLayout layout;
            layout.createLayout (wrapped, static_cast<float> (width));
            return juce::roundToInt (layout.getHeight()) + 14;
        }

        /** The colours JUCE is told rather than asks for. See Theme.h. */
        void applyColours()
        {
            heading.setColour (juce::Label::textColourId, Theme::text());
            message.setColour (juce::Label::textColourId, Theme::text());

            if (! buttons.isEmpty())
            {
                buttons[0]->setColour (juce::TextButton::buttonColourId, Theme::accent());
                buttons[0]->setColour (juce::TextButton::textColourOffId, Theme::text());
            }
        }

        void lookAndFeelChanged() override { applyColours(); }

        // A desktop window of its own: the editor's theme change never reaches it.
        void changeListenerCallback (juce::ChangeBroadcaster*) override
        {
            lookAndFeel.applyPalette();
            applyColours();
            sendLookAndFeelChange();

            if (auto* window = findParentComponentOfClass<juce::DialogWindow>())
                window->setBackgroundColour (Theme::chrome());

            repaint();
        }

        // Its own: a dialog has no parent component to inherit the editor's from.
        PluginLookAndFeel lookAndFeel;

        std::function<void (int)> onChoice;
        bool answered = false;

        juce::Label heading, message;
        juce::OwnedArray<juce::TextButton> buttons;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PromptPanel)
    };

    /** A question with `choices` for answers, laid out left to right, the first in the accent
        and pressed by Return. `onChoice` is called exactly once: with the index chosen, or -1
        when the window is closed without an answer. `sectionTitle`, when there is one, heads
        the message in bold. */
    juce::DocumentWindow* showPrompt (juce::Component* around, const juce::String& windowTitle,
                                      const juce::String& sectionTitle, const juce::String& message,
                                      const juce::StringArray& choices, std::function<void (int)> onChoice = {});

    /** VITALO's set of the house's windows, for what opens them without knowing the skin. */
    inline constexpr Celine::Skin skin { &showAboutWindow, &showThemeWindow, &showPrompt };
}
