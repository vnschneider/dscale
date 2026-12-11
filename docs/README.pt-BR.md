<div align="center">
  <img src="../resources/icons/io.github.vnschneider.dscale.svg" alt="Logo do DScale" width="112" height="112" />
  <h1>DScale</h1>
  <p><strong>Suas telas. Sua escala.</strong></p>
  <p>Gerenciador nativo, leve e instalável de escalas individuais por monitor para sessões <strong>X11</strong> no <strong>Deepin 25</strong>, construído em C++20, Qt 6 e DTK 6.</p>

  <p>
    <a href="../README.md">English</a> ·
    <a href="README.zh-CN.md">简体中文</a> ·
    <strong>Português (Brasil)</strong>
  </p>

  <p>
    <a href="../LICENSE"><img src="https://img.shields.io/badge/License-GPL--3.0--or--later-blue.svg" alt="Licença: GPL-3.0-or-later" /></a>
    <img src="https://img.shields.io/badge/Desktop-Deepin%2025%20(DDE)-2056dc.svg" alt="Deepin 25" />
    <img src="https://img.shields.io/badge/Display-X11%20%2F%20XRandR%201.6-00897b.svg" alt="X11 XRandR" />
    <img src="https://img.shields.io/badge/Toolkit-Qt%206%20%2B%20DTK%206-41cd52.svg" alt="Qt 6 + DTK 6" />
  </p>
</div>

---

## Visão Geral

O **DScale** permite configurar escalas independentes por monitor (`80%` a `200%`, passo de `1%`) em ambientes com múltiplas telas no **X11**, preservando a resolução física nativa e a taxa de atualização (Hz) de cada monitor, com interface nativa **DTK 6** integrada ao Deepin e proteção transacional por processo watchdog independente.

> [!IMPORTANT]
> **Transparência Técnica e Projeto Independente**
> - **Projeto Independente:** O DScale é um projeto comunitário de código aberto independente e **não** possui vínculo oficial nem endosso do projeto Deepin ou da UnionTech.
> - **Como funciona a escala por saída no X11:** Diferentemente do Wayland, o servidor gráfico X11 não renderiza DPI vetorial nativo independente por monitor. O DScale aplica **matrizes de transformação de framebuffer XRandR em ponto fixo `16.16`** por CRTC, mantendo o modo físico e a frequência nativos:
>   - Escalas **`< 100%`** ampliam a área lógica útil por *supersampling* (exigindo maior taxa de preenchimento da GPU).
>   - Escalas **`> 100%`** ampliam os elementos visuais reduzindo a área lógica com interpolação bilinear (podendo apresentar leve suavização em comparação a DPI inteiro nativo).
> - **Proteção contra Wayland / XWayland:** Sessões Wayland e XWayland são detectadas automaticamente e bloqueadas contra escritas XRandR indevidas.

---

## Principais Recursos

- **Integração Visual Nativa (`DTK 6` + `Qt 6`):** Acompanha automaticamente os temas claro e escuro, tipografia e cor de destaque do Deepin 25, sem Electron e sem webviews.
- **Descoberta Direta via `libX11` / `libXrandr`:** Lê estado real de CRTCs, matrizes ativas e pendentes, modos físicos, Hz exato, dimensões físicas/PPI, panning e escala global do Deepin via D-Bus, sem depender de arquivos salvos.
- **Sincronização por Eventos Sem Polling (`0,00%` de CPU em repouso):** Escuta `XRRSelectInput` via `QSocketNotifier` e sinais `PrepareForSleep` (retorno de suspensão) via D-Bus, consumindo apenas `~57 MiB` de VmRSS quando minimizado na bandeja.
- **Identidade Persistente por EDID:** Decodifica EDID binário (nome comercial `0xFC`, fallback `0xFE` para painéis integrados eDP de notebooks, serial `0xFF` e hash SHA-256), diferenciando monitores idênticos em portas distintas e bloqueando automação ambígua.
- **Planejador Geométrico 2D:** Preserva disposições horizontais, verticais, em L, 3+ telas, rotações e offsets de alinhamento, nunca reativa telas desligadas pelo usuário e bloqueia escalas independentes incompatíveis em monitores espelhados/CRTC compartilhado.
- **Segurança Transacional com `dscale-watchdog`:** Executável autônomo fora da GUI com relógio monotônico de **15 segundos** e transação XRandR em 3 estágios (envelope de união → CRTCs → ajuste final do framebuffer). Reverte automaticamente em timeout, cancelamento, erro parcial, hotplug durante confirmação ou falha/`SIGKILL` da interface gráfica.
- **Bandeja do Sistema, Perfis e CLI:** Ícone monocromático adaptativo (StatusNotifierItem), perfis sugeridos opt-in e personalizados com importação/exportação JSON validada, XDG Autostart conservador, instância única via IPC e CLI completa.

