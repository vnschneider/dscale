# Plano de ação

## Fase 0 — auditoria
Inspecionar instalação, sessão, pacotes Qt/DTK, ferramentas, código Tkinter e estado atual RandR. Registrar decisões e riscos; criar repositório/estrutura sem apagar versão anterior.

## Fase 1 — backend de leitura
Inventário real, EDID, escala/transformação atual, geometria, eventos hotplug, CLI somente leitura. Testes unitários e diagnóstico real. Gate: detectar configuração 90/115 ou outra efetivamente aplicada sem depender de arquivo salvo.

## Fase 2 — aplicação segura
Planejador de transformações, validações, snapshot, watchdog, rollback, CLI modificadora. Gate: testes controlados em hardware com autorização, inclusive timeout e falha parcial.

## Fase 3 — interface nativa
Janela DTK/Qt, representação de monitores, seleção, slider/campo/presets, estados pendentes, temas e acessibilidade. Gate: visual aprovado pelo usuário e fluxo de confirmação funcional.

## Fase 4 — integração
Bandeja nativa, perfis, persistência, autostart opcional, hotplug automático com opt-in, instância única, CLI/IPC. Gate: desconectar/reconectar monitor e alterar escala externamente sem estado desatualizado.

## Fase 5 — qualidade e entrega
Executar matriz de testes, medir recursos, corrigir regressões, compilar DEB e documentar instalação/remoção. Gate: pacote validado no ambiente alvo ou limitações explicitamente registradas. Preservar versão antiga até aprovação.

## Futuro (fora do MVP)
Reorganização drag-and-drop, modo/Hz avançado, DDC/CI brilho, atalhos globais, perfis por aplicativo (avaliar), backend Wayland/Treeland, plugin do dock e eventual integração com Central de Controle. Não ampliar escopo antes de estabilidade do núcleo.

O [plano de expansão e acompanhamento](12-PLANO-DE-EXPANSAO.md) separa essas entregas, seus critérios de aceite e as evidências da execução.

## Status de Execução (atualizado em 2026-12-11)
- **Fase 0 — Auditoria:** Concluída (`docs/10-FASE0-AUDITORIA-E-PLANO.md`). Solid mantido ativo; PoC preservada.
- **Fase 1 — Backend de leitura:** Concluída. `XRandRBackend` + `EdidParser` + `EventWatcher` + CLI somente leitura validados no servidor X11 real (`:0`).
- **Fase 2 — Aplicação segura:** Concluída e validada tanto em suíte automatizada (`test_layout_planner`, `test_rollback_transaction`) quanto em teste real no servidor X11 ativo (incluindo reversão real por timeout de 15 s pelo `dscale-watchdog` e confirmação pelo diálogo modal).
- **Fase 3 — Interface nativa:** Concluída e aprovada visual e funcionalmente pelo usuário no Deepin 25 (`MainWindow` DTK6, `MonitorCanvasWidget`, `ConfirmScaleDialog`, ícones derivados de `assets/dscale-conceito.svg`, suporte a temas claro/escuro e teclado).
- **Fase 4 — Integração:** Concluída (`TrayManager` StatusNotifierItem, `ProfileManager`, `ConfigManager`, XDG Autostart conservador, importação opcional não destrutiva da PoC e `SingleInstanceIpc`).
- **Fase 5 — Qualidade e entrega:** Suíte CTest `5/5` aprovada, consumo medido (`0,00% CPU` em repouso, `~57,3 MiB` VmRSS na bandeja), pacote `dist/dscale_0.1.0-1_amd64.deb` compilado e documentado (`docs/11-DECISOES-E-RELATORIO-DE-TESTES.md`, `README.md`, `CHANGELOG.md`, `LICENSE`). Validação física final (escrita XRandR real, hotplug físico de cabo e `apt install` do `.deb`) pronta para execução pelo usuário.
