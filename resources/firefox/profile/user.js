// Web App Station Firefox profile defaults
// Barra de título nativa (como Chrome --app), não abas na titlebar.
user_pref("browser.tabs.inTitlebar", 0);
user_pref("toolkit.legacyUserProfileCustomizations.stylesheets", true);
user_pref("browser.tabs.warnOnClose", false);
user_pref("browser.shell.checkDefaultBrowser", false);
user_pref("browser.sessionstore.resume_from_crash", false);

// Idioma: ProfileService::writeFirefoxUserJs reescreve com o locale da sessão.
user_pref("intl.regional_prefs.use_os_locales", true);
user_pref("intl.locale.requested", "");
user_pref("intl.accept_languages", "en-US, en");

// Links _blank → nova janela do Web App (paridade Mint). Firefox não envia
// ao browser padrão sem extensão assinada; Chrome/Brave com --app sim.
user_pref("browser.link.open_newwindow", 2);
user_pref("browser.translations.automaticallyPopup", false);
