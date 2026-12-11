# Decisões Técnicas, Limitações e Relatório Oficial de Testes

**Data:** 2026-12-11  
**Versão:** `dscale 0.1.0` (`dist/dscale_0.1.0-1_amd64.deb`)  
**Ambiente de verificação:** Deepin 25 (`crimson`), Kernel `6.18.63-amd64-desktop-rolling`, `XDG_SESSION_TYPE=x11`, `XDG_CURRENT_DESKTOP=DDE`, Qt `6.8.0`, DTK `6.7.52`, `libxrandr2` `1.5.2`, Deepin Solid **ativo** (`Immutable mode: true`).

---

## 1. Decisões de Engenharia Registradas

1. **Precisão de Ponto Fixo `XFixed` (`16.16`) Alinhada ao Xrender/Xorg:**
   - Durante os testes unitários da Fase 1/2 (`test_math_edid` e `test_layout_planner`), verificou-se que `std::llround(f * 65536.0)` produzia `72818` para `90%` (`1600×900` → `1778×1001`, 1 pixel acima do Xorg) e `52429` para `125%` (`1920×1200` rotacionado → `961×1537`).
   - A inspeção de `/usr/include/X11/extensions/Xrender.h` confirmou `#define XDoubleToFixed(f) ((XFixed)((f) * 65536))` (truncamento inteiro). Alinhar `ScaleMath::doubleToFixed` a essa definição reproduziu **exatamente** os valores observados no servidor X11 real (`72817` → `1.111099` → `1778×1000` em `HDMI-1`; `56987` → `0.869553` → `1670×1044` em `eDP-1`).

2. **Decodificação EDID com Suporte a Painéis Integrados (`0xFC` + fallback `0xFE`):**
   - Na auditoria do hardware real, o monitor externo Lenovo expõe o nome comercial no descritor `0xFC` (`LEN E2002bA`) e serial em `0xFF`, enquanto o painel eDP integrado do ASUS VivoBook expõe sua identificação (`N160JCE-ELL`) em um bloco descritor alfanumérico `0xFE`. O `EdidParser` prioriza `0xFC` e utiliza `0xFE` como fallback seguro, identificando ambos os monitores sem expor seriais ou hashes completos em `dscale --diagnose`.

3. **Transação XRandR em 3 Estágios (Envelope de União):**
   - Como o Xorg rejeita `XRRSetScreenSize` com `BadMatch` se qualquer CRTC ativo exceder o novo framebuffer, e rejeita `XRRSetCrtcConfig` se o novo CRTC transformado exceder o framebuffer atual, `XRandRBackend::applyPlan` executa:
     1. Expansão do framebuffer para `max(atual, alvo)` em largura e altura;
     2. Atualização de panning, `XRRSetCrtcTransform` e `XRRSetCrtcConfig` em cada CRTC sob `ScopedXErrorTrap`;
     3. Ajuste final do framebuffer para `targetScreenSize` + releitura e validação pós-aplicação.

4. **Watchdog Independente Fora do Processo da GUI (`dscale-watchdog`):**
   - Vinculado apenas a `dscale_core` (sem `QtWidgets`/`DTK`), iniciado **antes** de qualquer escrita XRandR, com canal `QLocalServer` restrito ao usuário (`UserAccessOption`) e relógio monotônico (`QElapsedTimer`). Reverte automaticamente em timeout (15 s), comando `REVERT` ou `EOF` abrupto do socket caso a GUI trave ou sofra crash/`SIGKILL`.

5. **Identificador Desktop/AppStream e Licenciamento:**
   - Adotado `io.github.vnschneider.dscale` (binário e pacote `dscale`, sem uso da marca Deepin) e licença `GPL-3.0-or-later`, compatível com Qt 6 e DTK 6 (`LGPL-3.0-or-later`).

6. **Correções Validadas em Teste Real de Interface no Hardware (`2026-12-11`):**
   - **Deadlock em `ScopedXErrorTrap` durante `applyPlan`:** no primeiro teste interativo do usuário (`100% → 105%`), `XRandRBackend::applyPlan` aplicava a transformação XRandR na tela mas entrava em self-deadlock no Estágio 4 (`readSnapshot(false)`) por reentrar em um `QMutex` não-recursivo (`g_xErrorMutex`) na mesma thread antes de abrir o `ConfirmScaleDialog`. **Validação real positiva do `dscale-watchdog`:** mesmo com a thread da GUI bloqueada, o processo separado `dscale-watchdog` reverteu automaticamente a tela física para `100%` após os 15 s! **Correção aplicada:** `g_xErrorMutex` migrado para `QRecursiveMutex` com contagem de profundidade `g_xTrapDepth` + fechamento explícito do escopo de `ScopedXErrorTrap` antes da releitura de verificação pós-aplicação + `Qt::WindowStaysOnTopHint` e centralização automática pós-resize no `ConfirmScaleDialog`.
   - **Dimensionamento inicial da janela e recursos estáticos `.qrc`:** `MainWindow` ajustada para dimensionar inicialmente a partir do `sizeHint()` real dos controles DTK6 (`~915 × 910`, limitado com margem segura à `availableGeometry` da tela ativa e com `Qt::ScrollBarAlwaysOff` horizontal) e adicionada inicialização explícita `Q_INIT_RESOURCE(dscale)` para garantir o carregamento dos ícones SVG na barra de título e bandeja mesmo com linkagem estática de `libdscale_ui.a`.

