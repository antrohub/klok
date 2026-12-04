import QtQuick

Item {
    id: card

    property string text: "00"
    property string topLeftText: ""
    property string topRightText: ""
    property string bottomRightText: ""
    property string fontFamily: "Nimbus Sans Narrow"
    property color topColor: "#141414"
    property color bottomColor: "#101010"
    property color creaseColor: "#000000"
    property color borderColor: "#232326"
    property color digitColor: "#e2e2e2"
    property color metaColor: "#787882"
    property color secondsColor: "#c8c8ce"
    property bool lightMode: false
    property bool animate: true

    readonly property real halfH: height / 2
    readonly property int cardRadius: Math.max(6, Math.round(Math.min(width, height) * 0.068))
    readonly property int creaseHeight: Math.max(1, Math.round(height * 0.011))
    // Slightly compact cap height leaves generous breathing room for in-card
    // date, weekday, and discreet seconds badges without ever overlapping.
    readonly property int digitPixelSize: Math.max(18, Math.round(height * 0.80))
    readonly property real digitVerticalOffset: -Math.round(height * 0.055)
    readonly property real digitLetterSpacing: Math.round(-digitPixelSize * 0.02)
    readonly property int metaPixelSize: Math.max(10, Math.min(26, Math.round(height * 0.070)))
    readonly property int secondsPixelSize: Math.max(11, Math.min(30, Math.round(height * 0.082)))
    readonly property int cornerPadX: Math.max(8, Math.round(width * 0.075))
    readonly property int cornerPadY: Math.max(6, Math.round(height * 0.055))

    property string displayedText: text
    property string previousText: text
    property bool flipping: false
    property real topAngle: 0
    property real bottomAngle: -90
    property bool initialized: false

    Component.onCompleted: {
        displayedText = text
        previousText = text
        initialized = true
    }

    onTextChanged: {
        if (!initialized) {
            displayedText = text
            previousText = text
            return
        }
        if (text === displayedText)
            return
        if (!animate) {
            flipAnim.stop()
            flipping = false
            previousText = text
            displayedText = text
            return
        }
        flipAnim.stop()
        previousText = displayedText
        displayedText = text
        topAngle = 0
        bottomAngle = -90
        flipping = true
        flipAnim.start()
    }

    SequentialAnimation {
        id: flipAnim
        NumberAnimation {
            target: card
            property: "topAngle"
            from: 0
            to: 90
            duration: 185
            easing.type: Easing.InCubic
        }
        NumberAnimation {
            target: card
            property: "bottomAngle"
            from: -90
            to: 0
            duration: 215
            easing.type: Easing.OutCubic
        }
        ScriptAction {
            script: {
                card.previousText = card.displayedText
                card.flipping = false
            }
        }
    }

    // Subtle elevation halo in light mode so pure white cards lift off the
    // soft gray backdrop cleanly without heavy shadows.
    Rectangle {
        visible: card.lightMode
        x: 0
        y: 3
        width: card.width
        height: card.height
        radius: card.cardRadius
        color: "#16000000"
    }

    Rectangle {
        anchors.fill: parent
        radius: card.cardRadius
        color: card.creaseColor
        border.color: card.borderColor
        border.width: 1
    }

    // Static upper half: always shows the target value revealed behind the flap.
    Item {
        id: staticTop
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        height: card.halfH
        clip: true

        Rectangle {
            width: card.width
            height: card.height
            radius: card.cardRadius
            color: card.topColor
            border.color: card.borderColor
            border.width: 1

            Text {
                x: 0
                y: card.digitVerticalOffset
                width: parent.width
                height: parent.height
                text: card.displayedText
                color: card.digitColor
                font.family: card.fontFamily
                font.pixelSize: card.digitPixelSize
                font.weight: Font.Bold
                font.letterSpacing: card.digitLetterSpacing
                font.hintingPreference: Font.PreferNoHinting
                renderType: Text.CurveRendering
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
            }
        }
    }

    // Static lower half: holds the previous value until the lower flap lands.
    Item {
        id: staticBottom
        anchors.left: parent.left
        anchors.right: parent.right
        y: card.halfH
        height: card.height - card.halfH
        clip: true

        Rectangle {
            y: -card.halfH
            width: card.width
            height: card.height
            radius: card.cardRadius
            color: card.bottomColor
            border.color: card.borderColor
            border.width: 1

            Text {
                x: 0
                y: card.digitVerticalOffset
                width: parent.width
                height: parent.height
                text: card.flipping ? card.previousText : card.displayedText
                color: card.digitColor
                font.family: card.fontFamily
                font.pixelSize: card.digitPixelSize
                font.weight: Font.Bold
                font.letterSpacing: card.digitLetterSpacing
                font.hintingPreference: Font.PreferNoHinting
                renderType: Text.CurveRendering
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
            }
        }
    }

    // Folding upper flap carrying the outgoing digit down toward the hinge.
    Item {
        id: topFlap
        visible: card.flipping && card.topAngle < 89.5
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        height: card.halfH
        clip: true
        z: 3

        transform: Rotation {
            origin.x: card.width / 2
            origin.y: card.halfH
            axis { x: 1; y: 0; z: 0 }
            angle: card.topAngle
        }

        Rectangle {
            width: card.width
            height: card.height
            radius: card.cardRadius
            color: card.topColor
            border.color: card.borderColor
            border.width: 1

            Text {
                x: 0
                y: card.digitVerticalOffset
                width: parent.width
                height: parent.height
                text: card.previousText
                color: card.digitColor
                font.family: card.fontFamily
                font.pixelSize: card.digitPixelSize
                font.weight: Font.Bold
                font.letterSpacing: card.digitLetterSpacing
                font.hintingPreference: Font.PreferNoHinting
                renderType: Text.CurveRendering
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
            }
        }

        Rectangle {
            width: card.width
            height: card.height
            radius: card.cardRadius
            color: "#000000"
            opacity: Math.min(card.lightMode ? 0.18 : 0.62,
                              (Math.abs(card.topAngle) / 90.0) * (card.lightMode ? 0.18 : 0.62))
        }
    }

    // Unfolding lower flap carrying the incoming digit down into place.
    Item {
        id: bottomFlap
        visible: card.flipping && card.bottomAngle > -89.5
        anchors.left: parent.left
        anchors.right: parent.right
        y: card.halfH
        height: card.height - card.halfH
        clip: true
        z: 4

        transform: Rotation {
            origin.x: card.width / 2
            origin.y: 0
            axis { x: 1; y: 0; z: 0 }
            angle: card.bottomAngle
        }

        Rectangle {
            y: -card.halfH
            width: card.width
            height: card.height
            radius: card.cardRadius
            color: card.bottomColor
            border.color: card.borderColor
            border.width: 1

            Text {
                x: 0
                y: card.digitVerticalOffset
                width: parent.width
                height: parent.height
                text: card.displayedText
                color: card.digitColor
                font.family: card.fontFamily
                font.pixelSize: card.digitPixelSize
                font.weight: Font.Bold
                font.letterSpacing: card.digitLetterSpacing
                font.hintingPreference: Font.PreferNoHinting
                renderType: Text.CurveRendering
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
            }
        }

        Rectangle {
            y: -card.halfH
            width: card.width
            height: card.height
            radius: card.cardRadius
            color: "#000000"
            opacity: Math.min(card.lightMode ? 0.14 : 0.48,
                              (Math.abs(card.bottomAngle) / 90.0) * (card.lightMode ? 0.14 : 0.48))
        }
    }

    // Center horizontal split line.
    Rectangle {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.leftMargin: 1
        anchors.rightMargin: 1
        y: Math.round(card.halfH - card.creaseHeight / 2)
        height: card.creaseHeight
        color: card.creaseColor
        z: 10
    }

    // Discreet in-card top-left date ("Dec 4" / "4 dez").
    Text {
        visible: card.topLeftText.length > 0
        text: card.topLeftText
        color: card.metaColor
        font.pixelSize: card.metaPixelSize
        font.weight: Font.Medium
        renderType: Text.CurveRendering
        anchors.left: parent.left
        anchors.leftMargin: card.cornerPadX
        anchors.top: parent.top
        anchors.topMargin: card.cornerPadY
        z: 12
    }

    // Discreet in-card top-right weekday ("Friday" / "Sexta-feira").
    Text {
        visible: card.topRightText.length > 0
        text: card.topRightText
        color: card.metaColor
        font.pixelSize: card.metaPixelSize
        font.weight: Font.Medium
        renderType: Text.CurveRendering
        anchors.right: parent.right
        anchors.rightMargin: card.cornerPadX
        anchors.top: parent.top
        anchors.topMargin: card.cornerPadY
        z: 12
    }

    // Discreet in-card bottom-right seconds ("40").
    Text {
        visible: card.bottomRightText.length > 0
        text: card.bottomRightText
        color: card.secondsColor
        font.pixelSize: card.secondsPixelSize
        font.weight: Font.Medium
        renderType: Text.CurveRendering
        anchors.right: parent.right
        anchors.rightMargin: card.cornerPadX
        anchors.bottom: parent.bottom
        anchors.bottomMargin: card.cornerPadY
        z: 12
    }
}
