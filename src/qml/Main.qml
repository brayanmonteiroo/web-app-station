// SPDX-License-Identifier: MIT
import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Layouts
import WebAppStation

Controls.ApplicationWindow {
    id: root
    visible: false
    title: qsTranslate("WebAppStation", "Aplicativos Web")
    minimumWidth: 500
    minimumHeight: 420
    width: 820
    height: 600

    palette.window: App.themeService.windowColor
    palette.windowText: App.themeService.textColor
    palette.base: App.themeService.baseColor
    palette.alternateBase: App.themeService.buttonColor
    palette.text: App.themeService.textColor
    palette.button: App.themeService.buttonColor
    palette.buttonText: App.themeService.textColor
    palette.highlight: App.themeService.highlightColor
    palette.highlightedText: App.themeService.highlightedTextColor
    palette.placeholderText: App.themeService.disabledTextColor
    palette.link: App.themeService.highlightColor

    color: App.themeService.windowColor

    function iconUrl(icon) {
        const s = String(icon || "org.kde.webappstation")
        if (s.indexOf("/") >= 0) {
            return s.startsWith("file:") ? s : ("file://" + s)
        }
        return "image://theme/" + s
    }

    function openAppMenu(anchor) {
        if (anchor) {
            appMenu.popup(anchor, 0, anchor.height)
        } else {
            appMenu.popup()
        }
    }

    function showPassiveNotification(message) {
        toastLabel.text = message
        toastBanner.visible = true
        toastTimer.restart()
    }

    Controls.StackView {
        id: pageStack
        anchors.fill: parent
        initialItem: WebAppListPage {
            appWindow: root
            stackView: pageStack
        }
    }

    Rectangle {
        id: toastBanner
        visible: false
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 16
        width: Math.min(parent.width - 32, toastLabel.implicitWidth + 32)
        height: toastLabel.implicitHeight + 18
        radius: 6
        color: App.themeService.buttonColor
        border.color: App.themeService.highlightColor
        border.width: 1
        z: 100

        Controls.Label {
            id: toastLabel
            anchors.centerIn: parent
            width: Math.min(implicitWidth, toastBanner.width - 24)
            wrapMode: Text.WordWrap
            horizontalAlignment: Text.AlignHCenter
            color: App.themeService.textColor
        }

        Timer {
            id: toastTimer
            interval: 4000
            onTriggered: toastBanner.visible = false
        }
    }

    Controls.Menu {
        id: appMenu

        Controls.Menu {
            title: qsTranslate("WebAppStation", "Idioma")
            Controls.MenuItem {
                text: qsTranslate("WebAppStation", "Português")
                checkable: true
                checked: App.localeService.language === "pt_BR"
                onTriggered: {
                    App.localeService.setLanguage("pt_BR")
                    languageRestartDialog.open()
                }
            }
            Controls.MenuItem {
                text: qsTranslate("WebAppStation", "English")
                checkable: true
                checked: App.localeService.language === "en"
                onTriggered: {
                    App.localeService.setLanguage("en")
                    languageRestartDialog.open()
                }
            }
            Controls.MenuItem {
                text: qsTranslate("WebAppStation", "Sistema")
                checkable: true
                checked: App.localeService.language === "system"
                onTriggered: {
                    App.localeService.setLanguage("system")
                    languageRestartDialog.open()
                }
            }
        }
        Controls.Menu {
            title: qsTranslate("WebAppStation", "Aparência")
            Controls.MenuItem {
                text: qsTranslate("WebAppStation", "Sistema")
                checkable: true
                checked: App.themeService.appearance === "system"
                onTriggered: App.themeService.setAppearance("system")
            }
            Controls.MenuItem {
                text: qsTranslate("WebAppStation", "Claro")
                checkable: true
                checked: App.themeService.appearance === "light"
                onTriggered: App.themeService.setAppearance("light")
            }
            Controls.MenuItem {
                text: qsTranslate("WebAppStation", "Escuro")
                checkable: true
                checked: App.themeService.appearance === "dark"
                onTriggered: App.themeService.setAppearance("dark")
            }
        }
        Controls.MenuItem {
            text: qsTranslate("WebAppStation", "Atalhos de teclado")
            icon.source: "qrc:/icons/ui/shortcuts.svg"
            icon.color: App.themeService.textColor
            onTriggered: pageStack.push(Qt.createComponent("WebAppStation", "ShortcutsPage"), {
                appWindow: root,
                stackView: pageStack
            })
        }
        Controls.MenuItem {
            text: qsTranslate("WebAppStation", "Sobre")
            icon.source: "qrc:/icons/ui/about.svg"
            icon.color: App.themeService.textColor
            onTriggered: pageStack.push(Qt.createComponent("WebAppStation", "AboutPage"), {
                appWindow: root,
                stackView: pageStack
            })
        }
        Controls.MenuSeparator {}
        Controls.MenuItem {
            text: qsTranslate("WebAppStation", "Sair")
            icon.source: "qrc:/icons/ui/exit.svg"
            icon.color: App.themeService.textColor
            onTriggered: Qt.quit()
        }
    }

    Shortcut {
        sequences: [StandardKey.Quit, "Ctrl+Q", "Ctrl+W"]
        onActivated: Qt.quit()
    }
    Shortcut {
        sequence: "Ctrl+K"
        onActivated: pageStack.push(Qt.createComponent("WebAppStation", "ShortcutsPage"), {
            appWindow: root,
            stackView: pageStack
        })
    }
    Shortcut {
        sequence: "F1"
        onActivated: pageStack.push(Qt.createComponent("WebAppStation", "AboutPage"), {
            appWindow: root,
            stackView: pageStack
        })
    }

    Connections {
        target: App.updateService
        function onUpdateMessage(message) {
            root.showPassiveNotification(message)
        }
        function onUpToDate() {
            root.showPassiveNotification(qsTranslate("WebAppStation", "Já está na versão mais recente."))
        }
        function onUpdateFailed(error) {
            root.showPassiveNotification(error)
        }
        function onUpdateApplied(path) {
            restartDialog.appImagePath = path
            restartDialog.open()
        }
    }

    Connections {
        target: App.localeService
        function onRestartFailed(error) {
            root.showPassiveNotification(error)
        }
    }

    Component.onCompleted: {
        if (!App.updateService.appImage || App.updateService.updatesDisabled()) {
            return
        }
        const pref = App.updateService.autoUpdatePref
        if (pref === "notasked") {
            consentDialog.open()
        } else if (pref === "enabled") {
            autoUpdateTimer.start()
        }
    }

    Timer {
        id: autoUpdateTimer
        interval: 2000
        repeat: false
        onTriggered: App.updateService.checkAndApply(false)
    }

    Controls.Dialog {
        id: consentDialog
        title: qsTranslate("WebAppStation", "Verificar atualizações?")
        modal: true
        width: 420
        anchors.centerIn: parent
        standardButtons: Controls.Dialog.Yes | Controls.Dialog.No
        contentItem: Controls.Label {
            text: qsTranslate("WebAppStation", "Deseja que a Estação de Aplicativos Web verifique atualizações automaticamente quando aberto pelo AppImage?")
            wrapMode: Text.WordWrap
        }
        onAccepted: {
            App.updateService.savePref(true)
            App.updateService.checkAndApply(false)
        }
        onRejected: App.updateService.savePref(false)
    }

    Controls.Dialog {
        id: restartDialog
        property string appImagePath: ""
        title: qsTranslate("WebAppStation", "Atualização instalada")
        modal: true
        width: 420
        anchors.centerIn: parent
        contentItem: Controls.Label {
            text: qsTranslate("WebAppStation", "A atualização foi aplicada. Reiniciar agora?")
            wrapMode: Text.WordWrap
        }
        footer: Controls.DialogButtonBox {
            Controls.Button {
                text: qsTranslate("WebAppStation", "Reiniciar agora")
                Controls.DialogButtonBox.buttonRole: Controls.DialogButtonBox.AcceptRole
                onClicked: {
                    restartDialog.close()
                    App.updateService.restart()
                }
            }
            Controls.Button {
                text: qsTranslate("WebAppStation", "Depois")
                Controls.DialogButtonBox.buttonRole: Controls.DialogButtonBox.RejectRole
                onClicked: restartDialog.close()
            }
        }
    }

    Controls.Dialog {
        id: languageRestartDialog
        title: qsTranslate("WebAppStation", "Idioma")
        modal: true
        width: 420
        anchors.centerIn: parent
        contentItem: Controls.Label {
            text: qsTranslate("WebAppStation", "Reinicie o aplicativo para aplicar o idioma.")
            wrapMode: Text.WordWrap
        }
        footer: Controls.DialogButtonBox {
            Controls.Button {
                text: qsTranslate("WebAppStation", "Reiniciar agora")
                Controls.DialogButtonBox.buttonRole: Controls.DialogButtonBox.AcceptRole
                onClicked: {
                    languageRestartDialog.close()
                    App.localeService.restartApp()
                }
            }
            Controls.Button {
                text: qsTranslate("WebAppStation", "Depois")
                Controls.DialogButtonBox.buttonRole: Controls.DialogButtonBox.RejectRole
                onClicked: languageRestartDialog.close()
            }
        }
    }
}
