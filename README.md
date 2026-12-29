<div align="center">

<img src="docs/icon.png" width="96" alt="Batuque">

# Batuque

**A tiny Spotify mini-player that lives in the Windows 11 taskbar.**<br>
**Um mini-player do Spotify que mora na barra de tarefas do Windows 11.**

<img src="docs/taskbar.png" width="618" alt="Batuque in the Windows 11 taskbar">

[**English**](#english) · [**Português 🇧🇷**](#português)

[⬇️ Download](https://github.com/luisfilippi/batuque/releases/latest)

</div>

---

## English

Batuque puts cover art, song title and playback controls right next to the weather in your taskbar. Native C++, a single ~250 KB file, no installer, no Spotify login and no API key.

### What it does

- **Previous, play/pause, next**, with cover art, title and artist. Hover to see song, artist and album
- **Volume** with the − and + buttons or the mouse wheel. It only changes Spotify, not the whole PC
- **Click the cover or title** to open Spotify maximized. Click again to minimize it
- **Minimized Spotify leaves the taskbar** and lives only in the widget (optional)
- **Your 5 most recent playlists**: use the list button or Shift + click, then pick one to play
- **Smart Shuffle and Mix** are turned on for the playlist you pick, when Spotify offers them (Premium)
- **Sits beside the weather or on top of it**, your choice
- **Hides itself** when a game or video is full screen
- **Speaks your language**: English, Portuguese, Spanish, French, German and Italian

<div align="center">
<img src="docs/hover.png" alt="Hovering shows song, artist and album"><br><br>
<img src="docs/playlists.png" alt="Recent playlists menu"> <img src="docs/menu.png" alt="Right-click options menu">
</div>

### Install

1. Download `Batuque.exe` from the [latest release](https://github.com/luisfilippi/batuque/releases/latest) and put it in a folder of your choice.
2. Run it. The file is not code-signed, so Windows may show a SmartScreen warning.
3. Right-click the widget and choose **Start with Windows** if you want it always there.

To uninstall, turn off **Start with Windows**, close the widget and delete the file. Preferences are stored in `HKEY_CURRENT_USER\Software\Batuque`.

**You need:** Windows 11 (64-bit) and the Spotify desktop app. It was tested with the Microsoft Store version of Spotify.

### Lightweight

It wakes up when Windows reports that the song, volume or a window changed, instead of checking all the time. On the author's PC it used 24 to 33 MB of RAM (4 to 5 MB private) and no measurable CPU over 30 idle seconds.

### Build it yourself

Install Visual Studio 2022 with the **Desktop development with C++** workload, then:

```bat
git clone https://github.com/luisfilippi/batuque.git
cd batuque
build.cmd
```

The result is `bin\Batuque.exe`.

### How it works

- Song, cover and controls come from the Windows media controls (`GlobalSystemMediaTransportControls`).
- Volume uses Spotify's own session in the Windows volume mixer.
- Playlists, Smart Shuffle and Mix have no suitable public API, so Batuque presses the buttons in the Spotify window through Windows accessibility (UI Automation), like a screen reader would. The window stays behind your other windows meanwhile.

### Known limits

- A Spotify update can rename or move buttons and break the playlist feature. The rest does not depend on it.
- The playlist feature needs Spotify to be in one of the six languages above. It has only been tested in Portuguese.
- Pinned playlists are left out of the recent list.
- It was designed for a centered taskbar at the bottom of the main screen.

Issues and pull requests are welcome.

---

<div align="center">

<img src="docs/brasil.svg" width="720" alt="Bandeira do Brasil">

### Feito no Brasil

**Sua música na barra de tarefas, leve e do seu jeito.**

<img src="docs/taskbar.png" width="618" alt="Batuque na barra de tarefas do Windows 11">

[⬇️ Baixar o Batuque](https://github.com/luisfilippi/batuque/releases/latest)

</div>

## Português

O Batuque coloca capa, nome da música e controles bem ao lado do clima, na sua barra de tarefas. É C++ nativo, um arquivo só de uns 250 KB, sem instalador, sem login no Spotify e sem chave de API.

### O que ele faz

- **Voltar, tocar/pausar e passar**, com capa, música e artista. Passe o mouse para ver música, artista e álbum
- **Volume** pelos botões − e + ou pela roda do mouse. Muda só o Spotify, não o PC inteiro
- **Clique na capa ou no nome** para abrir o Spotify maximizado. Clique de novo para minimizar
- **O Spotify minimizado sai da barra de tarefas** e fica só no widget (opcional)
- **Suas 5 playlists mais recentes**: use o botão de lista ou Shift + clique e escolha qual tocar
- **Ordem aleatória inteligente e Mix** são ligados na playlist escolhida, quando o Spotify oferece (Premium)
- **Fica ao lado do clima ou em cima dele**, você escolhe
- **Some sozinho** quando um jogo ou vídeo está em tela cheia
- **Fala a sua língua**: português, inglês, espanhol, francês, alemão e italiano

<div align="center">
<img src="docs/hover.png" alt="Ao passar o mouse aparecem música, artista e álbum"><br><br>
<img src="docs/playlists-pt.png" alt="Menu com as playlists recentes"> <img src="docs/menu-pt.png" alt="Menu de opções do botão direito">
</div>

### Como instalar

1. Baixe o `Batuque.exe` na [versão mais recente](https://github.com/luisfilippi/batuque/releases/latest) e coloque na pasta que quiser.
2. Abra o arquivo. Ele não tem assinatura digital, então o Windows pode mostrar um aviso do SmartScreen.
3. Clique com o botão direito no widget e marque **Iniciar com o Windows** se quiser ele sempre lá.

Para remover, desmarque **Iniciar com o Windows**, feche o widget e apague o arquivo. As preferências ficam em `HKEY_CURRENT_USER\Software\Batuque`.

**Você precisa de:** Windows 11 (64 bits) e o aplicativo do Spotify para computador. Foi testado com a versão da Microsoft Store.

### Leve de verdade

Ele acorda quando o Windows avisa que a música, o volume ou uma janela mudou, em vez de ficar verificando o tempo todo. No PC do autor, usou de 24 a 33 MB de memória (4 a 5 MB só dele) e nenhum processador mensurável em 30 segundos parado.

### Como compilar

Instale o Visual Studio 2022 com **Desenvolvimento para desktop com C++** e rode:

```bat
git clone https://github.com/luisfilippi/batuque.git
cd batuque
build.cmd
```

O resultado é `bin\Batuque.exe`.

### Como funciona

- Música, capa e controles vêm dos controles de mídia do Windows (`GlobalSystemMediaTransportControls`).
- O volume usa a sessão do próprio Spotify no mixer de volume do Windows.
- Playlists, aleatória inteligente e Mix não têm uma API pública que sirva, então o Batuque aperta os botões da janela do Spotify pela acessibilidade do Windows (UI Automation), como faria um leitor de tela. Enquanto isso, a janela fica atrás das outras.

### Limites conhecidos

- Uma atualização do Spotify pode mudar os botões e quebrar a parte de playlists. O resto não depende disso.
- A parte de playlists precisa do Spotify em um dos seis idiomas acima. Só foi testada em português.
- Playlists fixadas ficam fora da lista de recentes.
- Foi pensado para a barra de tarefas centralizada, embaixo, na tela principal.

Sugestões, issues e pull requests são bem-vindos.

---

## License · Licença

[MIT](LICENSE) © Luis Oliveira ([@luisfilippi](https://github.com/luisfilippi))

Brazil flag drawing from [flag-icons](https://github.com/lipis/flag-icons), MIT © Panayiotis Lipiridis.

Batuque is an independent project, not affiliated with or endorsed by Spotify. Spotify is a trademark of Spotify AB.<br>
O Batuque é um projeto independente, sem vínculo com o Spotify nem apoio dele. Spotify é marca da Spotify AB.
