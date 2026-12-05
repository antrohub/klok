import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

Rectangle {
    id: alertOverlay

    property bool darkMode: true

    anchors.fill: parent
    color: darkMode ? "#e6000000" : "#cc000000"
    z: 120

    Material.theme: darkMode ? Material.Dark : Material.Light
    Material.accent: theme.accent
    Material.roundedScale: theme.radius

    // Absorb pointer events so clicks outside the alert card cannot reach the underlying page.
    MouseArea {
        anchors.fill: parent
        hoverEnabled: true
    }

    Rectangle {
        anchors.centerIn: parent
        width: Math.min(parent.width - 32, 380)
        height: alertCol.implicitHeight + 48
        radius: theme.radius
        color: alertOverlay.darkMode ? "#16161a" : "#ffffff"
        border.color: theme.accent
        border.width: 2

        ColumnLayout {
            id: alertCol
            anchors.fill: parent
            anchors.margins: 24
            spacing: 16

            // Gently pulsing bell icon.
            Item {
                Layout.alignment: Qt.AlignHCenter
                width: 48
                height: 48

                Rectangle {
                    anchors.centerIn: parent
                    width: 48
                    height: 48
                    radius: 24
                    color: theme.accent
                    opacity: 0.16

                    SequentialAnimation on scale {
                        running: alertOverlay.visible
                        loops: Animation.Infinite
                        NumberAnimation { from: 0.92; to: 1.18; duration: 750; easing.type: Easing.InOutSine }
                        NumberAnimation { from: 1.18; to: 0.92; duration: 750; easing.type: Easing.InOutSine }
                    }
                }

                LineIcon {
                    anchors.centerIn: parent
                    name: "bell"
                    width: 26
                    height: 26
                    color: theme.accent
                }
            }

            Text {
                Layout.alignment: Qt.AlignHCenter
                text: backend.alertTimeText
                color: alertOverlay.darkMode ? "#f4f4f5" : "#111114"
                font.family: backend.clockFontFamily
                font.pixelSize: 54
                font.weight: Font.Bold
            }

            Text {
                Layout.alignment: Qt.AlignHCenter
                text: backend.alertKind === "timer"
                    ? qsTr("Timer finished")
                    : (backend.alertLabel.length > 0 ? backend.alertLabel : qsTr("Alarm"))
                color: alertOverlay.darkMode ? "#a1a1aa" : "#52525b"
                font.pixelSize: 15
                font.weight: Font.Medium
            }

            RowLayout {
                Layout.fillWidth: true
                Layout.topMargin: 6
                spacing: 10

                Rectangle {
                    visible: backend.alertKind === "alarm"
                    Layout.fillWidth: true
                    height: 42
                    radius: theme.radius
                    color: snoozeHover.hovered
                        ? (alertOverlay.darkMode ? "#2a2a34" : "#e5e7ef")
                        : (alertOverlay.darkMode ? "#202028" : "#f1f3f8")
                    border.color: alertOverlay.darkMode ? "#32323e" : "#d4d7e0"
                    border.width: 1

                    Text {
                        anchors.centerIn: parent
                        text: qsTr("Snooze 5 min")
                        color: alertOverlay.darkMode ? "#f4f4f5" : "#111114"
                        font.pixelSize: 13
                        font.weight: Font.DemiBold
                    }

                    HoverHandler { id: snoozeHover }
                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: backend.snoozeAlert(5)
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    height: 42
                    radius: theme.radius
                    color: stopHover.hovered ? Qt.lighter(theme.accent, 1.08) : theme.accent

                    Text {
                        anchors.centerIn: parent
                        text: qsTr("Stop")
                        color: theme.accentForeground
                        font.pixelSize: 13
                        font.weight: Font.Bold
                    }

                    HoverHandler { id: stopHover }
                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: backend.dismissAlert()
                    }
                }
            }
        }
    }
}
