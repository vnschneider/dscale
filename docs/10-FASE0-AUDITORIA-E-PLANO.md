# Fase 0 — Auditoria do Ambiente, Análise da PoC e Plano de Implementação

**Data da auditoria:** 2026-12-10  
**Status da Fase 0:** Concluída (aguardando autorização do usuário para instalação das dependências `-dev` oficiais do Deepin 25)

---

## 1. Auditoria do Ambiente Deepin Atual

| Item | Resultado Observado | Evidência / Comando |
|---|---|---|
| Sistema Operacional | Deepin 25 Community (`crimson`, Edition `Y2020E0001`, Build `build1`) | `/etc/os-release`, `/etc/deepin-version` |
| Kernel e Arquitetura | Linux `6.18.63-amd64-desktop-rolling` (`x86_64`) | `uname -a` |
| Proteção Deepin Solid | **Ativa** (`Immutable mode: true`, `/usr` em `overlay` `ro` gerenciado por OSTree) | `deepin-immutable-ctl -s`, `findmnt` |
| Integração APT com Solid | `/usr/bin/apt`, `apt-get` e `dpkg` apontam para `/usr/libexec/deepin-immutable-ctl/immutable-adapter.sh` (`deepin-immutable-ctl admin exec --`), permitindo instalar pacotes oficiais mantendo Solid ativo | `ls -la /usr/bin/apt` |
| Sessão Gráfica | X11 nativo (`XDG_SESSION_TYPE=x11`, `XDG_CURRENT_DESKTOP=DDE`, `DISPLAY=:0`, `WAYLAND_DISPLAY` vazio) | Variáveis de ambiente da sessão |
| Escala Global Deepin | `1.0` (`100%`) | `org.deepin.dde.Appearance1.GetScaleFactor` |
| Bandeja do Sistema (SNI) | **Ativa** (`IsStatusNotifierHostRegistered: true` em `org.kde.StatusNotifierWatcher`) | `gdbus call ... StatusNotifierWatcher` |
| Colisão de Nome `dscale` | Nenhuma colisão encontrada no `PATH` nem nos repositórios APT do Deepin 25 | `which dscale`, `apt-cache policy dscale` |

### 1.1 Estado Atual Real do XRandR (Somente Leitura)
- **Versões:** `xrandr` `1.5.3` / Servidor RandR `1.6`.
- **Framebuffer (`Screen 0`):** mínimo `320 × 200`, **atual `3448 × 1044`**, máximo `16384 × 16384`.
- **Saída `HDMI-1` (conectada, CRTC 1, `CONNECTOR_ID: 271`):**
  - Modo físico ativo: `1600 × 900` @ `60.00 Hz` (`0x53b`), dimensões físicas `432 × 240 mm` (~94,1 PPI).
  - EDID presente: fabricante Lenovo (`LEN`), modelo `LEN E2002bA`.
  - Matriz atual: diagonal uniforme `1.111099` (`filter: bilinear`) → **escala efetiva `90%`** (`100 / 1.111099 ≈ 90,00%`), geometria lógica `1778 × 1000+0+6`.
- **Saída `eDP-1` (conectada, primária, CRTC 0, `CONNECTOR_ID: 262`):**
  - Modo físico ativo: `1920 × 1200` @ `60.00 Hz` (`0x46`), dimensões físicas `344 × 215 mm` (~141,8 PPI).
  - EDID presente: painel integrado `N160JCE-ELL` (`0x0dae`).
  - Matriz atual: diagonal uniforme `0.869553` (`filter: bilinear`) → **escala efetiva `115%`** (`100 / 0.869553 ≈ 115,00%`), geometria lógica `1670 × 1044+1778+0`.
- **Interação observada com `org.deepin.dde.Display1`:**
  - O serviço D-Bus do DDE reporta `Primary: 'eDP-1'`, `PrimaryRect: (1778, 0, 1920, 1200)` e `ScreenWidth: 3698, ScreenHeight: 1200` (`HasChanged: false`), coexistindo de forma estável com a transformação XRandR ativa (`3448 × 1044`).
  - Nota geométrica crítica: `HDMI-1` possui deslocamento vertical `+6` (`+0+6`), comprovando que o planejador geométrico **não** pode zerar coordenadas `y` nem assumir alinhamento topo-zero fixo.

