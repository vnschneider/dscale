# Identidade e experiência visual

DScale — Suas telas. Sua escala.

Identidade aprovada conceitualmente: ícone azul em gradiente, dois monitores sobrepostos com contornos brancos e pequenos marcadores de escala. Ver `assets/dscale-conceito.svg`. A partir do conceito base, o projeto inclui variantes monocromáticas de bandeja (temas claro e escuro) e ícones nos tamanhos padrão de distribuição (`16×16` a `512×512` e SVG escalável).

## Linguagem Deepin
Usar DTK nativo quando disponível, seguir paleta/tema claro e escuro e cor de destaque do sistema. Janela com cabeçalho limpo, cartões arredondados, espaçamentos generosos, hierarquia de texto clara e ícones consistentes. Evitar aparência Tkinter, CSS artificial em excesso e webviews. Não fixar fundo azul de todos os controles; azul do ícone é identidade, o restante deve acompanhar o tema. Acessibilidade por teclado, foco visível, contraste, leitores de tela quando suportados, textos pt-BR e Qt Linguist para tradução.

## Wireframe principal (proposta)
```text
┌───────────────────────────────────────────────┐
│ ◈ DScale                         ─ □ ×       │
│ Monitores                                     │
│ Personalize a escala de cada tela.             │
│ ┌──────────────────┐    ┌──────────────────┐ │
│ │ HDMI • 90%       │    │ eDP • 115% ★     │ │
│ │ 1600 × 900       │    │ 1920 × 1200      │ │
│ └──────────────────┘    └──────────────────┘ │
│ Monitor externo           ASUS VivoBook       │
│ ┌───────────────────────────────────────────┐ │
│ │ Tela integrada · eDP-1 · 60 Hz             │ │
│ │ Escala atual 115%   Escala proposta [115] │ │
│ │ 80% ─────────●───────────────────── 200% │ │
│ │ [90] [100] [105] [110] [115] [125] [150]  │ │
│ └───────────────────────────────────────────┘ │
│ Restaurar perfis de monitores conhecidos [ ]  │
│ [Restaurar padrão] [Cancelar]      [Aplicar]  │
└───────────────────────────────────────────────┘
```
Mostrar geometria lógica real proporcional, inclusive disposição vertical e mais de dois monitores. Seleção por clique e teclado. Identificar nome comercial quando disponível, conexão, modo/Hz, PPI, primária, estado e escala. Separar estado observado de alterações pendentes e de valores salvos. Slider + campo numérico e presets 80, 85, 90, 95, 100, 105, 110, 115, 120, 125, 130, 140, 150, 175, 200%; valores não são limite exclusivo. Expor explicação da transformação RandR sem poluir a interface. Reorganização por arrastar pode ser fase posterior.

## Bandeja
Menu nativo confiável primeiro (QSystemTrayIcon/StatusNotifierItem; verificar suporte do dock). Painel personalizado com sliders só após validação. Exemplo:
```text
DScale
  HDMI-1 — 90%       > 80 / 85 / ✓90 / 95 / 100 / 110 / Personalizar…
  eDP-1 — 115%       > 100 / 105 / 110 / ✓115 / 125 / 150 / Personalizar…
  Perfis             > Estação de trabalho / Leitura / Jogos
  Restaurar 100%
  Pausar automação
  Atualizar detecção
  Abrir configurações
  Sair
```
Menu acompanha monitores conectados e escala observada. Clique abre janela; fechar/minimizar para bandeja configurável. Ícone adequado ao tema. Se bandeja indisponível, não esconder janela sem meio de recuperá-la. Confirmação/reversão também se aplica às ações da bandeja.
