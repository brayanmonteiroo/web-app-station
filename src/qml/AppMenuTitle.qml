// SPDX-License-Identifier: MIT
import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

/** Título da página + hambúrguer com cor do ThemeService (na toolbar, não overlay). */
Item {
    id: root
    property string text: ""

    Layout.fillWidth: true
    Layout.minimumWidth: 0
    Layout.maximumWidth: row.implicitWidth
    implicitWidth: Math.ceil(row.implicitWidth)
    implicitHeight: Math.ceil(row.implicitHeight)

    RowLayout {
        id: row
        anchors.fill: parent
        spacing: Kirigami.Units.smallSpacing

        Controls.ToolButton {
            id: menuBtn
            flat: true
            display: Controls.AbstractButton.IconOnly
            Layout.preferredWidth: Kirigami.Units.iconSizes.medium
                + Kirigami.Units.smallSpacing
            Layout.preferredHeight: Layout.preferredWidth
            icon.name: "application-menu-symbolic"
            icon.color: App.themeService.textColor
            icon.width: Kirigami.Units.iconSizes.smallMedium
            icon.height: Kirigami.Units.iconSizes.smallMedium
            Accessible.name: i18n("Menu")
            onClicked: {
                const win = applicationWindow()
                if (win && typeof win.openAppMenu === "function") {
                    win.openAppMenu(menuBtn)
                }
            }
        }

        Kirigami.Heading {
            Layout.fillWidth: true
            Layout.minimumWidth: 0
            text: root.text
            maximumLineCount: 1
            elide: Text.ElideRight
            textFormat: Text.PlainText
        }
    }
}
