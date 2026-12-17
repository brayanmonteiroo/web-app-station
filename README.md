# Web App Station

Transforme sites em aplicativos de desktop no Linux.

O Web App Station cria atalhos no menu de aplicativos que abrem um site em janela própria, com ícone, categoria e (opcionalmente) perfil isolado do navegador — como se fosse um app nativo.

## Funcionalidades

- Listar, criar, editar, remover e lançar Web Apps
- Escolher navegador instalado (Brave, Chrome, Chromium, Firefox, Edge, Vivaldi, Flatpak/Snap, Epiphany, Falkon e outros)
- Perfil isolado (Chromium) ou perfil dedicado (Firefox)
- Barra de navegação (Firefox), modo privado/incógnito
- Parâmetros extras do navegador (ex.: `--start-maximized`)
- Ícone do tema ou busca de favicon online
- Categorias do menu (Web, Internet, Jogos, Escritório, etc.)
- Interface em **português brasileiro** (idioma nativo); inglês via menu **Idioma** (traduções Qt / `QTranslator`)
- Distribuição via **AppImage**, com verificação de atualizações pela própria aplicação

Os Web Apps ficam em `~/.local/share/applications/` como arquivos `.desktop`. Ícones e perfis ficam em `~/.local/share/web-app-station/`.

## Requisitos

- Linux (qualquer DE/WM: KDE, GNOME, Hyprland, etc. — AppImage é DE-agnóstico)
- CMake 3.22+, Ninja, compilador C++20
- Qt 6 puro **só para build** (Core, Gui, Qml, Quick, QuickControls2, Network, Concurrent, Widgets, DBus, LinguistTools) — sem KDE Frameworks
- Runtime do AppImage: **não** exige Qt, KF nem Plasma instalados no host (o Qt vai dentro do AppDir)

## Build (Fedora)

```bash
sudo dnf install cmake ninja-build gcc-c++ \
  qt6-qtbase-devel qt6-qtdeclarative-devel qt6-qttools-devel zsync

git clone https://github.com/brayanmonteiroo/web-app-station.git
cd web-app-station

cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/src/webappstation
```

O executável fica em `<diretório-de-build>/src/webappstation`. Se a pasta `build/` estiver ocupada ou com permissão errada (ex.: build anterior via Docker), use outro diretório, por exemplo `build-agent`:

```bash
cmake -B build-agent -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build-agent
./build-agent/src/webappstation
```

## Testes

A suíte cobre a lógica das funcionalidades do front (lista, CRUD, editor, parâmetros, categorias, favicon, updates) com Qt Test + Qt Quick Test:

```bash
cmake -B build -G Ninja -DBUILD_TESTING=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

(ou o mesmo com `-B build-agent` / `--test-dir build-agent`)

No Fedora, além das deps de build:

```bash
sudo dnf install qt6-qtbase-devel qt6-qtdeclarative-devel
```

(`Qt6::Test` e `Qt6::QuickTest` vêm nesses pacotes.)

## AppImage

Gera o AppImage e o arquivo `.zsync` usados nas releases (também exige as deps de build acima):

```bash
chmod +x packaging/appimage/build.sh
./packaging/appimage/build.sh
```

Artefatos:

- `WebAppStation-<versão>-x86_64.AppImage`
- `WebAppStation-<versão>-x86_64.AppImage.zsync`

O pacote é **self-contained**: o Qt 6 e as bibliotecas necessárias vão dentro do AppDir; o AppRun usa `LD_LIBRARY_PATH` só do AppImage. A UI usa estilo **Fusion** (sem acoplar a Plasma/`org.kde.desktop`). Roda em KDE, GNOME, Hyprland e outros.

O AppImage é buildado no **Fedora 40** (glibc 2.39) para abrir em Ubuntu/Linux Mint/Zorin da família 24.04. Em Ubuntu/Mint/Zorin, se o duplo clique não abrir nada, no terminal:

```bash
chmod +x WebAppStation-*-x86_64.AppImage
# FUSE 2 (necessário para montar o AppImage; no Ubuntu 24.04 o pacote é libfuse2t64)
sudo apt install libfuse2t64   # ou: libfuse2
./WebAppStation-*-x86_64.AppImage
# alternativa sem FUSE:
APPIMAGE_EXTRACT_AND_RUN=1 ./WebAppStation-*-x86_64.AppImage
```

Em tags `v*`, o GitHub Actions (Fedora 40) publica a release, faz smoke test do AppImage e valida glibc num runner Ubuntu 24.04. Dentro do AppImage, o botão de atualização verifica e aplica a nova versão e pede para reiniciar.

## Licença

MIT — veja [LICENSE](LICENSE).
