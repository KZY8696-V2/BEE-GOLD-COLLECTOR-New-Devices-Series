import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtMultimedia

ApplicationWindow {
    id: root
    width: 560
    height: 780
    visible: true
    title: "BEE GOLD COLLECTOR: NEW DEVICES SERIES (BGC NWDS)"
    color: "#11151C"

    MediaPlayer {
        id: startupPlayer
        source: game.playingVideo ? game.videoUrl : ""
        videoOutput: inlineVideoOut
        audioOutput: AudioOutput {}

        onSourceChanged: {
            if (game.playingVideo && source.toString().length > 0) {
                startupPlayer.play()
            } else {
                startupPlayer.stop()
            }
        }

        onMediaStatusChanged: {
            if (mediaStatus === MediaPlayer.EndOfMedia) {
                game.stopVideo()
            }
        }
    }

    // 1. Single-Window Startup / Media Layer (No separate window)
    Rectangle {
        id: videoLayer
        visible: game.playingVideo
        anchors.fill: parent
        color: "#0A0D12"
        z: 10

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 16
            spacing: 12

            Text {
                text: game.startupVideo ? "STARTUP.MP4" : "VIDEO PLAYER"
                color: "#F6C945"
                font.pixelSize: 18
                font.bold: true
            }

            VideoOutput {
                id: inlineVideoOut
                Layout.fillWidth: true
                Layout.fillHeight: true
                fillMode: VideoOutput.PreserveAspectFit
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 10

                Button {
                    text: startupPlayer.playbackState === MediaPlayer.PlayingState ? "Pause" : "Play"
                    Layout.fillWidth: true
                    implicitHeight: 50
                    onClicked: {
                        if (startupPlayer.playbackState === MediaPlayer.PlayingState) startupPlayer.pause()
                        else startupPlayer.play()
                    }
                }

                Button {
                    text: game.startupVideo ? "Skip" : "Back"
                    Layout.fillWidth: true
                    implicitHeight: 50
                    onClicked: {
                        startupPlayer.stop()
                        game.stopVideo()
                    }
                }
            }
        }
    }

    // 2. Main Menu & Active Game Layer (Same single window)
    ColumnLayout {
        visible: !game.playingVideo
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
            text: game.statusText + (game.touchDevice ? " [TOUCH]" : "")
            color: "#8B949E"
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
                    text: "Bee Gold Collector\nNew Devices Series"
                    color: "#FFFFFF"
                    font.pixelSize: 22
                    font.bold: true
                    horizontalAlignment: Text.AlignHCenter
                    Layout.alignment: Qt.AlignHCenter
                }

                Button {
                    text: "Start Game"
                    Layout.fillWidth: true
                    implicitHeight: 52
                    onClicked: game.startGame()
                }

                Button {
                    text: "Play STARTUP.MP4"
                    Layout.fillWidth: true
                    implicitHeight: 48
                    onClicked: game.playVideoFile("", false)
                }

                Button {
                    text: "Quit Game"
                    Layout.fillWidth: true
                    implicitHeight: 48
                    onClicked: Qt.quit()
                }
            }
        }

        // Active Arena View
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
                        implicitHeight: 48
                        onClicked: game.pauseGame()
                    }

                    Button {
                        text: "Screenshot"
                        Layout.fillWidth: true
                        implicitHeight: 48
                        onClicked: game.takeScreenshot()
                    }
                }

                GridLayout {
                    Layout.fillWidth: true
                    columns: 3
                    columnSpacing: 8
                    rowSpacing: 8

                    Item { Layout.fillWidth: true; implicitHeight: 52 }
                    Button {
                        text: "UP"
                        Layout.fillWidth: true
                        implicitHeight: 52
                        onClicked: game.moveDir(0, -1)
                    }
                    Item { Layout.fillWidth: true; implicitHeight: 52 }

                    Button {
                        text: "LEFT"
                        Layout.fillWidth: true
                        implicitHeight: 52
                        onClicked: game.moveDir(-1, 0)
                    }
                    Button {
                        text: "DOWN"
                        Layout.fillWidth: true
                        implicitHeight: 52
                        onClicked: game.moveDir(0, 1)
                    }
                    Button {
                        text: "RIGHT"
                        Layout.fillWidth: true
                        implicitHeight: 52
                        onClicked: game.moveDir(1, 0)
                    }
                }
            }
        }
    }

    // 3. Pause Overlay (Same single window)
    Rectangle {
        visible: game.paused && !game.playingVideo
        anchors.fill: parent
        color: "#CC000000"
        z: 20

        Rectangle {
            anchors.centerIn: parent
            width: Math.min(parent.width - 48, 340)
            height: 250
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
                    implicitHeight: 46
                    onClicked: game.resumeGame()
                }

                Button {
                    text: "Main Menu"
                    Layout.fillWidth: true
                    implicitHeight: 46
                    onClicked: game.returnToMainMenu()
                }

                Button {
                    text: "Quit Game"
                    Layout.fillWidth: true
                    implicitHeight: 46
                    onClicked: Qt.quit()
                }
            }
        }
    }
}
