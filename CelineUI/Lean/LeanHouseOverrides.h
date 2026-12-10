#pragma once

/*
    LEAN's identity beyond its colours: the faces and the corner radius the kit draws its own
    drawing with (see CelineUI/HouseOverrides.h). A LEAN plugin's PluginHouseOverrides.h is

        #include <CelineUI/Lean/LeanHouseOverrides.h>

    and Inter-Bold.ttf, Inter-ExtraBold.ttf and Inter-Medium.ttf have to be in its assets/.
*/

/** Square everywhere. Every rounded path in the kit reads this, so a button, a field, a
    popup and a window's panel are all square without any of them being touched. */
#define CELINE_PLUGIN_CORNER_RADIUS 0.0f

/** Inter, in the two weights the page uses. The kit's "light" is the label face (Inter
    Bold, so it reads at small sizes on a dark ground) and its "bold" is the heavier one
    the page reserves for titles. The logo face is the heavier one too: a name set in the
    same face as the page's titles is the same mark as the page's titles. */
#define CELINE_PLUGIN_FONT_LIGHT "Inter-Bold.ttf"
#define CELINE_PLUGIN_FONT_BOLD  "Inter-ExtraBold.ttf"
#define CELINE_PLUGIN_FONT_LOGO  "Inter-ExtraBold.ttf"
