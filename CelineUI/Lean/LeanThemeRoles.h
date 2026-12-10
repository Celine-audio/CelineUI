#pragma once

/*
    LEAN's colours: the neutral greys every LEAN plugin is drawn in, a scale from the window's
    ground up to the ink, each named for what it is used for rather than for how light it is,
    and the value fill, a grey too: the bar a value field fills up to its value, as Ableton's do.
    The accent is the house's, kept for what is selected or being touched.

    A LEAN plugin's PluginThemeRoles.h expands both lists:

        #define CELINE_PLUGIN_THEME_ROLES(X) CELINE_LEAN_THEME_ROLES (X, "PHONICS") ...its own...
        #define CELINE_PLUGIN_SHARED_ROLE_VALUES(X) CELINE_LEAN_SHARED_ROLE_VALUES (X)

    `group` is the heading the theme editor lists them under. The names are PHONICS's, where the
    look was first drawn, and stay so: a role's name is its key in every theme ever saved, so
    renaming one breaks them all. One name in every LEAN plugin is also what lets a theme saved in
    one load into another and move the same greys.
*/
#define CELINE_LEAN_THEME_ROLES(X, group)                                               \
    X (phWindow,  "Window",            group, 0xff0f0f0f)                               \
    X (phPage,    "Page",              group, 0xff171717)                               \
    X (phWell,    "Well",              group, 0xff111111)                               \
    X (phTile,    "Tile",              group, 0xff1f1f1f)                               \
    X (phControl, "Control",           group, 0xff262626)                               \
    X (phTrack,   "Track",             group, 0xff333333)                               \
    X (phRule,    "Rule",              group, 0xff2e2e2e)                               \
    X (phInk,     "Ink",               group, 0xfff5f5f5)                               \
    X (phDim,     "Value, secondary",  group, 0xffa3a3a3)                               \
    X (phLabel,   "Label",             group, 0xff737373)                               \
    X (phFaint,   "Label, faint",      group, 0xff525252)                               \
    X (phIndex,   "Section note",      group, 0xff4a4a4a)                               \
    X (phFill,    "Value fill",        group, 0xff3d3d3d)

/** LEAN's values for the house's shared roles, so the kit's own drawing -- popups, fields,
    tooltips -- wears the page's greys rather than the house aubergine. The accent is kept. */
#define CELINE_LEAN_SHARED_ROLE_VALUES(X)                                               \
    X (consoleBackground, 0xff171717)  /* phPage: the ground behind everything    */    \
    X (background,        0xff111111)  /* phWell: the recessed panes             */    \
    X (line,              0xff2e2e2e)  /* phRule: the one rule on the page       */    \
    X (headerBackground,  0xff0f0f0f)  /* phWindow: the band behind the toolbar  */    \
    X (headerText,        0xfff5f5f5)  /* phInk                                  */    \
    X (graphText,         0xffa3a3a3)  /* phDim                                  */    \
    X (grid,              0xff333333)  /* phTrack                                */    \
    X (button,            0xff262626)  /* phControl: what a button is filled with */   \
    X (field,             0xff111111)  /* phWell                                 */    \
    X (surface,           0xff262626)  /* phControl                              */    \
    X (surfaceBright,     0xff333333)  /* phTrack: hover and selection           */    \
    X (track,             0xff333333)  /* phTrack                                */    \
    X (handle,            0xfff5f5f5)  /* phInk                                  */    \
    X (text,              0xfff5f5f5)  /* phInk                                  */    \
    X (textDim,           0xffa3a3a3)  /* phDim                                  */    \
    X (comment,           0xff737373)  /* phLabel                                */    \
    X (textDisabled,      0xff525252)  /* phFaint                                */    \
    X (chrome,            0xff1f1f1f)  /* phTile: the popup and window panel     */
