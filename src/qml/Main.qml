// SPDX-License-Identifier: MIT
import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

Kirigami.ApplicationWindow {
    id: root
    title: i18n("Aplicativos Web")
    minimumWidth: Kirigami.Units.gridUnit * 28
    minimumHeight: Kirigami.Units.gridUnit * 24
    width: Kirigami.Units.gridUnit * 46
    height: Kirigami.Units.gridUnit * 34

    // Paleta Fusion própria (ThemeService). Portal só escolhe claro/escuro
    // em "Sistema" — não herdamos cores GTK/Plasma (AppImage self-contained).
    // Kirigami exige redefinir o conjunto ao usar inherit:false.
    Kirigami.Theme.colorSet: Kirigami.Theme.Window
    Kirigami.Theme.inherit: false
    Kirigami.Theme.backgroundColor: App.themeService.windowColor
    Kirigami.Theme.alternateBackgroundColor: App.themeService.baseColor
    Kirigami.Theme.textColor: App.themeService.textColor
    Kirigami.Theme.disabledTextColor: App.themeService.disabledTextColor
    Kirigami.Theme.highlightColor: App.themeService.highlightColor
    Kirigami.Theme.highlightedTextColor: App.themeService.highlightedTextColor
    Kirigami.Theme.activeTextColor: App.themeService.textColor
    Kirigami.Theme.activeBackgroundColor: App.themeService.buttonColor
    Kirigami.Theme.linkColor: App.themeService.highlightColor
    Kirigami.Theme.visitedLinkColor: App.themeService.highlightColor
    Kirigami.Theme.negativeTextColor: App.themeService.negativeColor
    Kirigami.Theme.neutralTextColor: App.themeService.neutralColor
    Kirigami.Theme.positiveTextColor: App.themeService.positiveColor
    Kirigami.Theme.hoverColor: App.themeService.buttonColor
    Kirigami.Theme.focusColor: App.themeService.highlightColor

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

    // Evita coluna estreita ao lado da lista (formulário cortado)
    pageStack.columnView.columnResizeMode: Kirigami.ColumnView.SingleColumn
    pageStack.globalToolBar.colorSet: Kirigami.Theme.Window
    // Voltar/Cancelar nas páginas bastam — setas do Kirigami são redundantes.
    pageStack.globalToolBar.showNavigationButtons: Kirigami.ApplicationHeaderStyle.NoNavigationButtons

    pageStack.initialPage: WebAppListPage {}

    // Sem GlobalDrawer.isMenu: o HandleButton do Kirigami usa Theme.Header com
    // inherit:false (ícone branco no tema claro). Menu + hambúrguer nossos.
    Controls.Menu {
        id: appMenu

        Controls.Menu {
            title: i18n("Idioma")
            Controls.MenuItem {
                text: i18n("Português")
                checkable: true
                checked: App.localeService.language === "pt_BR"
                onTriggered: {
                    App.localeService.setLanguage("pt_BR")
                    languageRestartDialog.open()
                }
            }
            Controls.MenuItem {
                text: i18n("English")
                checkable: true
                checked: App.localeService.language === "en"
                onTriggered: {
                    App.localeService.setLanguage("en")
                    languageRestartDialog.open()
                }
            }
            Controls.MenuItem {
                text: i18n("Sistema")
                checkable: true
                checked: App.localeService.language === "system"
                onTriggered: {
                    App.localeService.setLanguage("system")
                    languageRestartDialog.open()
                }
            }
        }
        Controls.Menu {
            title: i18n("Aparência")
            Controls.MenuItem {
                text: i18n("Sistema")
                checkable: true
                checked: App.themeService.appearance === "system"
                onTriggered: App.themeService.setAppearance("system")
            }
            Controls.MenuItem {
                text: i18n("Claro")
                checkable: true
                checked: App.themeService.appearance === "light"
                onTriggered: App.themeService.setAppearance("light")
            }
            Controls.MenuItem {
                text: i18n("Escuro")
                checkable: true
                checked: App.themeService.appearance === "dark"
                onTriggered: App.themeService.setAppearance("dark")
            }
        }
        Controls.MenuItem {
            text: i18n("Atalhos de teclado")
            icon.name: "configure-shortcuts-symbolic"
            icon.color: App.themeService.textColor
            onTriggered: root.pageStack.push(Qt.createComponent("org.kde.webappstation", "ShortcutsPage"))
        }
        Controls.MenuItem {
            text: i18n("Sobre")
            icon.name: "help-about-symbolic"
            icon.color: App.themeService.textColor
            onTriggered: root.pageStack.push(Qt.createComponent("org.kde.webappstation", "AboutPage"))
        }
        Controls.MenuSeparator {}
        Controls.MenuItem {
            text: i18n("Sair")
            icon.name: "application-exit-symbolic"
            icon.color: App.themeService.textColor
            onTriggered: Qt.quit()
        }
    }

    Shortcut {
        sequences: [StandardKey.Quit, "Ctrl+Q"]
        onActivated: Qt.quit()
    }
    Shortcut {
        sequence: "Ctrl+K"
        onActivated: root.pageStack.push(Qt.createComponent("org.kde.webappstation", "ShortcutsPage"))
    }
    Shortcut {
        sequence: "F1"
        onActivated: root.pageStack.push(Qt.createComponent("org.kde.webappstation", "AboutPage"))
    }

    function openAppMenu(anchor) {
        if (anchor) {
            appMenu.popup(anchor, 0, anchor.height)
        } else {
            appMenu.popup()
        }
    }

    Connections {
        target: App.updateService
        function onUpdateMessage(message) {
            applicationWindow().showPassiveNotification(message)
        }
        function onUpToDate() {
            applicationWindow().showPassiveNotification(i18n("Já está na versão mais recente."))
        }
        function onUpdateFailed(error) {
            applicationWindow().showPassiveNotification(error)
        }
        function onUpdateApplied(path) {
            restartDialog.appImagePath = path
            restartDialog.open()
        }
    }

    Connections {
        target: App.localeService
        function onRestartFailed(error) {
            applicationWindow().showPassiveNotification(error)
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
        title: i18n("Verificar atualizações?")
        modal: true
        anchors.centerIn: parent
        standardButtons: Controls.Dialog.Yes | Controls.Dialog.No
        contentItem: Controls.Label {
            text: i18n("Deseja que a Estação de Aplicativos Web verifique atualizações automaticamente quando aberto pelo AppImage?")
            wrapMode: Text.WordWrap
            width: Kirigami.Units.gridUnit * 24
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
        title: i18n("Atualização instalada")
        modal: true
        anchors.centerIn: parent
        contentItem: Controls.Label {
            text: i18n("A atualização foi aplicada. Reiniciar agora?")
            wrapMode: Text.WordWrap
            width: Kirigami.Units.gridUnit * 24
        }
        footer: Controls.DialogButtonBox {
            Controls.Button {
                text: i18n("Reiniciar agora")
                Controls.DialogButtonBox.buttonRole: Controls.DialogButtonBox.AcceptRole
                onClicked: {
                    restartDialog.close()
                    App.updateService.restart()
                }
            }
            Controls.Button {
                text: i18n("Depois")
                Controls.DialogButtonBox.buttonRole: Controls.DialogButtonBox.RejectRole
                onClicked: restartDialog.close()
            }
        }
    }

    Controls.Dialog {
        id: languageRestartDialog
        title: i18n("Idioma")
        modal: true
        anchors.centerIn: parent
        contentItem: Controls.Label {
            text: i18n("Reinicie o aplicativo para aplicar o idioma.")
            wrapMode: Text.WordWrap
            width: Kirigami.Units.gridUnit * 24
        }
        footer: Controls.DialogButtonBox {
            Controls.Button {
                text: i18n("Reiniciar agora")
                Controls.DialogButtonBox.buttonRole: Controls.DialogButtonBox.AcceptRole
                onClicked: {
                    languageRestartDialog.close()
                    App.localeService.restartApp()
                }
            }
            Controls.Button {
                text: i18n("Depois")
                Controls.DialogButtonBox.buttonRole: Controls.DialogButtonBox.RejectRole
                onClicked: languageRestartDialog.close()
            }
        }
    }
}
