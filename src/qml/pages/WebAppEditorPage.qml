// SPDX-License-Identifier: MIT
import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Layouts
import WebAppStation
import "../ParamUtils.js" as ParamUtils

Controls.Page {
    id: page
    property var appWindow: null
    property var stackView: null
    property bool editMode: false
    property int editIndex: -1

    title: editMode
        ? qsTranslate("WebAppStation", "Editar aplicativo web")
        : qsTranslate("WebAppStation", "Adicionar aplicativo web")

    property string selectedIcon: "org.kde.webappstation"
    property int browserIndex: 0
    property int categoryIndex: 0

    Component.onCompleted: {
        if (editMode && editIndex >= 0) {
            const app = App.webAppAt(editIndex)
            nameField.text = app.name || ""
            descField.text = app.description || ""
            urlField.text = app.url || ""
            selectedIcon = app.icon || "org.kde.webappstation"
            customField.text = app.customParameters || ""
            isolateSwitch.checked = !!app.isolateProfile
            navbarSwitch.checked = !!app.navbar
            privateSwitch.checked = !!app.privateWindow
            browserIndex = App.browserIndexForName(app.browser || "")
            for (let i = 0; i < App.categories.length; ++i) {
                if (App.categories[i].id === app.category) {
                    categoryIndex = i
                    break
                }
            }
        } else {
            isolateSwitch.checked = true
        }
        syncBrowserWidgets()
    }

    function syncBrowserWidgets() {
        if (App.browsers.length === 0) {
            return
        }
        const b = App.browsers[Math.min(browserIndex, App.browsers.length - 1)]
        isolateSection.visible = !!b.supportsIsolation
        navbarSection.visible = !!b.supportsNavbar
    }

    function chooseLocalIcon() {
        const picked = App.pickIconFile()
        if (picked && picked.length > 0) {
            selectedIcon = picked
        }
    }

    function save() {
        const payload = {
            name: nameField.text.trim(),
            description: descField.text.trim(),
            url: App.normalizeUrl(urlField.text),
            icon: selectedIcon,
            category: App.categories[categoryIndex].id,
            browserIndex: browserIndex,
            customParameters: customField.text.trim(),
            isolateProfile: isolateSwitch.checked,
            navbar: navbarSwitch.checked,
            privateWindow: privateSwitch.checked
        }
        const ok = editMode ? App.editWebApp(editIndex, payload)
                            : App.createWebApp(payload)
        if (ok && stackView) {
            stackView.pop()
        }
    }

    header: AppMenuTitle {
        text: page.title
        appWindow: page.appWindow

        Controls.ToolButton {
            text: qsTranslate("WebAppStation", "Salvar")
            icon.source: "qrc:/icons/ui/ok.svg"
            icon.color: App.themeService.positiveColor
            enabled: nameField.text.trim().length > 0 && urlField.text.trim().length > 0
            onClicked: page.save()
        }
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

    Controls.ScrollView {
        id: scrollView
        anchors.fill: parent
        contentWidth: availableWidth
        clip: true

        ColumnLayout {
            x: Math.max(16, (scrollView.availableWidth - width) / 2)
            width: Math.min(scrollView.availableWidth - 32, 600)
            spacing: 10

            Item { Layout.preferredHeight: 6 }

            Controls.Label {
                text: qsTranslate("WebAppStation", "Nome")
                font.bold: true
            }
            Controls.TextField {
                id: nameField
                Layout.fillWidth: true
                placeholderText: qsTranslate("WebAppStation", "Nome do site")
            }

            Controls.Label {
                text: qsTranslate("WebAppStation", "Descrição")
                font.bold: true
            }
            Controls.TextField {
                id: descField
                Layout.fillWidth: true
                placeholderText: qsTranslate("WebAppStation", "Aplicativo web")
            }

            Controls.Label {
                text: qsTranslate("WebAppStation", "Endereço")
                font.bold: true
            }
            Controls.TextField {
                id: urlField
                Layout.fillWidth: true
                placeholderText: "https://www.exemplo.com"
                onTextChanged: {
                    const guess = App.faviconService.guessThemeIcon(App.normalizeUrl(text))
                    if (guess.length > 0 && !editMode) {
                        selectedIcon = guess
                    }
                }
            }

            Controls.Label {
                text: qsTranslate("WebAppStation", "Ícone")
                font.bold: true
            }
            RowLayout {
                Layout.fillWidth: true
                spacing: 10

                Controls.Button {
                    Layout.preferredWidth: 56
                    Layout.preferredHeight: 56
                    padding: 4
                    Controls.ToolTip.visible: hovered
                    Controls.ToolTip.text: qsTranslate("WebAppStation", "Escolher arquivo...")
                    onClicked: page.chooseLocalIcon()

                    contentItem: Image {
                        source: page.appWindow ? page.appWindow.iconUrl(selectedIcon) : ""
                        sourceSize.width: 48
                        sourceSize.height: 48
                        fillMode: Image.PreserveAspectFit
                        asynchronous: true
                        cache: false
                    }
                }

                Controls.Button {
                    text: qsTranslate("WebAppStation", "Escolher arquivo...")
                    Layout.fillWidth: true
                    onClicked: page.chooseLocalIcon()
                }

                Controls.Button {
                    text: qsTranslate("WebAppStation", "Buscar ícones online")
                    Layout.fillWidth: true
                    enabled: urlField.text.trim().length > 0 && !App.faviconService.busy
                    onClicked: {
                        App.faviconService.findIcons(App.normalizeUrl(urlField.text))
                        if (page.stackView) {
                            page.stackView.push(Qt.createComponent("WebAppStation", "FaviconPage"), {
                                appWindow: page.appWindow,
                                stackView: page.stackView
                            })
                        }
                    }
                }
            }

            Connections {
                target: App.faviconService
                function onIconSelected(path) {
                    selectedIcon = path
                }
            }

            Controls.Label {
                text: qsTranslate("WebAppStation", "Categoria")
                font.bold: true
            }
            Controls.ComboBox {
                id: categoryCombo
                Layout.fillWidth: true
                model: App.categories
                textRole: "name"
                currentIndex: categoryIndex
                onCurrentIndexChanged: categoryIndex = currentIndex
            }

            Controls.Label {
                text: qsTranslate("WebAppStation", "Navegador")
                font.bold: true
                visible: App.browsers.length > 0
            }
            Controls.ComboBox {
                id: browserCombo
                Layout.fillWidth: true
                visible: App.browsers.length > 0
                model: App.browsers
                textRole: "name"
                currentIndex: browserIndex
                onCurrentIndexChanged: {
                    browserIndex = currentIndex
                    page.syncBrowserWidgets()
                }
            }

            ColumnLayout {
                id: isolateSection
                Layout.fillWidth: true
                spacing: 4
                RowLayout {
                    Layout.fillWidth: true
                    Controls.Label {
                        text: qsTranslate("WebAppStation", "Perfil isolado")
                        Layout.fillWidth: true
                    }
                    Controls.Switch {
                        id: isolateSwitch
                    }
                }
                Controls.Label {
                    Layout.fillWidth: true
                    text: qsTranslate("WebAppStation", "Se ativado, o site roda com um perfil próprio (login separado do browser). Se desativado no Chrome/Brave, usa a mesma sessão — você já entra logado quando estiver logado no navegador. Links externos também abrem no navegador principal (comportamento do Chrome).")
                    wrapMode: Text.WordWrap
                    opacity: 0.75
                    font.pixelSize: 12
                }
            }

            ColumnLayout {
                id: navbarSection
                visible: false
                Layout.fillWidth: true
                spacing: 4
                RowLayout {
                    Layout.fillWidth: true
                    Controls.Label {
                        text: qsTranslate("WebAppStation", "Barra de navegação")
                        Layout.fillWidth: true
                    }
                    Controls.Switch {
                        id: navbarSwitch
                    }
                }
                Controls.Label {
                    Layout.fillWidth: true
                    text: qsTranslate("WebAppStation", "Mostra a barra de navegação do Firefox neste aplicativo web. No Firefox, links abrem dentro do próprio aplicativo web — para abrir links no navegador padrão, use Chrome/Brave sem perfil isolado.")
                    wrapMode: Text.WordWrap
                    opacity: 0.75
                    font.pixelSize: 12
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 4
                RowLayout {
                    Layout.fillWidth: true
                    Controls.Label {
                        text: qsTranslate("WebAppStation", "Janela privada / anônima")
                        Layout.fillWidth: true
                        wrapMode: Text.WordWrap
                    }
                    Controls.Switch {
                        id: privateSwitch
                    }
                }
                Controls.Label {
                    Layout.fillWidth: true
                    text: qsTranslate("WebAppStation", "Modo privado/incógnito do navegador. Não é o mesmo que perfil isolado: não muda para onde os links abrem.")
                    wrapMode: Text.WordWrap
                    opacity: 0.75
                    font.pixelSize: 12
                }
            }

            Controls.Label {
                text: qsTranslate("WebAppStation", "Parâmetros extras")
                font.bold: true
            }
            Controls.TextField {
                id: customField
                Layout.fillWidth: true
                placeholderText: qsTranslate("WebAppStation", "Ex.: --start-maximized")
            }
            Controls.Label {
                Layout.fillWidth: true
                text: qsTranslate("WebAppStation", "Atalhos comuns (Chromium / Brave / Chrome):")
                wrapMode: Text.WordWrap
                opacity: 0.75
                font.pixelSize: 12
            }
            Flow {
                Layout.fillWidth: true
                spacing: 6

                Repeater {
                    model: [
                        { label: qsTranslate("WebAppStation", "Maximizado"), flag: "--start-maximized" },
                        { label: qsTranslate("WebAppStation", "Tela cheia"), flag: "--start-fullscreen" },
                        { label: qsTranslate("WebAppStation", "Nova janela"), flag: "--new-window" },
                        { label: qsTranslate("WebAppStation", "Sem extensões"), flag: "--disable-extensions" }
                    ]
                    delegate: Controls.Button {
                        text: modelData.label
                        checkable: true
                        checked: ParamUtils.hasFlag(customField.text, modelData.flag)
                        onClicked: customField.text = ParamUtils.toggle(customField.text, modelData.flag)
                    }
                }
            }

            Item {
                Layout.fillWidth: true
                Layout.preferredHeight: 20
            }
        }
    }
}