---

## 2. Análise da Prova de Conceito Existente (Python/Tkinter)

Arquivos auditados e **preservados integralmente**:
- `~/.local/share/deepin-display-scale/scale.py`
- `~/.config/deepin-display-scale.json` (`{"HDMI-1": 90, "eDP-1": 115}`)
- `~/.config/autostart/deepin-display-scale.desktop`
- `~/.local/share/applications/deepin-display-scale.desktop`
- `~/Downloads/install-display-scale.sh`

### Pontos funcionais validados pela PoC
- Fórmula `s = 100.0 / percentual` via `--scale sxs` preserva o modo físico nativo (`1600×900` e `1920×1200` a `60 Hz`) e produz nitidez aprovada pelo usuário para `90%` / `115%`.
- Fluxo de confirmação de 15 segundos é compreensível e desejado.

### Fragilidades técnicas que o DScale resolverá
1. **Layout forçado em linha horizontal (`x = 0; x += ceil(w * s)`):** quebra disposições verticais, monitores acima/abaixo ou layouts com 3+ telas.
2. **Rollback dependente do loop Tkinter (`root.after`):** se a GUI travar, fechar de forma anormal (`SIGKILL`/crash) ou perder acesso visual, a reversão falha.
3. **Parsing por expressão regular de `xrandr --verbose`:** ignora matrizes não-diagonais, rotação, reflexão, panning, espelhamento (CRTC compartilhado) e saídas conectadas porém desligadas.
4. **Identificação apenas pelo nome da porta (`HDMI-1`, `eDP-1`):** vulnerável a troca de porta/dock e sem correspondência por EDID.
5. **Autostart sem proteção transacional (`--restore`):** aplica via `xrandr` na inicialização sem snapshot/watchdog e falha caso o conjunto de conectores mude.
6. **Ausência de eventos RandR, bandeja nativa e integração visual com DTK/DDE.**

---

## 3. Verificação de Bibliotecas Nativas e Dependências

### 3.1 Já instaladas no sistema (Runtime e utilitários básicos)
- **Qt 6.8.0 (runtime + integração DDE):** `libqt6core6t64`, `libqt6gui6`, `libqt6widgets6`, `libqt6dbus6`, `libqt6network6`, `libqt6svg6`, `dde-qt6integration` (`6.7.52`), `dde-qt6xcb-plugin` (`6.7.52`), `qt6-translations-l10n`.
- **DTK 6.7.52 (runtime):** `libdtk6core`, `libdtk6gui`, `libdtk6widget`, `libdtk6declarative`, `libdtk6log`.
- **X11 / XRandR (runtime):** `libx11-6` (`2:1.8.12-1deepin2`), `libxrandr2` (`2:1.5.2-1`), `libxcb-randr0` (`1.17.0-2`).
- **Ferramentas parciais:** `make`, `pkgconf`/`pkg-config`, `dpkg-buildpackage`, `dpkg-dev`, `lupdate`, `lrelease`.

### 3.2 Ausentes no momento (disponíveis no repositório oficial Deepin 25 `crimson`)
Verificadas com `apt-cache policy` e simulação `apt-get -s install` (100% oriundas de `https://community-packages.deepin.com/beige crimson/main`):
- **Compilação e pacote DEB:** `build-essential` (`g++`), `cmake` (`3.31.4`), `ninja-build` (`1.12.1`), `debhelper` (`13.24.2`)
- **Headers/CMake Qt 6 (`6.8.0`):** `qt6-base-dev`, `qt6-svg-dev`, `qt6-tools-dev`, `qt6-tools-dev-tools`, `qt6-l10n-tools`
- **Headers/CMake DTK 6 (`6.7.52`):** `libdtk6core-dev`, `libdtk6gui-dev`, `libdtk6widget-dev`, `libdtk6log-dev`
- **Headers X11/XRandR:** `libx11-dev`, `libxrandr-dev`

---

## 4. Decisões de Arquitetura Validadas

