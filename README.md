# CelineUI

The house interface shared by every Céline Audio plugin.
Theming, the base look and feel, fonts and asset lookup, and the two looks a plugin
wears, each in a folder of its own: VITALO (Céline, GALLERY) and LEAN (AURA, PHONICS).

## Features

| | |
|---|---|
| **Theming** | `Theme.h`, `ThemeRoles.h`, `ThemePalette.h/.cpp` |
| **Look and feel** | `LookAndFeelBase.h/.cpp` |
| **Assets and type** | `EmbeddedAssets.h/.cpp`, `Fonts.h/.cpp` |
| **Identity** | `HouseOverrides.h` (faces and corner radius, optional per plugin) |
| **Skins** | `Skin.h`: the windows every skin draws -- About, the theme editor, a question -- and the one shape each opens with. See "Skins" below |
| **Updates** | `UpdateCheck.h/.cpp` (once per launch, GitHub's latest release, off until the user says yes) and `UpdatePrompts.h/.cpp` (the two questions, for an editor to hold, in the skin's prompt) |
| **Tests** | `tests/ThemeTests.cpp`, `tests/ThemeReachTests.cpp`, `tests/PluginOverridesTests.cpp`, `tests/UpdateCheckTests.cpp` |
| **VITALO** | `Vitalo/`: the house's first look, opt-in. See "VITALO" below |
| **LEAN** | `Lean/`: a second look, opt-in. See "LEAN" below |

## Using it from a plugin

As a submodule, beside JUCE and the others:

```sh
git submodule add https://github.com/Celine-audio/CelineUI.git modules/CelineUI
```

In the plugin's `CMakeLists.txt`, once `SharedCode` exists:

```cmake
target_include_directories(SharedCode INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/source")

set(CELINE_UI_DIR "${CMAKE_CURRENT_SOURCE_DIR}/modules/CelineUI" CACHE PATH "The CelineUI checkout to build against")
include("${CELINE_UI_DIR}/CelineUI.cmake")
target_link_libraries(SharedCode INTERFACE CelineUI)
```

and after `include(Tests)`:

```cmake
target_sources(Tests PRIVATE ${CELINE_UI_TESTS})
target_include_directories(Tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/tests")
```

Headers are included by repository: `#include <CelineUI/Theme.h>`.

## What each plugin provides

The kit reaches into the plugin through these, by name. All five are required; a
plugin missing one does not compile, which is the point.

- **`source/ProductInfo.h`** : compile-time constants the About window and the theme
  editor read: `companyName`, `copyrightYear`, `extraNotices`, `juceVersion`,
  `repositoryUrl`, `tagline`, `wordmarkAsset`.


- **`source/PluginThemeRoles.h`** : the colour roles this plugin adds to the house
  list. Included by `ThemeRoles.h`.


- **`source/PluginTheme.h`** : the accessors for those roles. Included by `Theme.h`
  *inside* the namespace, so `Theme::irSlot(2)` reads exactly like `Theme::chrome()`.


- **`source/ui/PluginLookAndFeel.h`** — `PluginLookAndFeel`, a subclass of
  `LookAndFeelBase`: the seam a plugin differs through. The About window and the
  theme editor are windows of their own and each owns one, so they wear the plugin's
  look rather than the house default.


- **`source/PluginHouseOverrides.h`** — *optional*. What a plugin with an identity of
  its own changes beyond colours (its colours are `CELINE_PLUGIN_SHARED_ROLE_VALUES`
  in `PluginThemeRoles.h`). Picked up by name with `__has_include`, so a plugin without
  one is unaffected. Every macro is optional:

  - `CELINE_PLUGIN_CORNER_RADIUS` — a float replacing `Theme::cornerRadius` (8 by
    default). `0` makes every rounded path in the kit square.
  - `CELINE_PLUGIN_FONT_LIGHT`, `CELINE_PLUGIN_FONT_BOLD`, `CELINE_PLUGIN_FONT_LOGO` —
    asset filenames replacing `Jura-Light.ttf`, `Jura-Bold.ttf` and
    `NicoMoji-Regular.ttf`. Mono stays JetBrains Mono. The file named must be embedded
    in the plugin's `assets/`, since a missing one falls back silently.

- **Assets** :
  `Jura-Light.ttf`, `Jura-Bold.ttf`, `JetBrainsMono-Regular.ttf`,
  `NicoMoji-Regular.ttf`, `logo.svg`, `format-au.svg`, `format-clap.png`,
  `format-lv2.svg`, `vst-compatible.png`, and the plugin's own wordmark.
  `asio-compatible.png` for standalone plugins.

For the kit's tests, also `tests/helpers/test_helpers.h` and `source/PluginEditor.h`.

