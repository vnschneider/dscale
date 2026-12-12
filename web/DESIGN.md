# DESIGN.md — DScale Web Design System

> **Fontes de Referência Extraídas (`awesome-design-md` & Benchmark Visual Real):**
> - **Linear (`linear.app`)** — Escada de superfície em grafite puro neutro (`#08090A → #0F1012 → #151619`), ausência total de azul-ardósia (`slate`) genérico do Tailwind, tipografia com tracking negativo medido, janelas reais do produto emolduradas em *double-bezel* escuro.
> - **Raycast (`raycast.com`)** — Botão primário universal em pílula/cápsula clara (`#F4F4F6` com texto `#09090B`), navegação silenciosa sem caixas contornando cada ícone, `1px` hairline neutra (`rgba(255,255,255,0.08)`), ritmo generoso de seção (`96px–128px`).
> - **Lunar (`lunar.fyi`) & Apple Display (`apple.com`)** — Hardware real em iluminação de estúdio (alumínio anodizado, vidro óptico, luz calibrada de painel sobre fundo escuro contínuo) em vez de "monitores falsos desenhados com `<div>` e texto CSS".
> - **Mintlify (`mintlify.com`) & Zed (`zed.dev`)** — Arquitetura de documentação Wiki em 3 colunas abertas sobre o próprio canvas (sem encaixotar sidebar, artigo e TOC dentro de 3 cartões separados com bordas pesadas).

---

## 1. Atmosfera Visual & Direção (*Direction*)

- **Produto:** Utilitário nativo C++20 / Qt 6 / DTK 6 para calibrar escala individual, topologia e brilho de monitores no Deepin 25 (X11).
- **Caráter:** *Calmo, usinado, exato.* (Sem estética gamer/neon, sem SaaS genérico azul-roxo).
- **Mundo Físico:** Estúdio escuro de calibração óptica — alumínio anodizado fosco, vidro de display antirreflexo, luz suave emitida por duas telas reais lado a lado.
- **Regra de Ouro (*Unslop*):** **Cromo silencioso + 1 elemento visual rico por dobra.** Navegação, textos e botões usam exclusivamente a rampa neutra grafite e um CTA claro de alto contraste; toda a riqueza cromática e material vem dos **assets de estúdio renderizados** e das **capturas nativas reais do aplicativo DTK 6**.

---

## 2. Calibração de Cores (Rampa Grafite Neutra — Zero "Tailwind Slate Soup")

O erro clássico de *AI slop* é tingir todas as superfícies escuras de azul-marinho/ardósia (`#0B0F17`, `#121824`, `#1A2232`) com botões `bg-blue-600`. O DScale adota uma **rampa grafite/obsidiana estritamente neutra**:

### Tema Padrão: *Studio Obsidian* (`data-theme="dark"`)
- **Canvas Principal (`--bg-canvas`):** `#07080A` — Fundo contínuo da página; imagens de estúdio do Hero fundem suas bordas exatamente neste hex.
- **Superfície Nível 1 (`--bg-surface-1`):** `#0E0F12` — Painéis discretos, blocos de código Shiki e moldura externa de janelas.
- **Superfície Elevada (`--bg-surface-2`):** `#16171B` — Hover de linhas, abas ativas, pílulas de tecla (`kbd`) e controles segmentados.
- **Superfície Flutuante (`--bg-elevated`):** `#1C1D22` — Menu suspenso de idioma (`BR / US / CN`) e paleta de busca `⌘K`.
- **Hairline Silenciosa (`--border-subtle`):** `rgba(255, 255, 255, 0.08)` — Usada com parcimônia; nunca empilhar caixas dentro de caixas.
- **Hairline Forte (`--border-strong`):** `rgba(255, 255, 255, 0.15)` — Apenas foco/hover e moldura de janela do produto.
- **Tinta Primária (`--ink-primary`):** `#F4F4F6` — Títulos e leitura principal.
- **Tinta Secundária (`--ink-secondary`):** `#A1A1AA` — Subtítulos e parágrafos de apoio.
- **Tinta Muted (`--ink-muted`):** `#71717A` — Metadados, legendas e ícones inativos.
- **CTA Primário (`--cta-bg` / `--cta-ink`):** `#F4F4F6` (hover `#FFFFFF`) com texto `#09090B` — Inspirado em Linear e Raycast; elimina botões azuis gritantes competindo com o visual do produto.
- **Acento Único da Marca (`--accent-cobalt`):** `#57A6FF` (dark) / `#0066CC` (light) — Reservado para seleção ativa na Wiki, links inline e indicador do monitor primário; cobre **menos de 3% da tela**.
- **Sinais Semânticos Pontuais:**
  - `--signal-watchdog`: `#F59E0B` (exclusivo para o estado de contagem regressiva de 15 s)
  - `--signal-verified`: `#34D399` (exclusivo para status verificado / SHA-256 / Solid OK)

