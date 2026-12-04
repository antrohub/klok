import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

Rectangle {
    id: overlay

    property bool darkMode: true
    signal closed()

    anchors.fill: parent
    color: darkMode ? "#cc000000" : "#99000000"
    z: 100

    Material.theme: darkMode ? Material.Dark : Material.Light
    Material.accent: theme.accent
    Material.roundedScale: theme.radius

    MouseArea {
        anchors.fill: parent
        onClicked: overlay.closed()
    }

    Rectangle {
        id: panel
        anchors.centerIn: parent
        width: Math.min(parent.width - 32, Math.max(360, contentCol.implicitWidth + 48))
        height: Math.min(parent.height - 32, contentCol.implicitHeight + 44)
        radius: theme.radius
        color: overlay.darkMode ? "#16161a" : "#ffffff"
        border.color: overlay.darkMode ? "#2c2c34" : "#d8dbe3"
        border.width: 1

        MouseArea {
            anchors.fill: parent
        }

        ColumnLayout {
            id: contentCol
            anchors.fill: parent
            anchors.margins: 22
            spacing: 14

            RowLayout {
                Layout.fillWidth: true

                Text {
                    text: qsTr("Keyboard Shortcuts")
                    color: overlay.darkMode ? "#f4f4f5" : "#111114"
                    font.pixelSize: 17
                    font.weight: Font.DemiBold
                    Layout.fillWidth: true
                }

                Rectangle {
                    width: 26
                    height: 26
                    radius: Math.min(4, theme.radius)
                    color: closeHover.hovered
                        ? (overlay.darkMode ? "#2a2a32" : "#eceef4")
                        : "transparent"

                    LineIcon {
                        anchors.centerIn: parent
                        name: "close"
                        width: 15
                        height: 15
                        color: overlay.darkMode ? "#a1a1aa" : "#52525b"
                    }

                    HoverHandler { id: closeHover }
                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: overlay.closed()
                    }
                }
            }

            Rectangle {
                Layout.fillWidth: true
                height: 1
                color: overlay.darkMode ? "#27272f" : "#e5e7ef"
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 8

                Repeater {
                    model: [
                        { key: "1 / 2 / 3", label: qsTr("Switch Clock, Timer, Alarm") },
                        { key: "Space",     label: qsTr("Start/pause timer or fullscreen") },
                        { key: "F / F11",   label: qsTr("Toggle fullscreen") },
                        { key: "T",         label: qsTr("Switch light / dark theme") },
                        { key: "L",         label: qsTr("Switch PT-BR / EN-US language") },
                        { key: "+ / - / 0", label: qsTr("Adjust or reset display size") },
                        { key: "?",         label: qsTr("Show or hide shortcuts") },
                        { key: "Q",         label: qsTr("Quit") }
                    ]

                    delegate: RowLayout {
                        Layout.fillWidth: true
                        spacing: 16

                        Text {
                            text: modelData.label
                            color: overlay.darkMode ? "#d4d4d8" : "#27272a"
                            font.pixelSize: 13
                            elide: Text.ElideRight
                            Layout.fillWidth: true
                        }

                        Rectangle {
                            implicitWidth: keyLabel.implicitWidth + 16
                            implicitHeight: 24
                            radius: Math.min(4, theme.radius)
                            color: overlay.darkMode ? "#22222a" : "#f3f4f8"
                            border.color: theme.accent
                            border.width: 1

                            Text {
                                id: keyLabel
                                anchors.centerIn: parent
                                text: modelData.key
                                color: overlay.darkMode ? "#f4f4f5" : "#111114"
                                font.pixelSize: 12
                                font.weight: Font.Medium
                                font.family: "monospace"
                            }
                        }
                    }
                }
            }
        }
    }
}
