# DScale — plano de expansão e acompanhamento

**Entregas 1 a 4 e 7 implementadas; entrega 8 disponível como protótipo opcional no build de desenvolvimento.** Por decisão do usuário, as etapas 5 e 6 ficam adiadas, sem cancelamento. Os aceites físicos de reorganização, modo/Hz e brilho permanecem pendentes. A [lista original](09-ROADMAP.md) define o escopo pós-MVP, sem datas ou versões prometidas.

## 0. Estabilidade da versão de partida

- [x] Confirmar aplicação de escala, diálogo e reversão por timeout no X11 real. Evidência anterior: [relatório, seção 3](11-DECISOES-E-RELATORIO-DE-TESTES.md).
- [x] Recompilar e executar as cinco suítes CTest; conferir sem instalação se o APT resolve o `.deb` local.
- [ ] **Cabo HDMI:** em sessão autorizada com duas telas, registrar escala e posição, desconectar e reconectar o HDMI. O mapa deve acompanhar a topologia; com automação desligada, não reaplicar perfil sem pedido.
- [ ] **Suspensão:** suspender e retomar com DScale na bandeja; conferir saídas, escalas, responsividade e ausência de reaplicação em loop.
- [ ] **Pacote com Solid ativo:** com autorização, instalar pelo APT, abrir pelo menu como usuário comum e conferir bandeja e perfis. Preservar a instalação anterior até validar a nova.

## 1. Reorganização de monitores — primeira expansão

**Aceite:** mover o HDMI de um lado do notebook para o outro, preservando 90%/115%, modos e saída primária. Confirmar mantém o novo arranjo; cancelar ou deixar passar 15 segundos restaura o anterior.

- [x] Cobrir no planejador de rollback a troca dos lados com escalas diferentes e desalinhamento vertical. Teste: `testRollbackAfterSwappingTwoOutputsPreservesOffsetsAndScales`.
- [x] Planejar posições explícitas em coordenadas lógicas sem alterar o comportamento dos pedidos que só mudam escala. O gesto escolhe a borda de uma tela de referência: o planejador calcula o encaixe **após** dimensionar as telas. Há testes de disposição horizontal/vertical, framebuffer, espelhamento, sobreposição e tela isolada.
- [x] Mostrar a posição pendente no mapa, editável por arraste e teclado. Cancelar descarta a prévia; mover o ponteiro não escreve no XRandR.
- [x] Encaminhar posição e escala em uma única transação com snapshot e watchdog. Testar confirmação, timeout, falha parcial e desconexão durante a confirmação com backend simulado.
- [ ] **Adiado, sem monitor HDMI disponível.** Retomar o aceite em dois monitores físicos com autorização e registrar as geometrias antes/depois. Só então anunciar a funcionalidade.

**Roteiro do aceite físico:** com HDMI e painel interno ativos, registrar `xrandr --listactivemonitors` e `./build/dscale --status --json`. Na janela do build de desenvolvimento, arrastar o HDMI até a borda oposta do painel e soltar. Conferir que apenas a prévia mudou. Aplicar, deixar expirar e comparar posições, escalas, modo/Hz e primária com o estado inicial. Repetir, desta vez confirmando; conferir o novo arranjo. Repor o arranjo inicial se desejado. Alternativa por teclado: selecionar HDMI, marcar com Espaço, selecionar o painel com as setas e usar Shift + seta para indicar de que lado encaixar o HDMI. Não usar a release v0.1.0 para este aceite.

## 2. Resolução e frequência

- [x] Exibir os pares resolução/Hz anunciados por saída em um seletor separado da escala. A prévia usa o tamanho lógico do modo proposto; a transação valida o ID do modo novamente antes de aplicar.
- [x] Aplicar e confirmar pelo mesmo fluxo de snapshot e watchdog. Verificar o ID de modo lido após a escrita XRandR, inclusive em mudanças de Hz com a mesma resolução. Validar confirmação, reversão e desconexão em backend simulado.
- [ ] **Aceite físico de modo/Hz:** com autorização, no painel interno ou em monitor externo compatível, registrar modo, Hz, posição e escala antes e depois; testar confirmação e restauração por timeout. A enumeração em hardware não substitui a escrita.

## 3. Brilho de monitor externo por DDC/CI

- [x] Identificar compatibilidade pela leitura do brilho (VCP 0x10) e mostrar mensagens distintas para recurso indisponível e falta de permissão. O `ddcutil` é opcional; a consulta ocorre ao clicar em **Ler brilho**.
- [x] Exercitar leitura, escrita e releitura em barramento simulado. O comando **Alterar brilho** é independente de **Aplicar** escala e modo; se a identidade do monitor mudar antes do clique, a escrita é bloqueada.
- [ ] Em monitor compatível, ler, alterar e reler o brilho; em outro sem DDC/CI, manter escala e demais controles utilizáveis.

**Evidência (11/12/2026):** `testBrightnessUsesSelectedBusAndVerifiesWrites` simulou leitura de 40/200, escrita de 120, releitura de 120/200 e troca do EDID antes de outra escrita. Build de desenvolvimento e 5/5 suítes CTest aprovadas. O aceite físico segue pendente: sem monitor externo disponível e sem `ddcutil` instalado.

## 4. Atalhos globais