### Tema Alternativo: *Paper Studio* (`data-theme="light"`)
- **Canvas Principal (`--bg-canvas`):** `#FAFAFA`
- **Superfície Nível 1 (`--bg-surface-1`):** `#FFFFFF`
- **Superfície Elevada (`--bg-surface-2`):** `#F2F2F4`
- **Hairline Silenciosa (`--border-subtle`):** `rgba(0, 0, 0, 0.08)`
- **Tinta Primária / Secundária / Muted:** `#111113` / `#52525B` / `#71717A`
- **CTA Primário:** `#111113` com texto `#FFFFFF`

---

## 3. Arquitetura Tipográfica

- **Família de Interface & Display:** `'Plus Jakarta Sans'` ou `'Geist'` (carregada via `@fontsource` / WOFF2 local, com fallback `'Noto Sans SC'` para `CN`), **banindo o visual padrão sem ajuste**.
- **Família Monoespaçada:** `'Geist Mono'` ou `'JetBrains Mono'` — **estritamente restrita** a comandos de terminal (`<code>`, `<pre>`), teclas (`<kbd>`) e valores numéricos de matriz/resolução.
- **Pesos Controlados (400, 500, 600):** Proibido peso `700–900` gritante em subtítulos e cartões. Hierarquia vem de tamanho, espaço negativo e contraste de tinta (`#F4F4F6` vs `#A1A1AA`).
- **Escala:**
  - **Hero Display (`h1`):** `clamp(2.5rem, 4.6vw, 4.25rem)` · peso `600` · `line-height: 1.05` · `letter-spacing: -0.032em` · máx. 2 linhas, sem ponto final.
  - **Section Heading (`h2`):** `clamp(1.75rem, 2.8vw, 2.5rem)` · peso `600` · `line-height: 1.12` · `letter-spacing: -0.024em`.
  - **Feature Title (`h3`):** `1.25rem` (`20px`) · peso `500` · `line-height: 1.3`.
  - **Body / Prose:** `1rem`–`1.0625rem` (`16px–17px`) · peso `400` · `line-height: 1.65` · largura máx. `62ch`.
  - **Caption / Meta:** `0.8125rem`–`0.875rem` (`13px–14px`) · `letter-spacing: 0` (proibido `UPPERCASE` com `tracking-widest` em todo rótulo).

---

## 4. Geometria de Componentes & Interações de Referência

### 4.1 Masthead Flutuante Silencioso (Padrão Raycast / Linear)
- Barra superior limpa de `56px` de altura sobre `--bg-canvas` com `backdrop-blur-md` suave ao rolar.
- **Sem caixas empilhadas:** Links (`Produto`, `Wiki`, `Suporte`), botão de tema, seletor **`[🇧🇷] BR`** / **`[🇺🇸] US`** / **`[🇨🇳] CN`** e link do GitHub aparecem como itens *ghost* silenciosos (sem `1px border` individual ao redor de cada um!), ganhando fundo `--bg-surface-2` apenas no `:hover` ou estado ativo. Apenas a busca `⌘K` ou o CTA principal recebe contorno sutil.

### 4.2 Composição do Hero (Cena de Estúdio + Janela Nativa Real)
- **Proibido** desenhar monitores falsos com `<div>` e texto CSS simulando telas!
- **Estrutura em 2 Atos Conectados (Padrão Linear / Unslop Scene Hero):**
  1. **Topo Assimétrico sobre Cena Escura:** Texto calmo à esquerda (`h1` curto + 1 parágrafo conciso + 1 CTA primário claro `Instalar no Deepin` + 1 comando copiável minimalista em linha única discreta) contrabalançado pela **arte/renderização de estúdio (`hero-dual-display.webp`)** cujas bordas se dissolvem em `#07080A` via máscara suave (`mask-image`).
  2. **Produto Real Emergindo com *Double-Bezel* (`Doppelrand`):** Logo abaixo da dobra inicial, a **captura real de alta definição do DScale no Deepin 25 (`dscale-dark.webp` / `dscale-light.webp`)** repousa dentro de uma bandeja *double-bezel* usinada (`outer shell` `rounded-[20px] p-2 bg-white/[0.03] ring-1 ring-white/[0.08]` + `inner frame` `rounded-[14px] overflow-hidden` com `inset 0 1px 0 rgba(255,255,255,0.10)`), com o diálogo real `confirm.webp` sobreposto com profundidade natural ao alternar para a aba de segurança!

