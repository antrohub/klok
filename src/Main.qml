import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

ApplicationWindow {
    id: win
    width: 960
    height: 620
    minimumWidth: 340
    minimumHeight: 360
    visible: true
    title: "Klok"
    color: paletteBackground

    Material.theme: backend.darkMode ? Material.Dark : Material.Light
    Material.accent: theme.accent
    Material.roundedScale: theme.radius

    property bool helpVisible: false
    property bool hudVisible: false
    readonly property bool isFullscreen: win.visibility === Window.FullScreen
    readonly property bool isEditingText: win.activeFocusItem !== null && win.activeFocusItem.hasOwnProperty("cursorPosition")

    // Classic dark & light flip-clock palettes matching aflipclock.com, paired
    // with Omarchy's live accent and Hyprland corner rounding.
    readonly property color paletteBackground: backend.darkMode ? "#000000" : "#f3f4f6"
    readonly property color paletteCardTop: backend.darkMode ? "#141414" : "#ffffff"
    readonly property color paletteCardBottom: backend.darkMode ? "#101010" : "#fafafb"
    readonly property color paletteCardCrease: backend.darkMode ? "#000000" : "#d4d7de"
    readonly property color paletteCardBorder: backend.darkMode ? "#232326" : "#e5e7eb"
    readonly property color paletteDigit: backend.darkMode ? "#e2e2e2" : "#111111"
    readonly property color paletteMeta: backend.darkMode ? "#787882" : "#6b7280"
    readonly property color paletteSeconds: backend.darkMode ? "#c8c8ce" : "#111111"
    readonly property color paletteSurface: backend.darkMode ? "#151519" : "#ffffff"
    readonly property color paletteSurfaceBorder: backend.darkMode ? "#27272f" : "#dfe2ea"
    readonly property color paletteText: backend.darkMode ? "#f4f4f5" : "#111114"
    readonly property color paletteIcon: backend.darkMode ? "#a1a1aa" : "#4b5563"

    // In Clock mode (and while Timer runs), hide controls and cursor after
    // inactivity; while configuring Timer or Alarm, keep controls accessible.
    readonly property bool shouldAutoHide: backend.mode === 0 || (backend.mode === 1 && backend.timerRunning)
    readonly property bool chromeVisible: !shouldAutoHide || hudVisible || helpVisible || backend.alertActive

    Behavior on color { ColorAnimation { duration: 180 } }

    function toggleFullscreen() {
        if (win.visibility === Window.FullScreen)
            win.showNormal()
        else
            win.showFullScreen()
    }

    function wakeHud() {
        hudVisible = true
        idleTimer.restart()
    }

    Timer {
        id: idleTimer
        interval: 2400
        onTriggered: {
            if (!topBarHover.hovered && !dockHover.hovered && !win.helpVisible)
                win.hudVisible = false
        }
    }

    Shortcut {
        sequence: "Space"
        context: Qt.ApplicationShortcut
        enabled: !win.isEditingText
        onActivated: {
            if (backend.alertActive)
                backend.dismissAlert()
            else if (backend.mode === 1)
                backend.startPauseTimer()
            else
                win.toggleFullscreen()
        }
    }
    Shortcut { sequence: "F"; context: Qt.ApplicationShortcut; enabled: !win.isEditingText; onActivated: win.toggleFullscreen() }
    Shortcut { sequence: "F11"; context: Qt.ApplicationShortcut; onActivated: win.toggleFullscreen() }
    Shortcut {
        sequence: "Escape"
        context: Qt.ApplicationShortcut
        onActivated: {
            if (backend.alertActive)
                backend.dismissAlert()
            else if (win.helpVisible)
                win.helpVisible = false
            else if (alarmPage.composerOpen)
                alarmPage.composerOpen = false
            else if (win.isFullscreen)
                win.showNormal()
        }
    }
    Shortcut { sequence: "1"; context: Qt.ApplicationShortcut; enabled: !win.isEditingText; onActivated: { backend.setMode(0); win.wakeHud() } }
    Shortcut { sequence: "2"; context: Qt.ApplicationShortcut; enabled: !win.isEditingText; onActivated: { backend.setMode(1); win.wakeHud() } }
    Shortcut { sequence: "3"; context: Qt.ApplicationShortcut; enabled: !win.isEditingText; onActivated: { backend.setMode(2); win.wakeHud() } }
    Shortcut { sequence: "T"; context: Qt.ApplicationShortcut; enabled: !win.isEditingText; onActivated: backend.toggleDarkMode() }
    Shortcut { sequence: "L"; context: Qt.ApplicationShortcut; enabled: !win.isEditingText; onActivated: translator.toggleLanguage() }
    Shortcut { sequence: "+"; context: Qt.ApplicationShortcut; enabled: !win.isEditingText; onActivated: backend.zoomIn() }
    Shortcut { sequence: "="; context: Qt.ApplicationShortcut; enabled: !win.isEditingText; onActivated: backend.zoomIn() }
    Shortcut { sequence: "-"; context: Qt.ApplicationShortcut; enabled: !win.isEditingText; onActivated: backend.zoomOut() }
    Shortcut { sequence: "0"; context: Qt.ApplicationShortcut; enabled: !win.isEditingText; onActivated: backend.resetZoom() }
    Shortcut { sequence: "?"; context: Qt.ApplicationShortcut; enabled: !win.isEditingText; onActivated: win.helpVisible = !win.helpVisible }
    Shortcut { sequence: "Q"; context: Qt.ApplicationShortcut; enabled: !win.isEditingText; onActivated: Qt.quit() }

    // Right-to-left languages mirror window chrome; clock cards remain LTR.
    Item {
        id: root
        anchors.fill: parent
        LayoutMirroring.enabled: Qt.application.layoutDirection === Qt.RightToLeft
        LayoutMirroring.childrenInherit: true

        // Pointer tracker for idle auto-hide and double-click fullscreen in Clock mode.
        MouseArea {
            anchors.fill: parent
            hoverEnabled: true
            propagateComposedEvents: true
            cursorShape: win.chromeVisible ? Qt.ArrowCursor : Qt.BlankCursor
            property real lastX: -1
            property real lastY: -1
            onPositionChanged: function(mouse) {
                if (lastX < 0) {
                    lastX = mouse.x
                    lastY = mouse.y
                    return
                }
                if (Math.abs(mouse.x - lastX) + Math.abs(mouse.y - lastY) >= 4) {
                    lastX = mouse.x
                    lastY = mouse.y
                    win.wakeHud()
                }
            }
            onPressed: function(mouse) {
                win.wakeHud()
                mouse.accepted = false
            }
            onDoubleClicked: {
                if (backend.mode === 0)
                    win.toggleFullscreen()
            }
        }

        // === MODE 0: CLOCK (always 24h, in-card date/weekday, discreet seconds) ===
        Item {
            id: clockPage
            anchors.fill: parent
            visible: backend.mode === 0

            readonly property real cardAspect: 0.94
            readonly property real gapRatio: 0.075
            readonly property real padX: Math.max(18, width * 0.06)
            readonly property real padY: Math.max(64, height * 0.12)
            readonly property real availW: Math.max(80, width - padX * 2)
            readonly property real availH: Math.max(80, height - padY * 2)

            readonly property real horizCardWMax: availW / (2.0 + gapRatio)
            readonly property real horizCardH: Math.min(availH, horizCardWMax / cardAspect)
            readonly property real vertCardHMax: availH / (2.0 + gapRatio)
            readonly property real vertCardH: Math.min(vertCardHMax, availW / cardAspect)

            readonly property bool stacked: vertCardH > horizCardH * 1.12
            readonly property real maxFitCardH: stacked ? vertCardH : horizCardH
            readonly property real cardH: Math.max(64, Math.min(maxFitCardH, Math.floor(maxFitCardH * backend.scaleFactor)))
            readonly property real cardW: Math.round(cardH * cardAspect)
            readonly property real cardGap: Math.max(8, Math.round((stacked ? cardH : cardW) * gapRatio))

            Grid {
                anchors.centerIn: parent
                LayoutMirroring.enabled: false
                LayoutMirroring.childrenInherit: true
                columns: clockPage.stacked ? 1 : 2
                spacing: clockPage.cardGap

                FlipCard {
                    width: clockPage.cardW
                    height: clockPage.cardH
                    text: backend.hours
                    animate: clockPage.visible
                    topLeftText: {
                        void backend.currentDate
                        void translator.language
                        return backend.formatShortDate(translator.language)
                    }
                    fontFamily: backend.clockFontFamily
                    topColor: win.paletteCardTop
                    bottomColor: win.paletteCardBottom
                    creaseColor: win.paletteCardCrease
                    borderColor: win.paletteCardBorder
                    digitColor: win.paletteDigit
                    metaColor: win.paletteMeta
                    secondsColor: win.paletteSeconds
                    lightMode: !backend.darkMode
                }

                FlipCard {
                    width: clockPage.cardW
                    height: clockPage.cardH
                    text: backend.minutes
                    animate: clockPage.visible
                    topRightText: {
                        void backend.currentDate
                        void translator.language
                        return backend.formatWeekday(translator.language)
                    }
                    bottomRightText: backend.seconds
                    fontFamily: backend.clockFontFamily
                    topColor: win.paletteCardTop
                    bottomColor: win.paletteCardBottom
                    creaseColor: win.paletteCardCrease
                    borderColor: win.paletteCardBorder
                    digitColor: win.paletteDigit
                    metaColor: win.paletteMeta
                    secondsColor: win.paletteSeconds
                    lightMode: !backend.darkMode
                }
            }
        }

        // === MODE 1: TIMER ===
        TimerView {
            id: timerPage
            anchors.fill: parent
            visible: backend.mode === 1
            darkMode: backend.darkMode
            cardTop: win.paletteCardTop
            cardBottom: win.paletteCardBottom
            cardCrease: win.paletteCardCrease
            cardBorder: win.paletteCardBorder
            digitColor: win.paletteDigit
            mutedColor: win.paletteMeta
            surfaceColor: win.paletteSurface
            surfaceBorder: win.paletteSurfaceBorder
            textColor: win.paletteText
        }

        // === MODE 2: ALARM ===
        AlarmView {
            id: alarmPage
            anchors.fill: parent
            visible: backend.mode === 2
            darkMode: backend.darkMode
            cardTop: win.paletteCardTop
            cardBottom: win.paletteCardBottom
            cardCrease: win.paletteCardCrease
            cardBorder: win.paletteCardBorder
            digitColor: win.paletteDigit
            metaColor: win.paletteMeta
            secondsColor: win.paletteSeconds
            surfaceColor: win.paletteSurface
            surfaceBorder: win.paletteSurfaceBorder
            textColor: win.paletteText
        }

        // === TOP-RIGHT MINIMALIST UTILITY ICONS (Theme, Language, ?, Full) ===
        Row {
            id: topUtilityBar
            anchors.top: parent.top
            anchors.right: parent.right
            anchors.topMargin: 14
            anchors.rightMargin: 16
            spacing: 4
            opacity: win.chromeVisible && !win.helpVisible && !backend.alertActive ? 1.0 : 0.0
            visible: opacity > 0.01
            z: 50

            Behavior on opacity { NumberAnimation { duration: 180 } }

            HoverHandler {
                id: topBarHover
                onHoveredChanged: {
                    if (hovered) {
                        idleTimer.stop()
                        win.hudVisible = true
                    } else {
                        idleTimer.restart()
                    }
                }
            }

            component UtilityIconButton: Rectangle {
                id: ubtn
                property string iconName: ""
                property string tip: ""
                property string microTag: ""
                property bool highlighted: false
                signal triggered()
                signal secondaryTriggered()

                width: microTag.length > 0 ? 46 : 34
                height: 34
                radius: theme.radius
                color: uHover.hovered
                    ? (backend.darkMode ? "#1f1f26" : "#e5e7ef")
                    : "transparent"

                Row {
                    anchors.centerIn: parent
                    spacing: 3

                    LineIcon {
                        name: ubtn.iconName
                        width: 18
                        height: 18
                        color: ubtn.highlighted
                            ? theme.accent
                            : uHover.hovered
                                ? win.paletteText
                                : win.paletteIcon
                        anchors.verticalCenter: parent.verticalCenter
                    }

                    Text {
                        visible: ubtn.microTag.length > 0
                        text: ubtn.microTag
                        color: uHover.hovered ? win.paletteText : win.paletteIcon
                        font.pixelSize: 10
                        font.weight: Font.DemiBold
                        anchors.verticalCenter: parent.verticalCenter
                    }
                }

                HoverHandler { id: uHover }
                MouseArea {
                    anchors.fill: parent
                    acceptedButtons: Qt.LeftButton | Qt.RightButton
                    cursorShape: Qt.PointingHandCursor
                    onClicked: function(mouse) {
                        win.wakeHud()
                        if (mouse.button === Qt.RightButton)
                            ubtn.secondaryTriggered()
                        else
                            ubtn.triggered()
                    }
                }

                ToolTip.visible: uHover.hovered && ubtn.tip.length > 0
                ToolTip.delay: 350
                ToolTip.text: ubtn.tip
            }

            UtilityIconButton {
                iconName: backend.darkMode ? "sun" : "moon"
                tip: backend.darkMode ? qsTr("Switch to light theme") : qsTr("Switch to dark theme")
                onTriggered: backend.toggleDarkMode()
            }

            UtilityIconButton {
                iconName: "globe"
                microTag: translator.shortCode
                highlighted: translator.hasOverride
                tip: translator.hasOverride
                    ? qsTr("Language: %1 — click to switch, right-click for system").arg(translator.shortCode)
                    : qsTr("Language: %1 (system) — click to switch").arg(translator.shortCode)
                onTriggered: translator.toggleLanguage()
                onSecondaryTriggered: translator.resetLanguageOverride()
            }

            UtilityIconButton {
                iconName: "help"
                tip: qsTr("Keyboard Shortcuts")
                onTriggered: win.helpVisible = !win.helpVisible
            }

            UtilityIconButton {
                iconName: win.isFullscreen ? "exit-fullscreen" : "fullscreen"
                tip: qsTr("Toggle fullscreen")
                highlighted: win.isFullscreen
                onTriggered: win.toggleFullscreen()
            }
        }

        // === BOTTOM FLOATING NAVIGATION DOCK (Clock, Timer, Alarm) ===
        Rectangle {
            id: bottomDock
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.bottom: parent.bottom
            anchors.bottomMargin: 18
            width: dockRow.implicitWidth + 12
            height: root.width < 390 ? 44 : 52
            radius: theme.radius
            color: backend.darkMode ? "#e6141418" : "#f5ffffff"
            border.color: win.paletteSurfaceBorder
            border.width: 1
            opacity: win.chromeVisible && !win.helpVisible && !backend.alertActive ? 1.0 : 0.0
            visible: opacity > 0.01
            z: 50

            Behavior on opacity { NumberAnimation { duration: 180 } }

            HoverHandler {
                id: dockHover
                onHoveredChanged: {
                    if (hovered) {
                        idleTimer.stop()
                        win.hudVisible = true
                    } else {
                        idleTimer.restart()
                    }
                }
            }

            Row {
                id: dockRow
                anchors.centerIn: parent
                spacing: 4

                component DockTab: Rectangle {
                    id: tab
                    property int targetMode: 0
                    property string iconName: ""
                    property string label: ""
                    property bool showDot: false
                    readonly property bool active: backend.mode === targetMode
                    readonly property bool compact: root.width < 390
                    // In light mode, a high-luminance accent (like default yellow)
                    // reads crisper as a filled chip with dark ink than colored text on white.
                    readonly property bool filledActiveLight: !backend.darkMode && theme.accentForeground === "black"

                    width: compact ? 52 : Math.max(76, tabLabel.implicitWidth + 28)
                    height: compact ? 34 : 42
                    radius: Math.min(4, theme.radius)
                    color: active
                        ? (filledActiveLight ? theme.accent : (backend.darkMode ? "#23232c" : "#eef0f6"))
                        : tabHover.hovered
                            ? (backend.darkMode ? "#1c1c23" : "#f3f4f8")
                            : "transparent"

                    Column {
                        anchors.centerIn: parent
                        spacing: tab.compact ? 0 : 2

                        Item {
                            anchors.horizontalCenter: parent.horizontalCenter
                            width: 18
                            height: 18

                            LineIcon {
                                anchors.centerIn: parent
                                name: tab.iconName
                                width: 17
                                height: 17
                                color: tab.active
                                    ? (tab.filledActiveLight ? theme.accentForeground : theme.accent)
                                    : tabHover.hovered
                                        ? win.paletteText
                                        : win.paletteIcon
                            }

                            Rectangle {
                                visible: tab.showDot
                                width: 6
                                height: 6
                                radius: 3
                                anchors.top: parent.top
                                anchors.right: parent.right
                                anchors.topMargin: -1
                                anchors.rightMargin: -2
                                color: tab.active && tab.filledActiveLight ? theme.accentForeground : theme.accent
                            }
                        }

                        Text {
                            id: tabLabel
                            visible: !tab.compact
                            anchors.horizontalCenter: parent.horizontalCenter
                            text: tab.label
                            color: tab.active
                                ? (tab.filledActiveLight ? theme.accentForeground : theme.accent)
                                : tabHover.hovered
                                    ? win.paletteText
                                    : win.paletteIcon
                            font.pixelSize: 11
                            font.weight: tab.active ? Font.DemiBold : Font.Normal
                        }
                    }

                    HoverHandler { id: tabHover }
                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            backend.setMode(tab.targetMode)
                            win.wakeHud()
                        }
                    }

                    ToolTip.visible: tab.compact && tabHover.hovered
                    ToolTip.delay: 350
                    ToolTip.text: tab.label
                }

                DockTab {
                    targetMode: 0
                    iconName: "clock"
                    label: qsTr("Clock")
                }

                DockTab {
                    targetMode: 1
                    iconName: "timer"
                    label: qsTr("Timer")
                    showDot: backend.timerRunning && backend.mode !== 1
                }

                DockTab {
                    targetMode: 2
                    iconName: "alarm"
                    label: qsTr("Alarm")
                    showDot: backend.activeAlarmCount > 0 || backend.snoozeActive
                }
            }
        }

        ShortcutsOverlay {
            visible: win.helpVisible
            darkMode: backend.darkMode
            onClosed: win.helpVisible = false
        }

        AlertOverlay {
            visible: backend.alertActive
            darkMode: backend.darkMode
        }
    }
}