## Skins

A skin is a look: VITALO and LEAN. Each is free in how its windows look and not in which windows
there are. `Skin.h` names them, and each skin declares its set beside the functions:

```cpp
inline constexpr Celine::Skin skin { &showAboutWindow, &showThemeWindow, &showPrompt };
```

which is also what holds their signatures still: a window that drifts stops compiling. The house's
own machinery opens windows only through a `Skin`, so it works in every skin without knowing which.

**The update check is the house's, not a skin's.** An editor holds one and names its skin:

```cpp
Celine::UpdatePrompts updates { *this, Celine::Vitalo::skin };   // or Ui::skin, in LEAN
```

calls `updates.poll()` from a timer it already runs, and adds `updates.menuItem()` to its settings
menu. An editor with questions of its own asks them first and polls this only while none is open;
one that reports the checks being turned on or off sets `onChecksChanged`. The words of the two
questions are the same in every plugin. The answer is kept per machine in
`<company folder>/<product>.settings`, under keys every plugin has always used, and the check
asks GitHub about the repository in `ProductInfo::repositoryUrl`. On Linux it needs
`NEEDS_CURL TRUE` and `JUCE_USE_CURL=1` for https.

## VITALO

The house's first look, for the plugins drawn in it (Céline and GALLERY): Jura, rounded corners,
the purple accent. Its own parts live in `CelineUI/Vitalo`, in namespace `Celine::Vitalo`, and a
plugin in LEAN compiles none of them.

| | |
|---|---|
| **Windows** | `Windows.h/.cpp`: the skin's set (`skin`) and every question (`showPrompt`, `PromptPanel`); `AboutPanel.h/.cpp` (`AboutPanel`, `showAboutWindow`), `ThemePanel.h/.cpp` (`ThemePanel`, `showThemeWindow`) |
| **Widgets** | `IconButton.h`, `ParameterControl.h/.cpp` (`KnobControl`, `FaderControl`), `SegmentedControl.h` |
| **Tests** | `tests/Vitalo/WindowTests.cpp` (writes `vitalo-about.png`, `vitalo-theme.png`, `vitalo-prompt.png`), `tests/Vitalo/SegmentedControlTests.cpp` |

What it draws everything else with stays in the house's folder, because LEAN stands on it too:
`LookAndFeelBase` (VITALO's menus, fields and buttons, which LEAN's look and feel overrides),
the fonts, `HouseOverrides.h`'s defaults (Jura, the corner radius) and the shipped values in
`ThemeRoles.h`. A VITALO plugin keeps the house's five files as they are and adds:

```cmake
target_link_libraries(SharedCode INTERFACE CelineUI CelineUIVitalo)
target_sources(Tests PRIVATE ${CELINE_UI_TESTS} ${CELINE_UI_VITALO_TESTS})
```

## LEAN

A second look, opt-in, for the plugins drawn in it (AURA and PHONICS): neutral greys, square
corners, Inter labels in spaced capitals, JetBrains Mono for every number, and the accent only
for what is selected or being touched. Everything it is lives in `CelineUI/Lean`, in namespace
`Celine::Lean`, and a plugin in VITALO compiles none of it.