### 4.3 Ritmo das Seções da Landing (Zero Grade de 3/4 Cartões Iguais)
1. **Hero Scene + Double-Bezel App Frame** (o produto real em tamanho legível + alternador suave Dark/Light da captura real).
2. **Faixa Tipográfica Limpa de Fatos Reais (Sem Ícones Decorativos nem Caixas):** `0.00% CPU em repouso` · `57 MiB na bandeja` · `15 s rollback fora de processo` · `Deepin 25 Solid compatível` — separados apenas por espaço amplo (`py-20`), números grandes tabulares em `#F4F4F6` e legenda curta em `#71717A`.
3. **Showcase Editorial Assimétrico em Zig-Zag (2 Momentos Visuais com Assets Reais):**
   - *Bloco A (Óptica X11 & Densidade por Tela):* Texto explicativo conciso à esquerda + `asset-optical-grid.webp` à direita mostrando visualmente a calibração de densidade `94 PPI` vs `142 PPI` e nota honesta sobre `XFixed 16.16`.
   - *Bloco B (Segurança Transacional `dscale-watchdog` & Controle Físico DDC/CI):* `asset-watchdog-shield.webp` / `confirm.webp` + `asset-ddc-brightness.webp` em layout assimétrico (`7 colunas + 5 colunas`, nunca 3 cartões iguais).
4. **Bloco Final de Instalação Terminal Limpo:** Um único terminal minimalista estilo Warp/Raycast com `curl -fsSL https://dscale.fabitz.com.br/install.sh | sh`, link direto para inspecionar `install.sh` e download `.deb`.

### 4.4 Layout da Wiki (`/docs`) — Padrão Mintlify / Linear Docs
- **Remover as 3 caixas com borda:** Em vez de prender Sidebar, Artigo e TOC dentro de 3 cartões `rounded-xl border`, a Wiki usa um **canvas aberto contínuo**:
  - Sidebar esquerda limpa (`240px`) com indicador vertical fino (`2px`) no item ativo;
  - Coluna central de leitura (`max-w-[68ch]`) respirando diretamente sobre `#07080A` / `#FAFAFA`;
  - TOC direito (`200px`) minimalista acompanhando a rolagem.

### 4.5 Coreografia de Motion
- Uma única curva física em todo o site: `cubic-bezier(0.22, 1, 0.36, 1)`.
- Entrada suave no carregamento (`opacity: 0; transform: translateY(10px)` → `1 / 0` em `380ms` com stagger de `50ms` em até 4 elementos).
- Feedback tátil discreto em botões (`active:scale-[0.98]` em `140ms`). Zero loops infinitos, zero `animate-pulse` decorativo, zero parallax pesado.

---

## 5. Lista Explícita de Padrões Banidos (*Anti-Slop Enforcement*)

1. **PROIBIDO** desenhar monitores, notebooks ou janelas falsas com caixas CSS e texto simulado.
2. **PROIBIDO** fundo azul-marinho/slate (`#0B0F17`, `#0F172A`, `#1E293B`) e botões primários `bg-blue-600` gritantes.
3. **PROIBIDO** envolver cada link ou ícone da barra de navegação em sua própria caixinha com borda (`border rounded-md`).
4. **PROIBIDO** grades simétricas de 3 ou 4 cartões com ícones coloridos da Lucide no topo de cada cartão.
5. **PROIBIDO** encaixotar a página da Wiki dentro de múltiplos cartões aninhados.
6. **PROIBIDO** emojis (`★`, `✨`, `🚀`), glows neon, texto com gradiente ou `UPPERCASE` com espaçamento exagerado em subtítulos.
7. **PROIBIDO** códigos mistos de idioma na UI (`pt-BR`, `zh-CN`); manter estritamente **`[🇧🇷] BR`**, **`[🇺🇸] US`**, **`[🇨🇳] CN`**.
