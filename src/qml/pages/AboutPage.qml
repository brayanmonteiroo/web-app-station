// SPDX-License-Identifier: MIT
import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Layouts
import WebAppStation

Controls.Page {
    id: page
    property var appWindow: null
    property var stackView: null

    title: qsTranslate("WebAppStation", "Sobre")

    header: AppMenuTitle {
        text: page.title
        appWindow: page.appWindow

        Controls.ToolButton {
            text: qsTranslate("WebAppStation", "Voltar")
            icon.source: "qrc:/icons/ui/back.svg"
            icon.color: App.themeService.textColor
            onClicked: {
                if (page.stackView) {
                    page.stackView.pop()
                }
            }
        }
    }

    ColumnLayout {
        anchors.centerIn: parent
        width: Math.min(parent.width - 32, 460)
        spacing: 12

        Image {
            source: page.appWindow ? page.appWindow.iconUrl("org.kde.webappstation") : "image://theme/org.kde.webappstation"
            sourceSize.width: 96
            sourceSize.height: 96
            Layout.preferredWidth: 96
            Layout.preferredHeight: 96
            Layout.alignment: Qt.AlignHCenter
            fillMode: Image.PreserveAspectFit
        }

        Controls.Label {
            text: qsTranslate("WebAppStation", "Estação de Aplicativos Web")
            Layout.alignment: Qt.AlignHCenter
            font.pixelSize: 22
            font.bold: true
        }

        Controls.Label {
            text: qsTranslate("WebAppStation", "Execute sites como se fossem aplicativos")
            wrapMode: Text.WordWrap
            horizontalAlignment: Text.AlignHCenter
            Layout.fillWidth: true
        }

        Controls.Label {
            text: App.version
            horizontalAlignment: Text.AlignHCenter
            Layout.fillWidth: true
            opacity: 0.7
        }

        Controls.Label {
            text: "© 2026 Brayan Monteiro\nMIT License"
            wrapMode: Text.WordWrap
            horizontalAlignment: Text.AlignHCenter
            Layout.fillWidth: true
        }

        Controls.Label {
            text: "https://github.com/brayanmonteiroo/web-app-station"
            wrapMode: Text.WrapAnywhere
            horizontalAlignment: Text.AlignHCenter
            Layout.fillWidth: true
            color: App.themeService.highlightColor
        }
    }
}