| | |
|---|---|
| **Typography and spacing** | `Style.h/.cpp`: `medium`, `bold`, `heavy`, `mono`, `spaced`, `upper`, `Space`, `drawMasthead` |
| **Controls** | `Controls.h/.cpp`: `Segments`, `Toggle`, `NumberBox`, `ParameterBox`, `Chooser`, `Crumbs`, `BarSlider`, `NumberField`, `OutputFader`, `PaintedButton`, `ClickAway`, `Sheet`, `drawField` |
| **Look and feel** | `LookAndFeel.h/.cpp`: `LeanLookAndFeel`, the menus, fields, tooltips and call-outs |
| **Windows** | `Windows.h/.cpp`: the skin's set (`skin`); one frame (`WindowPage`) and its buttons (`WindowButton`); About (`AboutPage`), the theme editor (`ThemePage`), and every question (`showPrompt`) |
| **Colours** | `LeanThemeRoles.h` (the `ph*` greys and the value fill, and LEAN's values for the shared roles), `LeanTheme.h` (their accessors) |
| **Identity** | `LeanHouseOverrides.h` (square corners, Inter) |
| **Tests** | `tests/Lean/WindowTests.cpp`, `tests/Lean/NumberBoxTests.cpp` |

A LEAN plugin links it and adds its tests:

```cmake
target_link_libraries(SharedCode INTERFACE CelineUI CelineUILean)
target_sources(Tests PRIVATE ${CELINE_UI_TESTS} ${CELINE_UI_LEAN_TESTS})
```

and its five files say so, each in a line or two:

- **`PluginThemeRoles.h`**: `CELINE_LEAN_THEME_ROLES (X, "<group>")` at the head of
  `CELINE_PLUGIN_THEME_ROLES`, and `CELINE_PLUGIN_SHARED_ROLE_VALUES` as
  `CELINE_LEAN_SHARED_ROLE_VALUES`. The group is the heading the theme editor lists the greys under.
- **`PluginTheme.h`**: `#include <CelineUI/Lean/LeanTheme.h>`.
- **`PluginHouseOverrides.h`**: `#include <CelineUI/Lean/LeanHouseOverrides.h>`.
- **`ui/PluginLookAndFeel.h`**: `class PluginLookAndFeel : public Celine::Lean::LeanLookAndFeel {};`,
  with anything only that plugin draws differently overridden there. The windows own one.
- **`ProductInfo.h`**: as for the house; `repositoryUrl` is also where the update check asks.

Plus `Inter-Bold.ttf`, `Inter-Medium.ttf` and `Inter-ExtraBold.ttf` in its `assets/`.

An editor holds the house's `UpdatePrompts` with `Ui::skin` (see "Skins"); opens About and the theme editor with `showAboutWindow` and
`showThemeWindow`; and draws its toolbar with `drawMasthead`. The plugins bring the namespace
into their own with one line, `namespace Ui { using namespace Celine::Lean; }`, and write
`Ui::NumberBox` as before.

**The `ph*` names stay.** They are PHONICS's, where the look was first drawn, and a role's name is
its key in every theme ever saved. One name in every LEAN plugin is also what lets a theme saved
in one load into another and move the same greys.

## Working on the kit

To work on the kit itself, keep one checkout beside the plugins and point every
plugin at it:

```sh
cmake -B cmake-build-debug -DCELINE_UI_DIR="../CelineUI"
```

(or the same `-D` in each CLion CMake profile). One working copy, built by all three,
so an edit is made once and tried everywhere. CI never sets it, and builds exactly
the commit each plugin pins.

Three habits that keep this safe:

1. **Try a kit change in every plugin before committing it.** There is no CI of its
   own: the kit only means something compiled into a plugin.
2. **Commit the kit first, then move each plugin's submodule to that commit** — the
   one you actually built against.
3. **`git config push.recurseSubmodules check`** in each plugin repository. It refuses
   to push a plugin commit that points at a kit commit not yet pushed, which would
   otherwise break every CI run and every fresh clone.

A submodule checks out a commit, not a branch. Before editing inside
`modules/CelineUI`, `git switch main` there — or better, edit in the shared checkout.

## Conventions

All of these are silent when broken, which is why each has a test or a convention
behind it rather than a note.

**A colour is read at paint time.** `Theme::accent()` is a lookup, not a constant. A
colour handed to `setColour`, or painted into a drawable with `Assets::tint`, is a
snapshot and does not follow a theme. Where a JUCE widget insists on being *told*,
gather the colours into an `applyColours()` and call it from `lookAndFeelChanged()`
as well.

**A hover is derived, not themed.** `Theme::underPointer (fill, hovered, held)` is the
one rule, and both `LookAndFeelBase::drawButtonBackground` and
`IconButton::paintButton` call it. A hover with a colour of its own is a second thing
to keep in step with the first.

**Tinting is destructive.** `Assets::tint` writes the colour into the drawable, so
re-tinting colours the previous tint. Artwork has to be re-read from the binary each
time its colour changes.

**A window of its own hears nothing.** `sendLookAndFeelChange()` walks the editor's
tree. A `DialogWindow` (like the About window, the theme editor) is not in it, and has to
register with `Theme::palette()` directly.

**Assets are looked up by filename**, never by the BinaryData identifier, which JUCE
derives by stripping characters rather than replacing them. `Fonts.cpp` is the one
place allowed to touch `BinaryData` directly, because it is what implements the
lookup.

**`setSize` goes last in a constructor.** It fires `resized()`, which measures artwork
and children that must exist by then.

**Renaming a role breaks every saved theme**, because the identifier is the key in a
`.celthm` file. Adding, removing and regrouping are all free.

## Later

- **The assets.** The fonts and format marks above are duplicated in every plugin's
  `assets/`, and belong here with the code that loads them. That needs a rule for a
  plugin file with the same name as a kit file, since lookup is by filename.
- **The namespace.** The two looks are under `Celine::Vitalo` and `Celine::Lean`, and
  `Theme`, `Assets` and `Fonts` under `Celine`, but `LookAndFeelBase` is still at global
  scope. Worth moving, as a change of its own: every plugin's look and feel derives from it.

## Licence

AGPL-3.0. See `LICENSE` and `COPYING`.