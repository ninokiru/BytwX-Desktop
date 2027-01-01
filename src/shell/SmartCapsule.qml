import QtQuick as Q
import BytwX.Core
import BytwX.Primitives

// Smart Capsule (Phase 3) — compact pill in the panel showing live status.
// Tap → opens Home Center. Always fits in 36×36 px. No fake data.
Q.Item {
    id: root

    signal clicked()

    // implicit size so RowLayout/panel measure the pill correctly
    implicitWidth: 36
    implicitHeight: 36
    width: 36
    height: 36

    // Battery ring
    readonly property real batteryFrac: BxQuick.batteryStatus !== "NotPresent"
        ? BxQuick.batteryPercent / 100.0 : -1

    Q.Canvas {
        id: ring
        anchors.centerIn: parent
        width: 22; height: 22
        visible: root.batteryFrac >= 0
        onPaint: {
            var ctx = getContext("2d")
            ctx.clearRect(0, 0, width, height)
            // Track
            ctx.beginPath()
            ctx.arc(width/2, height/2, width/2 - 2, 0, 2*Math.PI)
            ctx.strokeStyle = Theme.border.toString()
            ctx.lineWidth = 2.5
            ctx.stroke()
            // Progress arc
            ctx.beginPath()
            ctx.arc(width/2, height/2, width/2 - 2,
                    -Math.PI/2, -Math.PI/2 + 2*Math.PI*root.batteryFrac)
            ctx.strokeStyle = root.batteryFrac < 0.15
                ? Theme.error.toString() : Theme.accent.toString()
            ctx.lineWidth = 2.5
            ctx.lineCap = "round"
            ctx.stroke()
        }
        Q.Component.onCompleted: requestPaint()
        onVisibleChanged: requestPaint()
        Q.Connections {
            target: BxQuick
            function onBatteryChanged() { ring.requestPaint() }
        }
    }

    // Network dot
    Q.Rectangle {
        anchors.right: parent.right
        anchors.top: parent.top
        width: 6; height: 6
        radius: 3
        color: BxQuick.wirelessEnabled ? Theme.accent : Theme.textDisabled
        visible: root.batteryFrac < 0 // show network only when no battery
    }

    Q.MouseArea {
        anchors.fill: parent
        cursorShape: Qt.PointingHandCursor
        onClicked: root.clicked()
    }
}
