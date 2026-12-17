// SPDX-License-Identifier: MIT
import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Layouts
import WebAppStation

Controls.Page {
    id: page
    property var appWindow: null
    property var stackView: null

    title: qsTranslate("WebAppStation", "Atalhos de teclado")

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

    Controls.ScrollView {
        anchors.fill: parent
        contentWidth: availableWidth

        GridLayout {
            anchors.horizontalCenter: parent.horizontalCenter
            y: 24
            columns: 2
            columnSpacing: 24
            rowSpacing: 10

            Controls.Label { text: "Ctrl+N"; font.bold: true }
            Controls.Label { text: qsTranslate("WebAppStation", "Adicionar") }

            Controls.Label { text: "Ctrl+E"; font.bold: true }
            Controls.Label { text: qsTranslate("WebAppStation", "Editar") }

            Controls.Label { text: "Ctrl+D"; font.bold: true }
            Controls.Label { text: qsTranslate("WebAppStation", "Remover") }

            Controls.Label { text: "Esc"; font.bold: true }
            Controls.Label { text: qsTranslate("WebAppStation", "Voltar") }

            Controls.Label { text: "Ctrl+K"; font.bold: true }
            Controls.Label { text: qsTranslate("WebAppStation", "Atalhos de teclado") }

            Controls.Label { text: "F1"; font.bold: true }
            Controls.Label { text: qsTranslate("WebAppStation", "Sobre") }

            Controls.Label { text: "Ctrl+Q / Ctrl+W"; font.bold: true }
            Controls.Label { text: qsTranslate("WebAppStation", "Sair") }
        }
    }
}
