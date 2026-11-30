import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    width: 560
    height: 780
    visible: true
    title: game.gameTitle
    color: "#11151C"

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 12

        RowLayout {
            Layout.fillWidth: true
            Text {
                text: "BGC NWDS"
                color: "#F6C945"
                font.pixelSize: 22
                font.bold: true
            }
            Item { Layout.fillWidth: true }
            Text {
                text: "Score: " + game.score + " | Best: " + game.bestScore
                color: "#E6EDF3"
                font.pixelSize: 15
            }
        }

        Text {
            text: game.statusText + (game.touchDevice ? " [TOUCH CONTROLS ACTIVE]" : "")
            color: game.touchDevice ? "#58A6FF" : "#8B949E"
            font.pixelSize: 13
        }

        // Main Menu View
        Rectangle {
            visible: game.inMenu
            Layout.fillWidth: true
            Layout.fillHeight: true
            radius: 12
            color: "#1B2230"
            border.color: "#30363D"

            ColumnLayout {
                anchors.centerIn: parent
                spacing: 14
                width: Math.min(parent.width - 40, 340)

                Text {
                    text: game.gameTitle
                    color: "#FFFFFF"
                    font.pixelSize: 20
                    font.bold: true
                    wrapMode: Text.WordWrap
                    horizontalAlignment: Text.AlignHCenter
                    Layout.fillWidth: true
                }

                Button {
                    text: "Start Game"
                    Layout.fillWidth: true
                    implicitHeight: 54
                    onClicked: game.startGame()
                }

                Button {
                    text: "Save Replay"
                    Layout.fillWidth: true
                    implicitHeight: 48
                    onClicked: game.saveReplayNow()
                }

                Button {
                    text: "Quit Game"
                    Layout.fillWidth: true
                    implicitHeight: 48
                    onClicked: Qt.quit()
                }
            }
        }

        // Active Game View
        Rectangle {
            visible: !game.inMenu
            Layout.fillWidth: true
            Layout.fillHeight: true
            radius: 12
            color: "#161B22"
            border.color: "#30363D"

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 12
                spacing: 10

                Rectangle {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    radius: 8
                    color: "#0D1117"

                    Text {
                        anchors.centerIn: parent
                        text: game.boardText
                        color: "#F6C945"
                        font.family: "Monospace"
                        font.pixelSize: 18
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 10

                    Button {
                        text: "Pause"
                        Layout.fillWidth: true
                        implicitHeight: 50
                        onClicked: game.pauseGame()
                    }

                    Button {
                        text: "Screenshot"
                        Layout.fillWidth: true
                        implicitHeight: 50
                        onClicked: game.takeScreenshot()
                    }
                }

                // Touch & Directional Controls
                GridLayout {
                    Layout.fillWidth: true
                    columns: 3
                    columnSpacing: 8
                    rowSpacing: 8

                    Item { Layout.fillWidth: true; implicitHeight: game.touchDevice ? 60 : 50 }
                    Button {
                        text: game.touchDevice ? "TOUCH UP" : "UP"
                        Layout.fillWidth: true
                        implicitHeight: game.touchDevice ? 60 : 50
                        onClicked: game.moveDir(0, -1)
                    }
                    Item { Layout.fillWidth: true; implicitHeight: game.touchDevice ? 60 : 50 }

                    Button {
                        text: game.touchDevice ? "TOUCH LEFT" : "LEFT"
                        Layout.fillWidth: true
                        implicitHeight: game.touchDevice ? 60 : 50
                        onClicked: game.moveDir(-1, 0)
                    }
                    Button {
                        text: game.touchDevice ? "TOUCH DOWN" : "DOWN"
                        Layout.fillWidth: true
                        implicitHeight: game.touchDevice ? 60 : 50
                        onClicked: game.moveDir(0, 1)
                    }
                    Button {
                        text: game.touchDevice ? "TOUCH RIGHT" : "RIGHT"
                        Layout.fillWidth: true
                        implicitHeight: game.touchDevice ? 60 : 50
                        onClicked: game.moveDir(1, 0)
                    }
                }
            }
        }
    }

    // Pause Overlay: Resume / Main Menu / Quit Game
    Rectangle {
        visible: game.paused
        anchors.fill: parent
        color: "#CC000000"

        Rectangle {
            anchors.centerIn: parent
            width: Math.min(parent.width - 48, 340)
            height: 260
            radius: 12
            color: "#1F2633"
            border.color: "#F6C945"

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 20
                spacing: 12

                Text {
                    text: "Game Paused"
                    color: "#FFFFFF"
                    font.pixelSize: 20
                    font.bold: true
                    Layout.alignment: Qt.AlignHCenter
                }

                Button {
                    text: "Resume"
                    Layout.fillWidth: true
                    implicitHeight: 48
                    onClicked: game.resumeGame()
                }

                Button {
                    text: "Main Menu"
                    Layout.fillWidth: true
                    implicitHeight: 48
                    onClicked: game.returnToMainMenu()
                }

                Button {
                    text: "Quit Game"
                    Layout.fillWidth: true
                    implicitHeight: 48
                    onClicked: Qt.quit()
                }
            }
        }
    }
}