1. **Stack Principal:** **C++20 + CMake + Qt 6.8 Widgets + DTK 6.7.52 Widgets (`Dtk6::Core`, `Dtk6::Gui`, `Dtk6::Widget`) + `libX11` / `libXrandr`**.
   - *Por que DTK6 Widgets em vez de QML/Declarative:* menor footprint de RAM/VRAM quando minimizado na bandeja, integração nativa com `DApplication`, `DMainWindow`, `DTitlebar`, tema claro/escuro e cor de destaque via `DGuiApplicationHelper`, pintura vetorial precisa via `QPainter` para o mapa proporcional de monitores, e integração direta com `QSystemTrayIcon` (StatusNotifierItem já confirmado no dock do Deepin 25).
   - *Nota de conformidade:* os nomes exatos de targets CMake e assinaturas de headers DTK 6.7.52 serão conferidos diretamente em `/usr/include/dtk6` e `/usr/lib/x86_64-linux-gnu/cmake/` imediatamente após a instalação dos pacotes `-dev`.
2. **Backend XRandR Nativo (`XRandRBackend` implementando `DisplayBackend`):**
   - Leitura direta via `XRRGetScreenResourcesCurrent`, `XRRGetOutputInfo`, `XRRGetCrtcInfo`, `XRRGetCrtcTransform` e propriedade `EDID` (parser binário de fabricante PNP de 3 letras, código de produto, serial numérico/descritores `0xFC`/`0xFF` e hash SHA-256 truncado/completo sanitizado nos diagnósticos).
   - Conversão de ponto fixo (`XFixed` 16.16 ↔ `double`) com tolerância calibrada (`±0.002` no fator diagonal — como visto no hardware real onde `115%` lê `0.869553` vs `100/115 = 0.869565`, diferença de `1.2e-5` devida à quantização `XFixed` `56987 / 65536 = 0.8695526`). Matrizes fora da tolerância diagonal, com rotação embutida na matriz, cisalhamento (`m[0][1] != 0`) ou perspectiva (`m[2][0..1] != 0`, `m[2][2] != 1`) são classificadas como `Custom` ("Personalizada") e preservadas até decisão explícita do usuário.
   - Monitoramento reativo sem polling: conexão `Display*` dedicada com `XRRSelectInput` (`RRScreenChangeNotifyMask | RRCrtcChangeNotifyMask | RROutputChangeNotifyMask | RROutputPropertyNotifyMask`) acoplada ao event loop Qt via `QSocketNotifier` + debounce de `400 ms` no `EventWatcher` e supressão de eco durante transações próprias.
3. **Planejador Geométrico (`ScaleManager` + `LayoutManager`):**
   - Preserva topologia relativa arbitrária (horizontal, vertical, diagonal, 1 a N monitores, offsets como `+0+6`), modo físico, taxa de atualização, rotação/reflexão e monitor primário.
   - Ao reescalar monitores, recalcula dimensões lógicas (`ceil` consistente com servidor Xorg RandR) e reposiciona vizinhos mantendo relações de adjacência e alinhamento proporcional sem sobreposição, lacunas (cursor preso) ou coordenadas negativas, normalizando o bounding box para origem `(0, 0)` e validando contra `minWidth/minHeight` e `maxWidth/maxHeight` (`16384 × 16384`).
   - Detecta espelhamento (CRTC compartilhado ou mesma origem sobreposta) e bloqueia escala divergente com explicação clara.
4. **Aplicação Transacional e Watchdog Independente (`dscale-watchdog`):**
   - Executável separado e autônomo (`dscale-watchdog`), sem dependência da janela GUI.
   - Sequência segura de escrita XRandR (tanto na aplicação quanto no rollback):
     1. Calcular envelope intermediário `(max(oldFbW, newFbW), max(oldFbH, newFbH))` para que nenhum CRTC ativo fique temporariamente fora do framebuffer;
     2. Ajustar CRTCs/transformações (`XRRSetCrtcTransform` + `XRRSetCrtcConfig` / reposicionamento seguro, usando `XGrabServer`/`XSync` com handler de erro X11 não-fatal);
     3. Reduzir framebuffer para `(newFbW, newFbH)` via `XRRSetScreenSize` (com `mmWidth`/`mmHeight` consistentes com 96 DPI base do Xorg para não distorcer `Xft.dpi` global);
     4. Reler estado real do X11 e validar convergência.
   - Se a GUI não enviar token de confirmação explícita em até **15 segundos** (relógio monotônico), se o usuário cancelar, ou se o descritor IPC com a GUI fechar inesperadamente (crash/`SIGKILL`), o `dscale-watchdog` executa rollback inteligente (verificando se as saídas do snapshot continuam conectadas e nunca desligando todas as telas).