---

## 2. Evidências de Testes Executados

> Em estrita conformidade com `AGENTS.md` e `07-TESTES.md`, os testes estão separados em **(A) Unitários**, **(B) Integração Automatizada e Leitura Real X11**, **(C) Desempenho e Empacotamento**, e **(D) Testes Físicos/Escrita Real Pendentes de Autorização do Usuário**. Nenhum teste físico não executado foi marcado como aprovado.

### 2.1 Testes Unitários e de Integração Automatizados (`ctest --test-dir build --output-on-failure`)
Comando executado em `2026-12-11`:
```text
1/5 Test #1: test_math_edid ...................   Passed    0.01 sec (7/7 cenários)
2/5 Test #2: test_layout_planner ..............   Passed    0.01 sec (6/6 cenários)
3/5 Test #3: test_rollback_transaction ........   Passed    1.29 sec (6/6 cenários)
4/5 Test #4: test_profiles_config .............   Passed    0.03 sec (5/5 cenários)
5/5 Test #5: test_ui_desktop ..................   Passed    0.25 sec (3/3 cenários)
100% tests passed, 0 tests failed out of 5 (Total: 1.60 s)
```

| Suíte | Tipo | Cenários Efetivamente Verificados | Resultado |
|---|---|---|---|
| `test_math_edid` | Unitário | Conversão round-trip `80–200%` (passo `1%`), matrizes reais do hardware (`0.869553` → `115%` / `1670×1044`; `1.111099` → `90%` / `1778×1000`), matrizes não-uniformes/cisalhamento/perspectiva classificadas como `CustomMatrix`, rotações `90°`/`180°`, parser binário EDID real (`CMN N160JCE-ELL` e `LEN E2002bA`), sanitização de serial/hash e detecção de EDID duplicado ambíguo | **Aprovado** |
| `test_layout_planner` | Unitário | Geometria `90%` + `115%` preservando offset vertical `+0+6` e framebuffer `3448×1044`, layout vertical sem forçar linha horizontal, 3 monitores + normalização de coordenadas negativas, preservação intocada de saída conectada porém desativada (`DP-2`), bloqueio de espelhamento/CRTC compartilhado, limite máximo de framebuffer e recusa de escrita em `XWayland` | **Aprovado** |
| `test_rollback_transaction` | Integração (com processo real `dscale-watchdog`) | Confirmação explícita, reversão manual, reversão automática por timeout monotônico, reversão automática por encerramento abrupto/destruição do processo pai sem confirmação (`EOF` no socket IPC), rollback imediato em falha parcial no 2º CRTC, invalidação segura por hotplug durante janela de confirmação (sem tocar saída desconectada) e bloqueio de transação concorrente | **Aprovado** |
| `test_profiles_config` | Unitário / Integração | Padrões conservadores desligados por padrão, geração/remoção de XDG Autostart, backup e recuperação automática de JSON corrompido, CRUD de perfis, rejeição de JSON importado com chaves estranhas ou escala `>200%`, resolução parcial com monitor ausente, inspeção/importação não destrutiva da PoC e IPC de instância única | **Aprovado** |
| `test_ui_desktop` | Integração UI (`offscreen`) | Inicialização de `MainWindow` (DTK 6.7.52), renderização em `LightType` e `DarkType`, seleção de monitores por teclado (`Left`/`Right` no `MonitorCanvasWidget`) e sincronização automática após evento externo de mudança de escala sem disparar escrita de volta | **Aprovado** |

