pragma Singleton

import QtQuick
import MacFiles

// Every color, radius and duration used by the UI. Values come from the
// current theme file (docs/THEMES.md); color changes are animated here, once,
// so switching themes cross-fades the whole app.
QtObject {
    id: theme

    readonly property var colors: ThemeManager.colors
    readonly property var metrics: ThemeManager.metrics
    readonly property bool dark: ThemeManager.dark

    readonly property real radiusButton: metrics.radius_button
    readonly property real radiusRow: metrics.radius_row
    readonly property real radiusCard: metrics.radius_card
    readonly property real radiusSmall: metrics.radius_small
    readonly property int durationHover: metrics.duration_hover
    readonly property int durationTheme: metrics.duration_theme
    readonly property int durationToast: metrics.duration_toast

    readonly property int headerHeight: 47
    readonly property int sidebarWidth: 240
    readonly property int fontSize: 13
    // The bundled UI font (assets/fonts). theme::installUiFont makes it the
    // app's default font, so Text uses it without naming it; name it where a
    // font is built. tst_ui_dialogs checks the two agree.
    readonly property string fontFamily: "Adwaita Sans"
    readonly property int nameWeight: Font.Medium // of file and folder names, in the views and the sidebar
    property color windowBg: colors.window_bg
    property color windowFg: colors.window_fg
    property color viewBg: colors.view_bg
    property color viewFg: colors.view_fg
    property color headerbarBg: colors.headerbar_bg
    property color headerbarFg: colors.headerbar_fg
    property color sidebarBg: colors.sidebar_bg
    property color sidebarFg: colors.sidebar_fg
    property color popoverBg: colors.popover_bg
    property color popoverFg: colors.popover_fg
    property color cardBg: colors.card_bg
    property color dimFg: colors.dim_fg
    property color accentBg: colors.accent_bg
    property color accentFg: colors.accent_fg
    property color accent: colors.accent
    property color destructive: colors.destructive
    property color border: colors.border
    property color hoverBg: colors.hover_bg
    property color activeBg: colors.active_bg
    property color selectedBg: colors.selected_bg
    property color shade: colors.shade
    property color rubberbandBg: colors.rubberband_bg

    Behavior on windowBg { ColorAnimation { duration: theme.durationTheme; easing.type: Easing.OutCubic } }
    Behavior on windowFg { ColorAnimation { duration: theme.durationTheme; easing.type: Easing.OutCubic } }
    Behavior on viewBg { ColorAnimation { duration: theme.durationTheme; easing.type: Easing.OutCubic } }
    Behavior on viewFg { ColorAnimation { duration: theme.durationTheme; easing.type: Easing.OutCubic } }
    Behavior on headerbarBg { ColorAnimation { duration: theme.durationTheme; easing.type: Easing.OutCubic } }
    Behavior on headerbarFg { ColorAnimation { duration: theme.durationTheme; easing.type: Easing.OutCubic } }
    Behavior on sidebarBg { ColorAnimation { duration: theme.durationTheme; easing.type: Easing.OutCubic } }
    Behavior on sidebarFg { ColorAnimation { duration: theme.durationTheme; easing.type: Easing.OutCubic } }
    Behavior on popoverBg { ColorAnimation { duration: theme.durationTheme; easing.type: Easing.OutCubic } }
    Behavior on popoverFg { ColorAnimation { duration: theme.durationTheme; easing.type: Easing.OutCubic } }
    Behavior on cardBg { ColorAnimation { duration: theme.durationTheme; easing.type: Easing.OutCubic } }
    Behavior on dimFg { ColorAnimation { duration: theme.durationTheme; easing.type: Easing.OutCubic } }
    Behavior on accentBg { ColorAnimation { duration: theme.durationTheme; easing.type: Easing.OutCubic } }
    Behavior on accentFg { ColorAnimation { duration: theme.durationTheme; easing.type: Easing.OutCubic } }
    Behavior on accent { ColorAnimation { duration: theme.durationTheme; easing.type: Easing.OutCubic } }
    Behavior on destructive { ColorAnimation { duration: theme.durationTheme; easing.type: Easing.OutCubic } }
    Behavior on border { ColorAnimation { duration: theme.durationTheme; easing.type: Easing.OutCubic } }
    Behavior on hoverBg { ColorAnimation { duration: theme.durationTheme; easing.type: Easing.OutCubic } }
    Behavior on activeBg { ColorAnimation { duration: theme.durationTheme; easing.type: Easing.OutCubic } }
    Behavior on shade { ColorAnimation { duration: theme.durationTheme; easing.type: Easing.OutCubic } }
    Behavior on selectedBg { ColorAnimation { duration: theme.durationTheme; easing.type: Easing.OutCubic } }
    Behavior on rubberbandBg { ColorAnimation { duration: theme.durationTheme; easing.type: Easing.OutCubic } }
}
