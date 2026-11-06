pragma Singleton
import QtQuick 2.14

/*
 * Fluent 2 design tokens used by the application.
 *
 * Values follow the Fluent 2 design system defaults for the light and dark
 * themes. Toggling `dark` re-evaluates every binding that uses these tokens.
 * Registered in C++ as the `Theme` singleton of the `HidTool` module.
 */
QtObject {
    property bool dark: false

    // Brand ramp
    readonly property color brand: dark ? "#115EA3" : "#0F6CBD"
    readonly property color brandHover: dark ? "#0F6CBD" : "#115EA3"
    readonly property color brandPressed: "#0C3B5E"
    readonly property color brandSelected: "#0F548C"
    readonly property color accent: dark ? "#479EF5" : "#0F6CBD"
    readonly property color brandTint: dark ? "#082338" : "#E5F1FB"
    readonly property color foregroundOnBrand: "#FFFFFF"

    // Neutral backgrounds
    readonly property color background1: dark ? "#292929" : "#FFFFFF"
    readonly property color background2: dark ? "#242424" : "#FAFAFA"
    readonly property color background3: dark ? "#1F1F1F" : "#F5F5F5"
    readonly property color background4: dark ? "#1A1A1A" : "#F0F0F0"
    readonly property color background5: dark ? "#141414" : "#EBEBEB"
    readonly property color background6: dark ? "#0F0F0F" : "#E0E0E0"

    // Neutral foregrounds
    readonly property color foreground1: dark ? "#FFFFFF" : "#242424"
    readonly property color foreground2: dark ? "#D6D6D6" : "#424242"
    readonly property color foreground3: dark ? "#ADADAD" : "#616161"
    readonly property color foreground4: dark ? "#999999" : "#707070"
    readonly property color foregroundDisabled: dark ? "#5C5C5C" : "#BDBDBD"

    // Strokes
    readonly property color stroke1: dark ? "#666666" : "#D1D1D1"
    readonly property color stroke2: dark ? "#525252" : "#E0E0E0"

    // Interaction surfaces
    readonly property color subtleHover: dark ? "#383838" : "#F5F5F5"
    readonly property color subtlePressed: dark ? "#2E2E2E" : "#E0E0E0"
    readonly property color subtleBackground: dark ? "#333333" : "#F0F0F0"

    // Status
    readonly property color success: dark ? "#54B054" : "#0E700E"
    readonly property color successBackground: dark ? "#0E2C0E" : "#E9F5E9"
    readonly property color danger: dark ? "#F1707B" : "#C50F1F"
    readonly property color dangerBackground: dark ? "#3F1011" : "#FDF3F4"
    readonly property color dangerBorder: dark ? "#6E2A2D" : "#F1BBBB"
    readonly property color dangerHover: dark ? "#4A1A1C" : "#F3D9DC"

    // Typography (Fluent 2 type ramp)
    readonly property string fontFamily: "Microsoft YaHei"
    readonly property string monoFontFamily: "Consolas"
    readonly property int fontSizeCaption: 10
    readonly property int fontSizeBody: 12
    readonly property int fontSizeSubtitle2: 13
    readonly property int fontSizeSubtitle1: 16
    readonly property int fontSizeTitle3: 18
    readonly property int fontSizeTitle2: 22
    readonly property int lineCaption: 13
    readonly property int lineBody: 17

    // Corner radii
    readonly property int radiusSmall: 2
    readonly property int radiusMedium: 4
    readonly property int radiusLarge: 6
    readonly property int radiusXLarge: 8

    // Spacing scale
    readonly property int spaceXXS: 2
    readonly property int spaceXS: 4
    readonly property int spaceS: 8
    readonly property int spaceM: 12
    readonly property int spaceL: 16
    readonly property int spaceXL: 20
    readonly property int spaceXXL: 24
    readonly property int spaceXXXL: 32

    // Control metrics
    readonly property int controlHeight: 28
    readonly property int cardPadding: 12
    readonly property int focusRingWidth: 2
    readonly property int shadowBlur: 16
    readonly property color shadowColor: dark ? "#66000000" : "#26000000"
}
