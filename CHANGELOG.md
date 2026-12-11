# Changelog

Todas as mudanças relevantes deste projeto são documentadas neste arquivo.
O formato segue [Keep a Changelog](https://keepachangelog.com/pt-BR/1.1.0/) e [Versionamento Semântico](https://semver.org/lang/pt-BR/).

## [0.1.0] - 2026-12-11

### Adicionado
- **Backend XRandR nativo (`libX11` / `libXrandr`):** leitura direta de saídas, CRTCs, modos físicos, frequência real, tamanho físico/PPI, panning, matrizes `XFixed` 16.16 (`currentTransform` e `pendingTransform`) e decodificador binário EDID (`0xFC`, `0xFE`, `0xFF` e impressão digital SHA-256).
- **Planejador geométrico 2D (`LayoutManager`):** cálculo de escala `80–200%` (passo de `1%`) preservando modo físico, taxa de atualização, monitor primário, rotações e disposições arbitrárias (horizontal, vertical, diagonal, 1 a 3+ monitores e deslocamentos personalizados) sem sobreposição ou lacunas de cursor.
- **Segurança transacional e `dscale-watchdog`:** executável autônomo fora do processo da GUI com temporizador monotônico de 15 segundos, transação XRandR em 3 estágios (envelope de união → CRTCs → ajuste final de framebuffer) e rollback automático em caso de timeout, cancelamento, falha parcial, crash/`SIGKILL` da GUI ou hotplug durante confirmação.
- **Interface nativa Deepin (`DTK 6` + `Qt 6`):** `DMainWindow`, mapa proporcional interativo de monitores acessível por mouse e teclado, cartões `DFrame`, `DSlider`, `DSpinBox`, 15 presets rápidos, suporte automático a temas claro/escuro e cor de destaque do sistema, além de declaração explícita sobre a natureza da transformação XRandR no X11.
- **Bandeja do sistema (`QSystemTrayIcon` / StatusNotifierItem):** ícones monocromáticos adaptativos para tema claro e escuro, troca rápida de presets por monitor, aplicação de perfis, pausa de automação e reset para `100%` com proteção transacional.
- **Perfis, persistência XDG e CLI:** perfis sugeridos opt-in (`Estação de trabalho`, `Leitura`, `Jogos`, `Notebook móvel`), CRUD completo, importação/exportação JSON validada, inspeção/importação opcional não destrutiva da PoC anterior, XDG Autostart conservador, instância única via IPC local e CLI completa (`--list`, `--status [--json]`, `--set`, `--profile`, `--reset`, `--diagnose`).
- **Empacotamento e testes:** suíte automatizada CTest (5 executáveis de teste) e empacotamento Debian (`dscale_0.1.0-1_amd64.deb`) compatível com Deepin 25 Solid.

### Corrigido
- **Reentrância de `ScopedXErrorTrap` em `XRandRBackend::applyPlan`:** substituído `QMutex` não-recursivo por `QRecursiveMutex` com controle de profundidade de handler X11 e escopo isolado antes da releitura de verificação pós-aplicação, eliminando o bloqueio da thread principal antes de abrir o diálogo de confirmação de 15 s.
- **Geometria inicial da janela e recursos `.qrc` estáticos:** dimensionamento inicial automático pelo `sizeHint()` real dos widgets DTK6 (sem corte horizontal ou vertical na abertura) e inicialização explícita `Q_INIT_RESOURCE(dscale)` para exibição dos ícones SVG na barra de título e bandeja.
