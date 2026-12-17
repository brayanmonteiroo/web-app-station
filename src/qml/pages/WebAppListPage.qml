// SPDX-License-Identifier: MIT
import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Layouts
import WebAppStation

Controls.Page {
    id: page
    property var appWindow: null
    property var stackView: null

    title: qsTranslate("WebAppStation", "Aplicativos Web")

    function openAddPage() {
        if (!App.hasBrowsers || !stackView) {
            return
        }
        stackView.push(Qt.createComponent("WebAppStation", "WebAppEditorPage"), {
            appWindow: page.appWindow,
            stackView: page.stackView,
            editMode: false,
            editIndex: -1
        })
    }

    function openEditPage() {
        if (list.currentIndex < 0 || !stackView) {
            return
        }
        stackView.push(Qt.createComponent("WebAppStation", "WebAppEditorPage"), {
            appWindow: page.appWindow,
            stackView: page.stackView,
            editMode: true,
            editIndex: list.currentIndex
        })
    }

    header: AppMenuTitle {
        text: page.title
        appWindow: page.appWindow

        Controls.ToolButton {
            text: qsTranslate("WebAppStation", "Atualizações")
            icon.source: "qrc:/icons/ui/update.svg"
            icon.color: App.themeService.neutralColor
            visible: App.updateService.appImage && !App.updateService.updatesDisabled()
            enabled: !App.updateService.busy
            onClicked: App.updateService.checkAndApply(true)
        }
        Controls.ToolButton {
            text: qsTranslate("WebAppStation", "Adicionar")
            icon.source: "qrc:/icons/ui/add.svg"
            icon.color: App.themeService.positiveColor
            enabled: App.hasBrowsers
            Controls.ToolTip.visible: hovered
            Controls.ToolTip.text: App.hasBrowsers
                ? qsTranslate("WebAppStation", "Adicionar um novo aplicativo web")
                : qsTranslate("WebAppStation", "Nenhum navegador suportado foi detectado.")
            onClicked: page.openAddPage()
        }
        Controls.ToolButton {
            text: qsTranslate("WebAppStation", "Editar")
            icon.source: "qrc:/icons/ui/edit.svg"
            icon.color: App.themeService.textColor
            enabled: list.currentIndex >= 0
            onClicked: page.openEditPage()
        }
        Controls.ToolButton {
            text: qsTranslate("WebAppStation", "Remover")
            icon.source: "qrc:/icons/ui/delete.svg"
            icon.color: App.themeService.negativeColor
            enabled: list.currentIndex >= 0
            onClicked: deleteDialog.open()
        }
        Controls.ToolButton {
            text: qsTranslate("WebAppStation", "Abrir")
            icon.source: "qrc:/icons/ui/open.svg"
            icon.color: App.themeService.highlightColor
            enabled: list.currentIndex >= 0
            onClicked: App.launchWebApp(list.currentIndex)
        }
    }

    Shortcut {
        sequence: "Ctrl+N"
        enabled: page.Controls.StackView.status === Controls.StackView.Active && App.hasBrowsers
        onActivated: page.openAddPage()
    }
    Shortcut {
        sequence: "Ctrl+E"
        enabled: page.Controls.StackView.status === Controls.StackView.Active && list.currentIndex >= 0
        onActivated: page.openEditPage()
    }
    Shortcut {
        sequence: "Ctrl+D"
        enabled: page.Controls.StackView.status === Controls.StackView.Active && list.currentIndex >= 0
        onActivated: deleteDialog.open()
    }

    ListView {
        id: list
        anchors.fill: parent
        model: App.webApps
        currentIndex: count > 0 ? 0 : -1
        clip: true
        visible: count > 0

        Controls.ScrollBar.vertical: Controls.ScrollBar {}

        delegate: Controls.ItemDelegate {
            width: ListView.view.width
            highlighted: ListView.isCurrentItem
            onClicked: list.currentIndex = index
            onDoubleClicked: App.launchWebApp(index)

            contentItem: RowLayout {
                spacing: 12

                Image {
                    source: page.appWindow ? page.appWindow.iconUrl(model.icon) : ""
                    sourceSize.width: 32
                    sourceSize.height: 32
                    Layout.preferredWidth: 32
                    Layout.preferredHeight: 32
                    fillMode: Image.PreserveAspectFit
                    asynchronous: true
                    cache: false
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 2
                    Controls.Label {
                        text: model.name
                        elide: Text.ElideRight
                        Layout.fillWidth: true
                    }
                    Controls.Label {
                        text: model.browser
                        opacity: 0.7
                        font.pixelSize: 12
                        elide: Text.ElideRight
                        Layout.fillWidth: true
                    }
                }
            }
        }
    }

    ColumnLayout {
        anchors.centerIn: parent
        width: Math.min(parent.width - 48, 420)
        spacing: 12
        visible: list.count === 0

        Controls.Label {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            font.pixelSize: 18
            font.bold: true
            text: qsTranslate("WebAppStation", "Nenhum aplicativo web ainda")
        }
        Controls.Label {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
            opacity: 0.75
            text: App.hasBrowsers
                ? qsTranslate("WebAppStation", "Execute sites como se fossem aplicativos")
                : qsTranslate("WebAppStation", "Nenhum navegador suportado foi detectado.")
        }
        Controls.Button {
            Layout.alignment: Qt.AlignHCenter
            text: qsTranslate("WebAppStation", "Adicionar")
            icon.source: "qrc:/icons/ui/add.svg"
            icon.color: App.themeService.positiveColor
            enabled: App.hasBrowsers
            onClicked: page.openAddPage()
        }
    }

    Controls.Dialog {
        id: deleteDialog
        title: list.currentIndex >= 0
            ? qsTranslate("WebAppStation", "Excluir '%1'").arg(App.webAppAt(list.currentIndex).name)
            : qsTranslate("WebAppStation", "Remover")
        modal: true
        width: 400
        anchors.centerIn: parent
        standardButtons: Controls.Dialog.Cancel | Controls.Dialog.Yes
        contentItem: ColumnLayout {
            spacing: 8
            Controls.Label {
                text: list.currentIndex >= 0
                    ? qsTranslate("WebAppStation", "Tem certeza de que deseja excluir '%1'?").arg(App.webAppAt(list.currentIndex).name)
                    : ""
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }
            Controls.Label {
                text: qsTranslate("WebAppStation", "Este aplicativo web será perdido permanentemente.")
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
                opacity: 0.8
            }
        }
        onAccepted: {
            App.deleteWebApp(list.currentIndex)
            list.currentIndex = list.count > 0 ? 0 : -1
        }
    }

    Keys.onEscapePressed: App.refresh()
}
