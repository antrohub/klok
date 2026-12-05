import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

Item {
    id: alarmView

    property bool darkMode: true
    property color cardTop: "#141414"
    property color cardBottom: "#101010"
    property color cardCrease: "#000000"
    property color cardBorder: "#232326"
    property color digitColor: "#e2e2e2"
    property color metaColor: "#787882"
    property color secondsColor: "#c8c8ce"
    property color surfaceColor: "#17171b"
    property color surfaceBorder: "#2a2a32"
    property color textColor: "#f4f4f5"

    property bool composerOpen: false
    property int draftHour: 7
    property int draftMinute: 30
    property int draftDaysMask: 0

    readonly property var dayInitials: [
        qsTr("Su"), qsTr("Mo"), qsTr("Tu"), qsTr("We"), qsTr("Th"), qsTr("Fr"), qsTr("Sa")
    ]

    function formatDaysSummary(mask) {
        if (mask === 0)
            return qsTr("Once")
        if (mask === 0x7F)
            return qsTr("Every day")
        if (mask === 0x3E)
            return qsTr("Weekdays")
        if (mask === 0x41)
            return qsTr("Weekends")
        var parts = []
        for (var i = 0; i < 7; i++) {
            if (mask & (1 << i))
                parts.push(dayInitials[i])
        }
        return parts.join(" · ")
    }

    function openComposer() {
        var now = backend.currentTime
        var next = new Date(now.getTime() + 5 * 60000)
        draftHour = next.getHours()
        draftMinute = next.getMinutes()
        draftDaysMask = 0
        labelField.text = ""
        composerOpen = true
    }

    readonly property real padX: Math.max(16, width * 0.06)
    readonly property real maxPanelW: Math.min(width - padX * 2, 560)
    readonly property real clockH: Math.max(116, Math.min(height * 0.34, (maxPanelW - 14) / 2 / 0.94))
    readonly property real clockW: Math.round(clockH * 0.94)

    ColumnLayout {
        anchors.fill: parent
        anchors.topMargin: 54
        anchors.bottomMargin: 86
        anchors.leftMargin: alarmView.padX
        anchors.rightMargin: alarmView.padX
        spacing: 16

        // Compact live 24h flip clock at top of the Alarm tab.
        Row {
            Layout.alignment: Qt.AlignHCenter
            LayoutMirroring.enabled: false
            LayoutMirroring.childrenInherit: true
            spacing: Math.max(10, Math.round(alarmView.clockW * 0.075))

            FlipCard {
                width: alarmView.clockW
                height: alarmView.clockH
                text: backend.hours
                animate: alarmView.visible
                topLeftText: {
                    void backend.currentDate
                    void translator.language
                    return backend.formatShortDate(translator.language)
                }
                fontFamily: backend.clockFontFamily
                topColor: alarmView.cardTop
                bottomColor: alarmView.cardBottom
                creaseColor: alarmView.cardCrease
                borderColor: alarmView.cardBorder
                digitColor: alarmView.digitColor
                metaColor: alarmView.metaColor
                secondsColor: alarmView.secondsColor
                lightMode: !alarmView.darkMode
            }

            FlipCard {
                width: alarmView.clockW
                height: alarmView.clockH
                text: backend.minutes
                animate: alarmView.visible
                topRightText: {
                    void backend.currentDate
                    void translator.language
                    return backend.formatWeekday(translator.language)
                }
                bottomRightText: backend.seconds
                fontFamily: backend.clockFontFamily
                topColor: alarmView.cardTop
                bottomColor: alarmView.cardBottom
                creaseColor: alarmView.cardCrease
                borderColor: alarmView.cardBorder
                digitColor: alarmView.digitColor
                metaColor: alarmView.metaColor
                secondsColor: alarmView.secondsColor
                lightMode: !alarmView.darkMode
            }
        }

        // Snooze banner if an alarm is currently snoozed.
        Rectangle {
            visible: backend.snoozeActive
            Layout.alignment: Qt.AlignHCenter
            Layout.fillWidth: true
            Layout.maximumWidth: alarmView.maxPanelW
            height: 36
            radius: theme.radius
            color: alarmView.surfaceColor
            border.color: theme.accent
            border.width: 1

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12
                anchors.rightMargin: 8
                spacing: 8

                LineIcon { name: "bell"; width: 15; height: 15; color: theme.accent }
                Text {
                    text: qsTr("Snoozed until %1").arg(backend.snoozeTimeText)
                    color: alarmView.textColor
                    font.pixelSize: 12
                    font.weight: Font.Medium
                    Layout.fillWidth: true
                }
                Rectangle {
                    implicitWidth: cancelSnoozeTxt.implicitWidth + 14
                    height: 24
                    radius: Math.min(4, theme.radius)
                    color: cancelSnoozeHover.hovered ? (alarmView.darkMode ? "#2a2a32" : "#e2e5ef") : "transparent"
                    Text {
                        id: cancelSnoozeTxt
                        anchors.centerIn: parent
                        text: qsTr("Cancel")
                        color: theme.accent
                        font.pixelSize: 11
                        font.weight: Font.DemiBold
                    }
                    HoverHandler { id: cancelSnoozeHover }
                    MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: backend.cancelSnooze() }
                }
            }
        }

        // Header action row for Alarms list.
        RowLayout {
            Layout.alignment: Qt.AlignHCenter
            Layout.fillWidth: true
            Layout.maximumWidth: alarmView.maxPanelW
            spacing: 12

            Text {
                text: qsTr("Alarms")
                color: alarmView.textColor
                font.pixelSize: 15
                font.weight: Font.DemiBold
                Layout.fillWidth: true
            }

            Rectangle {
                implicitWidth: addRow.implicitWidth + 24
                height: 34
                radius: theme.radius
                color: addBtnHover.hovered ? Qt.lighter(theme.accent, 1.08) : theme.accent

                Row {
                    id: addRow
                    anchors.centerIn: parent
                    spacing: 6
                    LineIcon { name: "plus"; width: 15; height: 15; color: theme.accentForeground; anchors.verticalCenter: parent.verticalCenter }
                    Text {
                        text: qsTr("Add Alarm")
                        color: theme.accentForeground
                        font.pixelSize: 12
                        font.weight: Font.Bold
                        anchors.verticalCenter: parent.verticalCenter
                    }
                }

                HoverHandler { id: addBtnHover }
                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: alarmView.openComposer()
                }
            }
        }

        // Scrollable list of saved alarms (or clean empty hint).
        Item {
            Layout.alignment: Qt.AlignHCenter
            Layout.fillWidth: true
            Layout.maximumWidth: alarmView.maxPanelW
            Layout.fillHeight: true

            Text {
                visible: alarmList.count === 0
                anchors.centerIn: parent
                text: qsTr("No alarms yet")
                color: alarmView.metaColor
                font.pixelSize: 13
            }

            ListView {
                id: alarmList
                anchors.fill: parent
                clip: true
                spacing: 8
                model: backend.alarmModel

                delegate: Rectangle {
                    id: alarmRow
                    required property string alarmId
                    required property string timeText
                    required property string label
                    required property int daysMask
                    required property bool alarmEnabled

                    width: alarmList.width
                    height: 62
                    radius: theme.radius
                    color: alarmView.surfaceColor
                    border.color: alarmView.surfaceBorder
                    border.width: 1
                    opacity: alarmRow.alarmEnabled ? 1.0 : 0.58

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 16
                        anchors.rightMargin: 12
                        spacing: 12

                        Column {
                            Layout.fillWidth: true
                            spacing: 2

                            Row {
                                spacing: 10
                                Text {
                                    text: alarmRow.timeText
                                    color: alarmView.textColor
                                    font.family: backend.clockFontFamily
                                    font.pixelSize: 24
                                    font.weight: Font.Bold
                                    anchors.verticalCenter: parent.verticalCenter
                                }
                                Text {
                                    visible: alarmRow.label.length > 0
                                    text: alarmRow.label
                                    color: alarmView.textColor
                                    font.pixelSize: 13
                                    font.weight: Font.Medium
                                    elide: Text.ElideRight
                                    anchors.verticalCenter: parent.verticalCenter
                                }
                            }

                            Text {
                                text: {
                                    void translator.language
                                    return alarmView.formatDaysSummary(alarmRow.daysMask)
                                }
                                color: alarmView.metaColor
                                font.pixelSize: 11
                            }
                        }

                        // Clean minimalist toggle switch.
                        Rectangle {
                            width: 40
                            height: 22
                            radius: 11
                            color: alarmRow.alarmEnabled
                                ? theme.accent
                                : (alarmView.darkMode ? "#2c2c36" : "#d0d4de")

                            Rectangle {
                                width: 16
                                height: 16
                                radius: 8
                                y: 3
                                x: alarmRow.alarmEnabled ? 21 : 3
                                color: alarmRow.alarmEnabled ? theme.accentForeground : "#ffffff"
                                Behavior on x { NumberAnimation { duration: 140; easing.type: Easing.OutCubic } }
                            }

                            MouseArea {
                                anchors.fill: parent
                                cursorShape: Qt.PointingHandCursor
                                onClicked: backend.toggleAlarm(alarmRow.alarmId)
                            }
                        }

                        Rectangle {
                            width: 30
                            height: 30
                            radius: Math.min(4, theme.radius)
                            color: delHover.hovered ? (alarmView.darkMode ? "#2e2024" : "#fce7ea") : "transparent"

                            LineIcon {
                                anchors.centerIn: parent
                                name: "trash"
                                width: 16
                                height: 16
                                color: delHover.hovered ? "#ef4444" : alarmView.metaColor
                            }

                            HoverHandler { id: delHover }
                            MouseArea {
                                anchors.fill: parent
                                cursorShape: Qt.PointingHandCursor
                                onClicked: backend.deleteAlarm(alarmRow.alarmId)
                            }
                        }
                    }
                }
            }
        }
    }

    // Modal composer overlay to add a new 24h alarm.
    Rectangle {
        visible: alarmView.composerOpen
        anchors.fill: parent
        color: alarmView.darkMode ? "#cc000000" : "#99000000"
        z: 80

        MouseArea {
            anchors.fill: parent
            onClicked: alarmView.composerOpen = false
        }

        Rectangle {
            anchors.centerIn: parent
            width: Math.min(parent.width - 32, 380)
            height: composerCol.implicitHeight + 40
            radius: theme.radius
            color: alarmView.darkMode ? "#16161a" : "#ffffff"
            border.color: alarmView.surfaceBorder
            border.width: 1

            MouseArea { anchors.fill: parent }

            ColumnLayout {
                id: composerCol
                anchors.fill: parent
                anchors.margins: 20
                spacing: 14

                RowLayout {
                    Layout.fillWidth: true
                    Text {
                        text: qsTr("New Alarm")
                        color: alarmView.textColor
                        font.pixelSize: 16
                        font.weight: Font.DemiBold
                        Layout.fillWidth: true
                    }
                    Rectangle {
                        width: 26; height: 26
                        radius: Math.min(4, theme.radius)
                        color: closeCompHover.hovered ? (alarmView.darkMode ? "#2a2a32" : "#eceef4") : "transparent"
                        LineIcon { anchors.centerIn: parent; name: "close"; width: 15; height: 15; color: alarmView.metaColor }
                        HoverHandler { id: closeCompHover }
                        MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: alarmView.composerOpen = false }
                    }
                }

                // 24h Hour : Minute pickers.
                Row {
                    Layout.alignment: Qt.AlignHCenter
                    LayoutMirroring.enabled: false
                    spacing: 14

                    Column {
                        spacing: 6
                        Rectangle {
                            width: 64; height: 28
                            radius: Math.min(4, theme.radius)
                            color: hUpHover.hovered ? (alarmView.darkMode ? "#2a2a34" : "#e6e8f0") : alarmView.surfaceColor
                            border.color: alarmView.surfaceBorder
                            border.width: 1
                            Text { anchors.centerIn: parent; text: "+"; color: alarmView.textColor; font.pixelSize: 16 }
                            HoverHandler { id: hUpHover }
                            MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: alarmView.draftHour = (alarmView.draftHour + 1) % 24 }
                        }
                        Rectangle {
                            width: 64; height: 54
                            radius: theme.radius
                            color: alarmView.cardTop
                            border.color: alarmView.cardBorder
                            border.width: 1
                            Text {
                                anchors.centerIn: parent
                                text: alarmView.draftHour < 10 ? "0" + alarmView.draftHour : "" + alarmView.draftHour
                                color: alarmView.digitColor
                                font.family: backend.clockFontFamily
                                font.pixelSize: 36
                                font.weight: Font.Bold
                            }
                        }
                        Rectangle {
                            width: 64; height: 28
                            radius: Math.min(4, theme.radius)
                            color: hDnHover.hovered ? (alarmView.darkMode ? "#2a2a34" : "#e6e8f0") : alarmView.surfaceColor
                            border.color: alarmView.surfaceBorder
                            border.width: 1
                            Text { anchors.centerIn: parent; text: "−"; color: alarmView.textColor; font.pixelSize: 16 }
                            HoverHandler { id: hDnHover }
                            MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: alarmView.draftHour = (alarmView.draftHour + 23) % 24 }
                        }
                    }

                    Text {
                        text: ":"
                        color: alarmView.metaColor
                        font.pixelSize: 32
                        font.weight: Font.Bold
                        anchors.verticalCenter: parent.verticalCenter
                    }

                    Column {
                        spacing: 6
                        Rectangle {
                            width: 64; height: 28
                            radius: Math.min(4, theme.radius)
                            color: mUpHover.hovered ? (alarmView.darkMode ? "#2a2a34" : "#e6e8f0") : alarmView.surfaceColor
                            border.color: alarmView.surfaceBorder
                            border.width: 1
                            Text { anchors.centerIn: parent; text: "+"; color: alarmView.textColor; font.pixelSize: 16 }
                            HoverHandler { id: mUpHover }
                            MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: alarmView.draftMinute = (alarmView.draftMinute + 1) % 60 }
                        }
                        Rectangle {
                            width: 64; height: 54
                            radius: theme.radius
                            color: alarmView.cardTop
                            border.color: alarmView.cardBorder
                            border.width: 1
                            Text {
                                anchors.centerIn: parent
                                text: alarmView.draftMinute < 10 ? "0" + alarmView.draftMinute : "" + alarmView.draftMinute
                                color: alarmView.digitColor
                                font.family: backend.clockFontFamily
                                font.pixelSize: 36
                                font.weight: Font.Bold
                            }
                        }
                        Rectangle {
                            width: 64; height: 28
                            radius: Math.min(4, theme.radius)
                            color: mDnHover.hovered ? (alarmView.darkMode ? "#2a2a34" : "#e6e8f0") : alarmView.surfaceColor
                            border.color: alarmView.surfaceBorder
                            border.width: 1
                            Text { anchors.centerIn: parent; text: "−"; color: alarmView.textColor; font.pixelSize: 16 }
                            HoverHandler { id: mDnHover }
                            MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: alarmView.draftMinute = (alarmView.draftMinute + 59) % 60 }
                        }
                    }
                }

                TextField {
                    id: labelField
                    Layout.fillWidth: true
                    placeholderText: qsTr("Label (optional)")
                    Material.theme: alarmView.darkMode ? Material.Dark : Material.Light
                    Material.accent: theme.accent
                    Material.roundedScale: theme.radius
                }

                Column {
                    Layout.fillWidth: true
                    spacing: 8

                    Text {
                        text: qsTr("Repeat")
                        color: alarmView.metaColor
                        font.pixelSize: 12
                    }

                    Row {
                        anchors.horizontalCenter: parent.horizontalCenter
                        spacing: 6

                        Repeater {
                            model: 7
                            delegate: Rectangle {
                                property bool picked: (alarmView.draftDaysMask & (1 << index)) !== 0
                                width: 38
                                height: 32
                                radius: theme.radius
                                color: picked ? theme.accent : alarmView.surfaceColor
                                border.color: picked ? theme.accent : alarmView.surfaceBorder
                                border.width: 1

                                Text {
                                    anchors.centerIn: parent
                                    text: alarmView.dayInitials[index]
                                    color: picked ? theme.accentForeground : alarmView.textColor
                                    font.pixelSize: 11
                                    font.weight: picked ? Font.Bold : Font.Medium
                                }

                                MouseArea {
                                    anchors.fill: parent
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: alarmView.draftDaysMask ^= (1 << index)
                                }
                            }
                        }
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 10

                    Rectangle {
                        Layout.fillWidth: true
                        height: 38
                        radius: theme.radius
                        color: cancelHover.hovered ? (alarmView.darkMode ? "#282832" : "#e5e7ef") : alarmView.surfaceColor
                        border.color: alarmView.surfaceBorder
                        border.width: 1
                        Text { anchors.centerIn: parent; text: qsTr("Cancel"); color: alarmView.textColor; font.pixelSize: 13; font.weight: Font.Medium }
                        HoverHandler { id: cancelHover }
                        MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: alarmView.composerOpen = false }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        height: 38
                        radius: theme.radius
                        color: saveHover.hovered ? Qt.lighter(theme.accent, 1.08) : theme.accent
                        Text { anchors.centerIn: parent; text: qsTr("Save"); color: theme.accentForeground; font.pixelSize: 13; font.weight: Font.Bold }
                        HoverHandler { id: saveHover }
                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: {
                                backend.addAlarm(alarmView.draftHour, alarmView.draftMinute, labelField.text, alarmView.draftDaysMask)
                                alarmView.composerOpen = false
                            }
                        }
                    }
                }
            }
        }
    }
}
