import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

Item {
    id: timerView

    property bool darkMode: true
    property color cardTop: "#141414"
    property color cardBottom: "#101010"
    property color cardCrease: "#000000"
    property color cardBorder: "#232326"
    property color digitColor: "#e2e2e2"
    property color mutedColor: "#787882"
    property color surfaceColor: "#17171b"
    property color surfaceBorder: "#2a2a32"
    property color textColor: "#f4f4f5"

    readonly property bool active: backend.timerRunning
    readonly property bool setupVisible: !backend.timerRunning && !backend.timerPaused
    readonly property bool canReset: backend.timerRunning || backend.timerPaused || backend.timerRemainingSeconds === 0
    readonly property real padX: Math.max(16, width * 0.05)
    readonly property real topReserve: 54
    readonly property real bottomReserve: setupVisible ? 92 : 88
    readonly property real controlsReserve: setupVisible ? (width < 520 ? 210 : 178) : 76
    readonly property real availW: Math.max(120, width - padX * 2)
    readonly property real availH: Math.max(96, height - topReserve - bottomReserve - controlsReserve)

    readonly property real aspect: 0.90
    readonly property real colonRatio: 0.14
    readonly property real maxCardW: availW / (3.0 + 2.0 * colonRatio)
    readonly property real baseCardH: Math.min(availH, maxCardW / aspect)
    readonly property real cardH: Math.max(68, Math.min(baseCardH, Math.floor(baseCardH * backend.scaleFactor)))
    readonly property real cardW: Math.round(cardH * aspect)
    readonly property real colonW: Math.max(12, Math.round(cardW * colonRatio))

    readonly property var presets: [
        { sec: 60,   label: qsTr("1 min") },
        { sec: 300,  label: qsTr("5 min") },
        { sec: 600,  label: qsTr("10 min") },
        { sec: 900,  label: qsTr("15 min") },
        { sec: 1500, label: qsTr("25 min") },
        { sec: 1800, label: qsTr("30 min") },
        { sec: 3600, label: qsTr("60 min") }
    ]

    Column {
        anchors.centerIn: parent
        anchors.verticalCenterOffset: active ? -6 : -14
        spacing: active ? Math.max(16, Math.round(cardH * 0.08)) : 18

        // Three split-flap cards (HH : MM : SS), always left-to-right.
        Row {
            id: cardRow
            anchors.horizontalCenter: parent.horizontalCenter
            LayoutMirroring.enabled: false
            LayoutMirroring.childrenInherit: true
            spacing: 0

            FlipCard {
                width: timerView.cardW
                height: timerView.cardH
                text: backend.timerHours
                animate: timerView.visible
                fontFamily: backend.clockFontFamily
                topColor: timerView.cardTop
                bottomColor: timerView.cardBottom
                creaseColor: timerView.cardCrease
                borderColor: timerView.cardBorder
                digitColor: timerView.digitColor
                lightMode: !timerView.darkMode
            }

            Item {
                width: timerView.colonW
                height: timerView.cardH
                Column {
                    anchors.centerIn: parent
                    spacing: Math.max(8, Math.round(timerView.cardH * 0.12))
                    Rectangle {
                        width: Math.max(5, Math.round(timerView.cardH * 0.042))
                        height: width
                        radius: width / 2
                        color: timerView.mutedColor
                        opacity: 0.7
                    }
                    Rectangle {
                        width: Math.max(5, Math.round(timerView.cardH * 0.042))
                        height: width
                        radius: width / 2
                        color: timerView.mutedColor
                        opacity: 0.7
                    }
                }
            }

            FlipCard {
                width: timerView.cardW
                height: timerView.cardH
                text: backend.timerMinutes
                animate: timerView.visible
                fontFamily: backend.clockFontFamily
                topColor: timerView.cardTop
                bottomColor: timerView.cardBottom
                creaseColor: timerView.cardCrease
                borderColor: timerView.cardBorder
                digitColor: timerView.digitColor
                lightMode: !timerView.darkMode
            }

            Item {
                width: timerView.colonW
                height: timerView.cardH
                Column {
                    anchors.centerIn: parent
                    spacing: Math.max(8, Math.round(timerView.cardH * 0.12))
                    Rectangle {
                        width: Math.max(5, Math.round(timerView.cardH * 0.042))
                        height: width
                        radius: width / 2
                        color: timerView.mutedColor
                        opacity: 0.7
                    }
                    Rectangle {
                        width: Math.max(5, Math.round(timerView.cardH * 0.042))
                        height: width
                        radius: width / 2
                        color: timerView.mutedColor
                        opacity: 0.7
                    }
                }
            }

            FlipCard {
                width: timerView.cardW
                height: timerView.cardH
                text: backend.timerSeconds
                animate: timerView.visible
                fontFamily: backend.clockFontFamily
                topColor: timerView.cardTop
                bottomColor: timerView.cardBottom
                creaseColor: timerView.cardCrease
                borderColor: timerView.cardBorder
                digitColor: timerView.digitColor
                lightMode: !timerView.darkMode
            }
        }

        // Thin horizontal progress bar visible while timer is running or paused.
        Rectangle {
            visible: backend.timerRunning || backend.timerPaused
            anchors.horizontalCenter: parent.horizontalCenter
            width: Math.min(cardRow.width, 520)
            height: 4
            radius: Math.min(2, theme.radius)
            color: timerView.darkMode ? "#222228" : "#d4d7df"

            Rectangle {
                height: parent.height
                width: parent.width * backend.timerProgress
                radius: parent.radius
                color: theme.accent
                Behavior on width { NumberAnimation { duration: 250; easing.type: Easing.OutCubic } }
            }
        }

        // Primary action row: Reset + Start/Pause/Resume.
        Row {
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: 12

            Rectangle {
                id: resetBtn
                width: 118
                height: 40
                radius: theme.radius
                color: resetHover.hovered && timerView.canReset
                    ? (timerView.darkMode ? "#26262e" : "#e5e7ef")
                    : timerView.surfaceColor
                border.color: timerView.surfaceBorder
                border.width: 1
                opacity: timerView.canReset ? 1.0 : 0.42

                Row {
                    anchors.centerIn: parent
                    spacing: 8
                    LineIcon {
                        name: "reset"
                        width: 16
                        height: 16
                        color: timerView.textColor
                        anchors.verticalCenter: parent.verticalCenter
                    }
                    Text {
                        text: qsTr("Reset")
                        color: timerView.textColor
                        font.pixelSize: 13
                        font.weight: Font.DemiBold
                        anchors.verticalCenter: parent.verticalCenter
                    }
                }

                HoverHandler { id: resetHover }
                MouseArea {
                    anchors.fill: parent
                    enabled: timerView.canReset
                    cursorShape: Qt.PointingHandCursor
                    onClicked: backend.resetTimer()
                }
            }

            Rectangle {
                id: startBtn
                width: 132
                height: 40
                radius: theme.radius
                color: startHover.hovered
                    ? Qt.lighter(theme.accent, 1.08)
                    : theme.accent

                Row {
                    anchors.centerIn: parent
                    spacing: 8
                    LineIcon {
                        name: backend.timerRunning ? "pause" : "play"
                        width: 16
                        height: 16
                        color: theme.accentForeground
                        anchors.verticalCenter: parent.verticalCenter
                    }
                    Text {
                        text: backend.timerRunning
                            ? qsTr("Pause")
                            : backend.timerPaused
                                ? qsTr("Resume")
                                : qsTr("Start")
                        color: theme.accentForeground
                        font.pixelSize: 13
                        font.weight: Font.Bold
                        anchors.verticalCenter: parent.verticalCenter
                    }
                }

                HoverHandler { id: startHover }
                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: backend.startPauseTimer()
                }
            }
        }

        // Quick presets + manual H:M:S steppers (collapsed while timer runs or
        // is paused so the flip display expands and paused time is protected).
        Column {
            visible: timerView.setupVisible
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: 14

            Flow {
                id: presetFlow
                anchors.horizontalCenter: parent.horizontalCenter
                width: Math.min(timerView.availW, 476)
                spacing: 8

                Repeater {
                    model: timerView.presets
                    delegate: Rectangle {
                        property bool selected: backend.timerConfiguredSeconds === modelData.sec
                        width: presetTxt.implicitWidth + 22
                        height: 30
                        radius: theme.radius
                        color: selected
                            ? theme.accent
                            : presetHover.hovered
                                ? (timerView.darkMode ? "#26262e" : "#e5e7ef")
                                : timerView.surfaceColor
                        border.color: selected ? theme.accent : timerView.surfaceBorder
                        border.width: 1

                        Text {
                            id: presetTxt
                            anchors.centerIn: parent
                            text: modelData.label
                            color: selected ? theme.accentForeground : timerView.textColor
                            font.pixelSize: 12
                            font.weight: selected ? Font.Bold : Font.Medium
                        }

                        HoverHandler { id: presetHover }
                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: backend.setTimerPreset(modelData.sec)
                        }
                    }
                }
            }

            // Compact manual H : M : S steppers.
            Row {
                anchors.horizontalCenter: parent.horizontalCenter
                LayoutMirroring.enabled: false
                spacing: 10

                component TimeStepper: Column {
                    id: st
                    property string label: ""
                    property int value: 0
                    property int partIndex: 0
                    spacing: 4

                    Row {
                        anchors.horizontalCenter: parent.horizontalCenter
                        spacing: 4

                        Rectangle {
                            width: 26; height: 28
                            radius: Math.min(4, theme.radius)
                            color: minusHover.hovered ? (timerView.darkMode ? "#2a2a34" : "#dfe2ec") : timerView.surfaceColor
                            border.color: timerView.surfaceBorder
                            border.width: 1
                            Text { anchors.centerIn: parent; text: "−"; color: timerView.textColor; font.pixelSize: 14 }
                            HoverHandler { id: minusHover }
                            MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: backend.adjustTimerPart(st.partIndex, -1) }
                        }

                        Rectangle {
                            width: 40; height: 28
                            radius: Math.min(4, theme.radius)
                            color: timerView.surfaceColor
                            border.color: timerView.surfaceBorder
                            border.width: 1
                            Text {
                                anchors.centerIn: parent
                                text: st.value < 10 ? "0" + st.value : "" + st.value
                                color: timerView.textColor
                                font.pixelSize: 13
                                font.weight: Font.DemiBold
                                font.family: "monospace"
                            }
                        }

                        Rectangle {
                            width: 26; height: 28
                            radius: Math.min(4, theme.radius)
                            color: plusHover.hovered ? (timerView.darkMode ? "#2a2a34" : "#dfe2ec") : timerView.surfaceColor
                            border.color: timerView.surfaceBorder
                            border.width: 1
                            Text { anchors.centerIn: parent; text: "+"; color: timerView.textColor; font.pixelSize: 14 }
                            HoverHandler { id: plusHover }
                            MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: backend.adjustTimerPart(st.partIndex, 1) }
                        }
                    }

                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: st.label
                        color: timerView.mutedColor
                        font.pixelSize: 10
                        font.weight: Font.Medium
                        font.letterSpacing: 0.6
                    }
                }

                TimeStepper { label: qsTr("HOURS"); value: backend.timerConfigHours; partIndex: 0 }
                TimeStepper { label: qsTr("MINUTES"); value: backend.timerConfigMinutes; partIndex: 1 }
                TimeStepper { label: qsTr("SECONDS"); value: backend.timerConfigSeconds; partIndex: 2 }
            }
        }
    }
}
