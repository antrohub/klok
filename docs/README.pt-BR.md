<div align="center">

<img src="images/icon.png" alt="Ícone do Klok" width="84" height="84" />

# Klok

**Relógio flip-clock, Timer e Alarme minimalista e responsivo construído nativamente para o Linux [Omarchy](https://omarchy.org/).**

[![Plataforma](https://img.shields.io/badge/plataforma-Omarchy%20%2F%20Arch%20Linux-111114?style=flat-square)](https://omarchy.org/)
[![Tecnologia](https://img.shields.io/badge/feito%20com-C%2B%2B17%20%2B%20Qt%206%20Quick-111114?style=flat-square)](https://www.qt.io/)
[![Licença: MIT](https://img.shields.io/badge/licen%C3%A7a-MIT-FFD60A?style=flat-square)](../LICENSE)

[English](../README.md) · **Português (BR)**

</div>

<p align="center">
  <img src="images/clock-dark.png" alt="Klok tema escuro em modo relógio 24h" width="100%" />
</p>

---

## Destaques

- **Display flip-clock 24h**: Tipografia grotesca condensada (`Nimbus Sans Narrow Bold`) com renderização vetorial em GPU (`Text.CurveRendering`), animação 3D suave ao virar os cartões, data curta e dia da semana integrados aos cartões e segundos discretos no canto inferior direito.
- **Responsivo para qualquer tela ou janela**: Ajusta-se automaticamente de tiles compactos no Hyprland até monitores ultrawide/4K em tela cheia, empilhando os cartões verticalmente em telas ou janelas em modo retrato.
- **Relógio, Timer e Alarme em uma única janela leve**:
  - **Relógio**: Display 24h limpo que oculta automaticamente o cursor e os controles quando ocioso.
  - **Timer**: Contagem regressiva em 3 cartões (`HH : MM : SS`) com presets rápidos (`1m`–`60m`), ajuste manual `H / M / S` e modo expandido com barra de progresso enquanto roda.
  - **Alarme**: Múltiplos alarmes 24h persistidos com rótulo opcional, repetição por dia da semana, toque harmônico suave embutido (`Qt Multimedia`), notificação desktop (`notify-send`) e soneca de 5 minutos.
- **Temas Claro e Escuro + integração ao vivo com o Omarchy**: Alternância em 1 clique (Sol/Lua) entre tema escuro e claro, acompanhando ao vivo a cor de destaque (`colors.toml`) do Omarchy e o arredondamento das janelas do Hyprland (`decoration:rounding`).
- **Troca rápida de idioma `PT-BR` / `EN-US`**: Ícone minimalista de globo no canto superior direito atualiza textos, data curta e dia da semana instantaneamente (com fallback automático para o idioma do sistema Omarchy).
- **Foco em teclado e performance nativa**: Binário único C++17 + Qt 6 sem webviews nem Electron, com overlay de atalhos via `?`.

---

## Galeria

### Temas, Modo Ocioso e Localização

| Modo Tela Limpa (Escuro Ocioso) | Tema Claro + Idioma `PT-BR` |
| :---: | :---: |
| ![Relógio escuro ocioso](images/clock-idle.png) | ![Relógio claro PT-BR](images/clock-light-ptbr.png) |

### Modo Timer

| Presets Rápidos e Ajuste Manual | Contagem Ativa (Cartões Expandidos + Progresso) |
| :---: | :---: |
| ![Configuração do Timer](images/timer-config.png) | ![Timer rodando](images/timer-running.png) |

### Modo Alarme e Tela de Alerta

| Lista de Alarmes e Repetição Semanal | Alerta Ativo (Toque + Notificação + Soneca) |
| :---: | :---: |
| ![Lista de alarmes](images/alarm-list.png) | ![Overlay de alerta](images/alert-overlay.png) |

### Layout Vertical Responsivo e Atalhos

| Empilhamento Vertical Automático (`420×800`) | Overlay de Atalhos (`?`) |
| :---: | :---: |
| <img src="images/clock-portrait.png" alt="Relógio em modo retrato" width="240" /> | ![Atalhos de teclado](images/shortcuts.png) |

---

## Instalação

### Dependências

No Omarchy todas as dependências já vêm instaladas. No Arch Linux padrão:

```sh
sudo pacman -S --needed base-devel qt6-base qt6-declarative qt6-multimedia qt6-wayland gsfonts libnotify
```

### Compilar e Instalar como Pacote Arch (Recomendado)

O script `./bin/install` compila o binário nativo e instala o pacote `klok`, deixando o app disponível no launcher do Omarchy (`Super + Space`) e em `/usr/bin/klok`:

```sh
git clone https://github.com/antrohub/klok.git
cd klok
./bin/install
```

### Compilar e Executar Localmente

```sh
./bin/build
./build/klok
```

---

## Uso e Atalhos de Teclado

- **Ícones utilitários no topo direito**: Tema Claro/Escuro (`Sol`/`Lua`), Idioma (`Globo` `PT`/`EN`), Atalhos (`?`) e Tela cheia (`[ ]`).
- **Menu inferior flutuante**: Alterna entre **Relógio**, **Timer** e **Alarme**. Um ponto discreto na cor de destaque indica timer ativo em segundo plano ou alarmes ligados.
- **Ocultação automática**: Em modo Relógio (e com Timer rodando), o cursor e os menus somem suavemente após 2,4 s de inatividade e reaparecem ao mover o mouse.
- **Persistência**: Tema, escala, idioma, último timer e alarmes são salvos automaticamente em `~/.config/omarchy/klok.conf`.

| Tecla | Ação |
| --- | --- |
| `1` / `2` / `3` | Alternar entre **Relógio**, **Timer** e **Alarme** |
| `Space` | Iniciar/pausar Timer, parar alerta ativo ou alternar tela cheia |
| `F` / `F11` | Alternar tela cheia |
| `Esc` | Parar alerta, fechar modal ou sair da tela cheia |
| `T` | Alternar tema Claro / Escuro |
| `L` | Alternar idioma `PT-BR` / `EN-US` |
| `+` / `-` | Aumentar / diminuir tamanho do display (`60%`–`125%`) |
| `0` | Redefinir escala para `100%` |
| `?` | Mostrar ou ocultar atalhos de teclado |
| `Q` | Sair |

Um duplo clique sobre o relógio também alterna o modo tela cheia.

---

## Testes

```sh
./bin/test
```

A suíte Qt Test roda em modo offscreen (`QT_QPA_PLATFORM=offscreen`) com diretórios temporários isolados, validando formatação 24h, data/dia da semana (`PT-BR` e `EN-US`), persistência, contagem do Timer, disparo e soneca de Alarmes, leitura do tema Omarchy, arredondamento do Hyprland e catálogos de tradução.

---

## Referências e Inspirações

O Klok é uma implementação open-source independente (*clean-room*), sem copiar ou redistribuir nenhum ativo proprietário. Seu design visual e arquitetura técnica tiveram como referência:

- **[Fliqlo](https://fliqlo.com/)** (Yuji Adachi / 9031) — Inspiração tipográfica e estética para os numerais condensados, proporção dos cartões flip-clock e minimalismo em modo escuro.
- **[aflipclock.com](https://aflipclock.com/)** — Referência de interface e organização para a data e dia da semana dentro dos cartões, segundos discretos no canto inferior direito, tema claro/escuro, ícones minimalistas de traço fino no topo direito e menu inferior (Relógio, Timer e Alarme).
- **[Omarchy](https://omarchy.org/) e apps nativos do Omarchy** ([Omacut](https://github.com/omacom-io/omacut), [Monologue](https://github.com/omacom/monologue), [Hype](https://github.com/omacom/hype), [Signed](https://github.com/omacom/signed) — MIT, David Heinemeier Hansson / Omacom) — Padrão de arquitetura C++/Qt Quick (`qmake6`) em binário único, observação ao vivo de `colors.toml`, sincronização do arredondamento via `hyprctl`, catálogos JSON de tradução e empacotamento Arch.
- **[URW Base 35 — Nimbus Sans Narrow Bold](https://github.com/ArtifexSoftware/urw-base35-fonts)** (`gsfonts`) — Tipografia livre condensada utilizada nos dígitos do display.
- **[Qt 6 & Qt Quick](https://www.qt.io/)** — Toolkit nativo Wayland, renderização vetorial de curvas em GPU e reprodução de áudio via `Qt Multimedia`.

---

## Contribuição e Histórico

- Veja [CONTRIBUTING.md](../CONTRIBUTING.md) para diretrizes de desenvolvimento e traduções.
- Veja [CHANGELOG.md](../CHANGELOG.md) para o histórico de versões.

## Licença

Distribuído sob a [Licença MIT](../LICENSE).
