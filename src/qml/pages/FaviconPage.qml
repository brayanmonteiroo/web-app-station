// SPDX-License-Identifier: MIT
import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Layouts
import WebAppStation

Controls.Page {
    id: page
    property var appWindow: null
    property var stackView: null
    property var icons: []

    title: qsTranslate("WebAppStation", "Escolher um ícone")

    Connections {
        target: App.faviconService
        function onIconsFound(found) {
            page.icons = found
        }
    }

    header: AppMenuTitle {
        text: page.title
        appWindow: page.appWindow

        Controls.ToolButton {
            text: qsTranslate("WebAppStation", "Cancelar")
            icon.source: "qrc:/icons/ui/cancel.svg"
            icon.color: App.themeService.textColor
            onClicked: {
                if (page.stackView) {
                    page.stackView.pop()
                }
            }
        }
    }

    Controls.BusyIndicator {
        anchors.centerIn: parent
        running: App.faviconService.busy
        visible: running
    }

    Controls.Label {
        anchors.centerIn: parent
        visible: !App.faviconService.busy && icons.length === 0
        font.pixelSize: 16
        opacity: 0.75
        text: qsTranslate("WebAppStation", "Nenhum ícone encontrado")
    }

    Controls.ScrollView {
        id: scrollView
        anchors.fill: parent
        contentWidth: availableWidth
        visible: !App.faviconService.busy && icons.length > 0
        clip: true

        Flow {
            x: 16
            y: 16
            width: scrollView.availableWidth - 32
            spacing: 12

            Repeater {
                model: icons
                delegate: Controls.Button {
                    padding: 10
                    contentItem: ColumnLayout {
                        spacing: 6
                        Image {
                            source: {
                                const s = String(modelData.path)
                                return s.startsWith("file:") ? s : ("file://" + s)
                            }
                            sourceSize.width: 64
                            sourceSize.height: 64
                            Layout.preferredWidth: 64
                            Layout.preferredHeight: 64
                            Layout.alignment: Qt.AlignHCenter
                            fillMode: Image.PreserveAspectFit
                            asynchronous: true
                            cache: false
                        }
                        Controls.Label {
                            text: modelData.width + "x" + modelData.height
                            Layout.alignment: Qt.AlignHCenter
                            font.pixelSize: 12
                        }
                    }
                    onClicked: {
                        App.faviconService.selectIcon(modelData.path)
                        if (page.stackView) {
                            page.stackView.pop()
                        }
                    }
                }
            }
        }
    }
}