- [x] **Ctrl+Shift+F12** mostra a janela do DScale enquanto ele está em execução. A preferência é desativada por padrão. Em Deepin 25/X11, `testGlobalShortcutRegistration` confirmou registro, recusa do segundo registro e liberação para outro cliente após desativar.
- [x] No X11 isolado (Xvfb), `testGlobalShortcutRaisesHiddenWindow` acionou a combinação com `xdotool` e verificou que a janela oculta voltou a ficar visível sem iniciar transação de display.

**Evidência (11/12/2026):** build CMake e 6/6 suítes CTest aprovadas. O teste na sessão Deepin real exercitou somente o registro e a liberação; as teclas foram enviadas apenas ao servidor de testes.

## 5. Perfis por aplicativo — avaliação

**Adiado.** Retomar pela avaliação de benefício.

- [ ] Avaliar se o benefício justifica as trocas de configuração ao alternar janelas. Decidir e registrar se o recurso segue ou é descartado.
- [ ] Se aprovado, testar adesão explícita, precedência sobre perfis por topologia e retorno ao estado anterior sem alternância em loop.

## 6. Wayland/Treeland — investigação de backend

**Adiado.** O bloqueio de escrita via XWayland continua em vigor.

- [ ] Identificar protocolo e permissões do compositor alvo; demonstrar primeiro a leitura de saídas e capacidades em sessão separada.
- [ ] Só oferecer escrita após provar aplicação, confirmação e restauração nesse backend. Manter o bloqueio de escrita XRandR em XWayland.

## 7. Plugin do dock

- [x] API verificada no Deepin 25 com `dde-shell` 2.0.61.1: applet Qt 6 (`DAppletFactory`), pacote QML filho de `org.deepin.ds.dock`. O botão abre o DScale em um clique, mesmo com a bandeja recolhida; a bandeja conserva seu menu de ações.
- [x] O botão usa a entrada normal `dscale`: inicia a GUI ou ativa a instância existente via IPC. Aplicar e reverter continuam a cargo da janela e do watchdog. O build padrão dispensa o plugin e o SDK.

**Evidência (11/12/2026):** SDK oficial extraído em diretório temporário, sem instalação. O `dde-shell --list` reconheceu o applet sob o dock. Com `dde-shell` real em Xvfb e D-Bus isolado, um clique de mouse no botão abriu uma janela DScale. Separadamente, `test_dock_activation` carregou a fábrica do plugin e verificou o pedido de ativação recebido por uma instância primária. CTest: **7/7** com o plugin e **6/6** sem ele. Não foi instalado nem carregado no dock da sessão de trabalho.

## 8. Integração com a Central de Controle — eventual

- [x] No Deepin 25, `dde-control-center` 6.1.113 expõe a fábrica `dccV25::DccFactory` e carrega módulos QML de `plugins_v1.1`. Decisão: oferecer uma página opcional **Sistema → DScale**, somente para consulta e abertura do aplicativo. O SDK não é dependência do build padrão.
- [x] Validar instalação e remoção independentes. `test_control_center_page` instala apenas o componente em uma árvore temporária. A Central real lista `system/dscale/monitorStatus`, abre a página e executa `dscale --status` em Xvfb/D-Bus isolados. Após a remoção, a Central continua listando um módulo nativo e a CLI continua consultando o estado.

**Limite do aceite:** validação do componente CMake em ambiente isolado; não foi instalado um pacote na Central da sessão do usuário.

## Histórico de execução

| Data | Entrega | Evidência e resultado |
|---|---|---|
| 11/12/2026 | 0 — ambiente e pacote | Sessão X11; `xrandr --listactivemonitors` mostrou somente `eDP-1`. `apt-get -s install ./dist/dscale_0.1.0-1_amd64.deb` resolveu `dscale 0.1.0-1 amd64`: 1 instalação proposta, 0 remoções. Não instalou o pacote. Os três testes físicos continuam abertos. |
| 11/12/2026 | 1 — regressão de geometria | Em `tests/test_layout_planner.cpp`, snapshot de referência com HDMI a 90%, deslocamento vertical de 6 px e painel interno a 115%. O teste fornece ao planejador uma disposição invertida e verifica retângulos originais, escalas, IDs de modo e framebuffer de destino. `cmake --build build -j4` e `ctest --test-dir build --output-on-failure`: **5/5 suítes aprovadas**. É evidência do plano de restauração, não do gesto de arraste ou de escrita no display real. |
| 11/12/2026 | 1 — arraste, teclado e transação | `test_ui_desktop` exercitou arrastar, descartar, reposicionar pelo teclado e aplicar com confirmação em backend simulado: HDMI a `(1670,6)` e painel a `(0,0)`, escalas 90/115 preservadas. `test_rollback_transaction` aplicou escala e posição juntas, testou timeout, falha parcial e hotplug. Build CMake e **5/5 suítes CTest aprovadas**. A leitura `xrandr --listactivemonitors` listou apenas `eDP-1`; não houve escrita no display real. |
| 11/12/2026 | 2 — modos e frequências | `./build/dscale --status --json` leu 78 modos em `eDP-1`; `xrandr --query` listou 1920×1200 a 60,00, 59,95 e 48,00 Hz. No backend simulado, a GUI confirmou 60→48 Hz sem mover a tela, propôs 1600×900 e reverteu para 1920×1200 a 48 Hz, preservando posição e escala de 115%. Um teste separado verificou recuperação do modo do painel após desconectar a outra saída durante a confirmação. Build CMake e **5/5 suítes CTest aprovadas**. Nenhuma alteração física aplicada. |