### 2.2 Testes de Leitura Real no Servidor X11 (`DISPLAY=:0`)
- **`2026-12-10` (auditoria com 2 monitores ativos):** detectados `HDMI-1` (`LEN E2002bA`, `1600×900 @ 60 Hz`, `90%`, `1778×1000+0+6`) e `eDP-1` (`N160JCE-ELL`, `1920×1200 @ 60 Hz`, `115%`, `1670×1044+1778+0`, primário).
- **`2026-12-11` (`./build/dscale --list`, `--status`, `--diagnose` em modo somente leitura com apenas o notebook conectado):**
  - Detectado `eDP-1` conectado e primário (`Tela integrada (N160JCE-ELL)`, `1920×1200 @ 60.00 Hz`, `344×215 mm`, `141.8 PPI`, `100%`) e `HDMI-1` desconectado/inativo, além da escala global Deepin `100%` via D-Bus — sem depender de nenhum arquivo salvo.
  - Verificado que `./build/dscale --diagnose` oculta números de série e EDID bruto (`edidFingerprint` truncado de 12 caracteres).

### 2.3 Desempenho em Repouso e Empacotamento Debian
- **Consumo medido após estabilização (janela de 2,5 s em repouso via `/proc/<pid>/stat` e `VmRSS`):**
  - **Minimizado na bandeja em sessão X11/DTK6 real (`./build/dscale --tray`):** `VmRSS = 57,31 MiB (58.684 kB)` | **`0 ticks de CPU em 2,5 s (0,00% CPU)`** — ausência comprovada de polling.
  - **Janela aberta (`offscreen`):** `VmRSS = 59,56 MiB (60.988 kB)` | **`0 ticks de CPU em 2,5 s (0,00% CPU)`**.
- **Empacotamento DEB (`dpkg-buildpackage -us -uc -b`):**
  - Pacote gerado com sucesso em `dist/dscale_0.1.0-1_amd64.deb` (`274.356 bytes`, `Installed-Size: 960 KB`), contendo `/usr/bin/dscale`, `/usr/libexec/dscale/dscale-watchdog`, `.desktop`, AppStream MetaInfo, traduções `.qm`, ícones `16×16` a `512×512` + SVGs escaláveis e scripts Debconf/`postrm`.
- **Integridade do Sistema:**
  - Deepin Solid permanece **ativo** (`deepin-immutable-ctl -s` → `Immutable mode: true`).
  - A prova de conceito anterior (`~/.local/share/deepin-display-scale/scale.py`, `~/.config/deepin-display-scale.json`, `~/.config/autostart/deepin-display-scale.desktop`) permanece **100% preservada**.

---

## 3. Testes Físicos no Hardware Real (Validados Interativamente e Itens Restantes)

### 3.1 Validados Interativamente pelo Usuário em Hardware Real (`2026-12-11`)
- **Abertura da interface DTK6 nativa (`./build/dscale`):** dimensionamento inicial (~`915 × 910`), renderização completa sem cortes, tema escuro nativo do Deepin 25, ícone oficial e bandeja validados.
- **Aplicação real de escala XRandR + Diálogo de Confirmação de 15 s + Rollback independente (`dscale-watchdog`):**
  - Reversão automática pelo `dscale-watchdog` após 15 s comprovada na tela real (`eDP-1` `1920×1200`).
  - Fluxo completo de aplicação, exibição do diálogo modal `ConfirmScaleDialog` com contagem regressiva e confirmação/reversão validado pelo usuário como funcionando perfeitamente.

### 3.2 Testes Adicionais Opcionais conforme Uso Cotidiano
1. **Hotplug físico de cabo HDMI e suspensão/retomada real:** validar reconexão física do monitor `HDMI-1` (`90%` / `115%`) e suspensão/retomada com o DScale na bandeja.
2. **Instalação definitiva do pacote `.deb` no sistema (com Deepin Solid ativo):**
   - `sudo apt install ./dist/dscale_0.1.0-1_amd64.deb`
   - Após instalar o pacote `.deb` e habilitar o autostart do DScale nas Preferências (se desejado), remover ou desativar apenas o autostart antigo da PoC (`~/.config/autostart/deepin-display-scale.desktop`) para evitar que os dois apliquem escalas simultaneamente no login.

---

## 4. Limitações Conhecidas e Declaradas

- **Transformação de framebuffer X11 vs. DPI nativo:** o XRandR reamostra o framebuffer por saída (`bilinear`); escalas fracionárias não equivalem a renderização vetorial nativa por monitor do Wayland e podem apresentar leve suavização ou maior uso de GPU abaixo de `100%`.
- **Espelhamento / CRTC compartilhado:** saídas espelhadas no mesmo CRTC não suportam fatores independentes e têm edição individual bloqueada com aviso explícito.
- **Wayland / Treeland:** escrita XRandR é intencionalmente recusada em sessões Wayland/XWayland; suporte nativo a Wayland exigirá backend específico para protocolo de compositor compatível no futuro.