5. **Persistência XDG, Perfis, CLI e IPC:**
   - Config: `${XDG_CONFIG_HOME:-~/.config}/dscale/settings.json` e `profiles.json` (schema v1, escrita atômica via `QSaveFile`).
   - Estado transacional/logs: `${XDG_STATE_HOME:-~/.local/state}/dscale/`.
   - Instância única e IPC: `QLocalServer` em `${XDG_RUNTIME_DIR}/dscale.sock` (permissão `0700`).
   - Identificador desktop/AppStream: `io.github.vnschneider.dscale` (executável `dscale`, pacote `dscale`, sem uso indevido da marca Deepin).
   - Preservação da PoC: zero alteração nos arquivos de `deepin-display-scale`; assistente opcional de importação sob confirmação explícita.

---

## 5. Plano de Implementação por Fases e Gates

| Fase | Escopo e Entregáveis | Gate de Verificação |
|---|---|---|
| **Fase 0** | Auditoria do Deepin 25/Solid, análise da PoC, verificação de pacotes, validação arquitetural e autorização de dependências | Documento `10-FASE0-AUDITORIA-E-PLANO.md` revisado e dependências `-dev` autorizadas |
| **Fase 1** | Estrutura CMake/CTest, `DisplayBackend`, `XRandRBackend` (leitura, EDID, matemática `XFixed`, detecção Wayland/XWayland), `MonitorManager`, `EventWatcher` (`QSocketNotifier`), CLI somente leitura (`--list`, `--status [--json]`, `--diagnose`) + testes unitários | Detectar `HDMI-1` em `90%` e `eDP-1` em `115%` (e EDIDs reais) direto do X11 sem ler arquivos salvos; `ctest` 100% verde |
| **Fase 2** | `ScaleManager`, `LayoutManager`, snapshot transacional, executável `dscale-watchdog`, `RollbackManager`, CLI modificadora (`--set`, `--reset`) com protocolo de confirmação/rollback + testes unitários de geometria e falha | Simulações automatizadas de geometria/timeout/crash aprovadas; testes reais em hardware **somente após autorização explícita do usuário** |
| **Fase 3** | Ícones oficiais derivados de `docs/assets/dscale-conceito.svg` (app multi-tamanho + bandeja monocromática clara/escura), interface nativa DTK6 (`MainWindow`, canvas proporcional de monitores, cartões, slider/spinbox/presets `80–200%`, diálogo de confirmação 15 s, aviso honesto sobre escala X11 vs DPI global, `SettingsWindow`, i18n `pt_BR`) | Compilação limpa com DTK 6.7.52, aderência visual ao tema claro/escuro do Deepin 25, navegação por teclado e fluxo transacional completo |
| **Fase 4** | `TrayManager` (StatusNotifierItem + fallback seguro), `ProfileManager` (perfis sugeridos opt-in, CRUD, importação/exportação validada, importação opcional da PoC), `ConfigManager`, XDG Autostart conservador, automação de hotplug opt-in com pausa, instância única + IPC CLI↔GUI | Sincronização automática ao detectar mudanças externas e hotplug; troca de presets e perfis; persistência apenas de estados confirmados |
| **Fase 5** | Matriz completa de testes (`07-TESTES.md`), medição de CPU/RAM em repouso, empacotamento Debian (`packaging/debian` / `debian/`, `.desktop`, AppStream metainfo, scripts `prerm`/`postrm` seguros), build de `dscale_<versao>_amd64.deb`, `README.md`, `CHANGELOG.md`, `LICENSE` | `ctest` completo, pacote `.deb` gerado e inspecionado (`dpkg-deb -I/-c`), métricas de recursos e relatório real de testes documentados, PoC antiga preservada |
