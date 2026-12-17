// SPDX-License-Identifier: MIT
import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Layouts

/** Barra superior padrão (Qt Quick Controls 2 puro): menu + título + ações à direita. */
Controls.ToolBar {
    id: root
    property string text: ""
    property var appWindow: null
    default property alias actionsContent: actionsRow.data

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 6
        anchors.rightMargin: 6
        spacing: 6

        Controls.ToolButton {
            id: menuBtn
            display: Controls.AbstractButton.IconOnly
            icon.name: "application-menu-symbolic"
            icon.color: App.themeService.textColor
            Accessible.name: qsTranslate("WebAppStation", "Menu")
            Controls.ToolTip.visible: hovered
            Controls.ToolTip.text: qsTranslate("WebAppStation", "Menu")
            onClicked: {
                if (root.appWindow && typeof root.appWindow.openAppMenu === "function") {
                    root.appWindow.openAppMenu(menuBtn)
                }
            }
        }

        Controls.Label {
            Layout.fillWidth: true
            Layout.minimumWidth: 0
            text: root.text
            font.pixelSize: 16
            font.bold: true
            maximumLineCount: 1
            elide: Text.ElideRight
            textFormat: Text.PlainText
        }

        RowLayout {
            id: actionsRow
            spacing: 4
        }
    }
}