---

## Instalação no Deepin 25 (Compatível com Solid)

O DScale respeita integralmente a proteção **Deepin Solid** (`Immutable mode: true`) utilizando o adaptador oficial `/usr/bin/apt` da distribuição — **nunca desative o Solid nem remonte `/usr`**.

### Opção 1: Pacote `.deb` Oficial

Baixe `dscale_0.1.0-1_amd64.deb` na página de [Releases](https://github.com/vnschneider/dscale/releases) e instale:

```bash
sudo apt install ./dscale_0.1.0-1_amd64.deb
```

Para desinstalar:
```bash
sudo apt remove dscale   # Remove o app e o autostart do DScale, preservando perfis em ~/.config/dscale
sudo apt purge dscale    # Pergunta explicitamente (via Debconf) se deseja manter ou apagar os perfis salvos
```

### Opção 2: Compilar a partir do Código-Fonte

Instale as dependências oficiais do Deepin 25:

```bash
sudo apt update && sudo apt install -y \
  build-essential cmake ninja-build debhelper pkgconf \
  qt6-base-dev qt6-svg-dev qt6-tools-dev qt6-tools-dev-tools qt6-l10n-tools \
  libdtk6core-dev libdtk6gui-dev libdtk6widget-dev libdtk6log-dev \
  libx11-dev libxrandr-dev
```

Compile e execute os testes automatizados (`CTest`):

```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake --build build
ctest --test-dir build --output-on-failure
```

Execute localmente como usuário normal (sem `sudo`):

```bash
./build/dscale
```

Gere o pacote `.deb`:

```bash
dpkg-buildpackage -us -uc -b
```

---

## Linha de Comando (CLI) e Recuperação de Emergência

```bash
dscale --help                         # Ajuda completa
dscale --version                      # Versão instalada
dscale --list                         # Monitores conectados e perfis disponíveis
dscale --status                       # Estado real observado do servidor X11
dscale --status --json                # Estado em JSON estruturado
dscale --diagnose                     # Diagnóstico sanitizado (sem seriais ou EDID bruto)
dscale --set eDP-1 115                # Define escala com confirmação interativa de 15 s
dscale --set HDMI-1 90 --set eDP-1 115
dscale --profile "Estação de trabalho"
dscale --reset                        # Recuperação rápida: restaura telas ativas para 100%
dscale --tray                         # Inicia minimizado na bandeja do sistema
```

Para restaurar todas as telas ativas para `100%` sem interface gráfica (via TTY ou SSH):

```bash
DISPLAY=:0 dscale --reset
```

---

## Ambientes do Repositório (`main` e `dev`) e Contribuições

- **`main` (Produção):** Versões estáveis validadas e tags de lançamento (`.deb`).
- **`dev` (Desenvolvimento):** Branch de integração ativa para novos recursos, traduções e correções.

Contribuições são muito bem-vindas! Leia o manual **[CONTRIBUTING.md](../CONTRIBUTING.md)** antes de enviar Pull Requests para o branch `dev`.

## Licença

Distribuído sob a licença **GNU General Public License v3.0 ou posterior (`GPL-3.0-or-later`)**. Consulte [LICENSE](../LICENSE).
