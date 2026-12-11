# Frente 1 — Análise Crítica, Pesquisa de Referências e Plano de Ação: Reformulação da Identidade Visual, UI/UX e Stack da Landing Page (`web/`)

**Data:** 2026-12-11  
**Status Geral da Frente 1:** `[~] Fase L1 concluída — Próxima etapa: Sprint 2 (Fases L2–L4)`  
**Escopo:** Evolução da presença web oficial do **DScale** (`https://dscale.fabitz.com.br`) no monorepo (`web/`), cobrindo auditoria forense da implementação atual, reposicionamento de identidade visual, benchmarking de referências, rearquitetura de stack frontend e roteiro de implementação verificável.  
**Decisões Aprovadas (2026-12-11):**
- `[x]` Stack unificada em `web/`: **TanStack Start / TanStack Router + Vite + Tailwind CSS v4 + Fumadocs MDX + Motion** em container único no Coolify.
- `[x]` Identidade visual **"Optical Calibration Instrument"** (`Calibration Dark #0B0F17` padrão + `Daylight Studio #F5F7FA` alternável).
- `[x]` **Padronização de Seletor de Idioma por Região (`BR` / `US` / `CN`):** junto às bandeiras (`br.svg`, `us.svg`, `cn.svg`), exibir apenas o identificador curto do país em 2 letras (**`BR`**, **`US`**, **`CN`** — e no menu expandido `BR · Português`, `US · English`, `CN · 简体中文`), eliminando códigos mistos como `pt-BR` ou `zh-CN` na UI visível (mantendo tags BCP-47 `pt-BR`, `en`, `zh-CN` apenas nos metadados HTML `lang` e `hreflang`).

**Integração com a Frente 2:** Este documento define a fundação visual, tipográfica e de roteamento (`TanStack`) sobre a qual o Portal Wiki (`/docs`) e o Painel de Suporte & Comunidade (`/support`) especificados no [Documento 14](14-ANALISE-E-PLANO-WIKI-DOCS-E-PAINEL-SUPORTE.md) serão construídos.

---

## 1. Diagnóstico Forense da Landing Page Atual (`web/`)

A página atual cumpriu o papel de primeira vitrine estática trilíngue (`/` em `pt-BR`, `/en/`, `/zh-cn/`) com instalador `install.sh` funcional no Coolify. Contudo, a inspeção automatizada em navegador real Chrome (`1440px`, `768px` e `390px`) combinada com a análise do bundle compilado (`web/dist/`) revelou gargalos estruturais de **identidade, UX, performance e escalabilidade**.

### 1.1 Métricas Reais Coletadas na Auditoria (`web/dist/`)

| Dimensão Auditada | Estado Medido Hoje | Problema / Impacto Direto |
|---|---|---|
| **Peso do Bundle CSS/JS** | `395 KB` CSS (`client-*.css`) + `798 KB` JS (`client-*.js` + `stylex-*.js`) = **`~1,19 MB`** | `@astryxdesign/core` foi importado apenas para `<Button>` e `<SegmentedControl>`, carregando 178 componentes não utilizados e runtime StyleX sem compilador, enquanto 95% do layout usa CSS manual (`site.css`). |
| **Escala Tipográfica** | **12 tamanhos distintos** (`13, 14, 15, 16, 19, 22, 24, 26, 35, 53, 61, 73 px`); corpo em **`14 px`** | Falta de hierarquia modular; texto corrido em `14 px` prejudica leitura técnica; blocos menores que `13 px` nos rótulos de dispositivos. |
| **Simulação Principal (Hero)** | Dois monitores desenhados em CSS exibindo a paisagem abstrata `tide.webp` com `transform: scale(1.15)` | **Falha semântica de UX:** dar zoom em uma ilustração de dunas/lua não demonstra o problema real que o DScale resolve (densidade de texto, tamanho físico de janelas entre painéis de `94 PPI` e `142 PPI`, área lógica `3448×1044` e travessia do cursor). |
| **Legibilidade do Produto Real** | Captura `dscale-light.webp` (`915×910`) comprimida dentro de moldura cinza `#e3edf6` | Textos reais da interface Qt6/DTK6 ficam reduzidos a ~7–8 px ilegíveis sem abrir a imagem bruta em nova aba. |
| **Coesão Cromática** | `#ffffff` + `#fafcff` + `#e3edf6` + verde-menta `#e2eeeb` (`aside.proof`) + azul-marinho `#142c49` (`#install`) | Cinco superfícies desconectadas em 3,5 dobras; o bloco verde-menta (`#e2eeeb`) destoa completamente tanto da marca DScale (`#65BAFF → #2056DC`) quanto do sistema Deepin 25. |
| **Comando de Instalação no Mobile (`390px`)** | `curl -fsSLo dscale-install.sh https://dscale.fabitz.com.br/install.sh && sh dscale-install.sh` | Quebra a URL ao meio (`.../insta` / `ll.sh`) em telas `390px` e fica escondido na 3ª dobra em vez de acessível imediatamente no Hero. |
| **Motion & Feedback Tátil** | **0 elementos** com transição de entrada/scroll; apenas `translateY(-2px)` em links | Página estática sem sensação de instrumento nativo vivo; ausência de coreografia espacial ao alternar escalas, modos ou temas. |
| **Roteamento & Escalabilidade** | Substituição manual de strings `<!--showcase-->` em 3 arquivos `index.html` no `vite.config.js` | Sem `TanStack Router` / `TanStack Start`; inviabiliza crescer de forma limpa para `/docs/*` (Wiki) e `/support/*` (Painel de Comunidade) com estado, busca `⌘K` e layouts compartilhados. |
| **Alinhamento com Expansão do Produto** | Descreve apenas o MVP `v0.1.0` (escala `80–200%`) | Já nasceu defasada frente ao [Plano de Expansão](12-PLANO-DE-EXPANSAO.md) em andamento no branch `dev` (arraste 2D de layout de monitores, seletor de resolução/Hz por saída, brilho externo DDC/CI VCP `0x10` e atalhos globais). |

---

## 2. Pesquisa de Referências Visuais e de UX

Para posicionar o DScale no mesmo patamar visual das melhores ferramentas nativas de desktop e utilitários de sistema modernos — fugindo tanto do visual corporativo genérico de SaaS ("AI slop" com ícones em quadradinhos coloridos, badges roxos e gradientes difusos) quanto de páginas Linux datadas dos anos 2000 — analisamos cinco referências de excelência:

| Referência | O que faz com maestria | O que absorveremos no DScale |
|---|---|---|
| **OrbStack** (`orbstack.dev`) | Comunica leveza nativa (`CPU ~0%`, memória mínima) com comparativos concretos, tipografia limpa e instalação imediata no topo. | Exibir métricas reais auditadas do DScale (**`0.00% CPU em repouso`**, **`~57 MiB RAM na bandeja`**, **`15 s` rollback fora de processo**) como prova concreta de engenharia C++20/Qt6 vs soluções pesadas. |
| **Ghostty** (`ghostty.org`) | Autenticidade nativa multiplataforma/Linux, minimalismo tipográfico radical, zero floreio corporativo, transição fluida entre vitrine e documentação técnica. | Tom direto e honesto de engenharia (declarando com transparência matemática como o `XFixed 16.16` do XRandR opera no X11 vs Wayland), cabeçalho enxuto integrando **Produto · Wiki Docs · Suporte · GitHub**. |
| **Raycast** (`raycast.com`) & **Linear** (`linear.app`) | O produto **é** o próprio Hero: superfícies escuras em camadas (`surface ladder`), bordas precisas de alto contraste, atalhos de teclado visíveis e demonstração interativa real logo na primeira tela. | Construir uma **Bancada Interativa de Calibração Dual-Monitor (`data-ui`)** fiel ao DTK 6 no Hero, onde o visitante interage com controles reais em vez de olhar para uma ilustração passiva. |
| **GNOME Apps / Loupe** (`apps.gnome.org`) & **Deepin 25 Flow Design** | Respeito à linguagem do ambiente desktop nativo, hierarquia clara entre instalar, inspecionar código-fonte/licença `GPL-3.0` e participar da comunidade. | Preservar a identidade dos controles **DTK 6** (raios de janela e cartões do Deepin 25, alternância autêntica entre tema Escuro e Claro do DDE) e o caráter comunitário aberto. |

---

## 3. Nova Direção de Identidade Visual: *"Optical Calibration Instrument"*

A ideia central (*The Idea*, seguindo a metodologia anti-slop `design-taste-frontend`) nasce diretamente do objeto físico e matemático que só o DScale manipula:

> **Conceito Diretor:** Na página do DScale, **o próprio framebuffer lógico X11 (`Screen 0`) e a relação física entre duas telas de PPIs diferentes (`94 PPI` externo vs. `142 PPI` notebook)** tornam-se a estrutura visual e o instrumento interativo da página.

### 3.1 Sistema Cromático (Dual-Theme Nativo: *Calibration Dark* & *Daylight Studio*)

Diferente da versão atual (que trava a página em branco gelo mesmo quando o sistema do usuário Linux está em Dark Mode), o novo sistema adota **tokens semânticos em degraus de tom sólidos** (sem `radial-gradient` decorativo, sem sombras difusas em elementos em repouso e sem o verde-menta `#e2eeeb` desconexo):

| Papel Semântico (`CSS Token`) | Modo Escuro Padrão (*Calibration Dark*) | Modo Claro (*Daylight Studio*) | Uso Estrito |
|---|---|---|---|
| `--bg-canvas` | `#0B0F17` | `#F5F7FA` | Fundo base da página |
| `--bg-surface-1` | `#121824` | `#FFFFFF` | Superfície de bancada / seções alternadas por tom |
| `--bg-surface-2` | `#1A2232` | `#EBF0F6` | Controles internos, barra de código e células ativas |
| `--ink-primary` | `#F1F5F9` | `#0F1B2D` | Títulos e texto corrido principal (contraste `> 13:1`) |
| `--ink-secondary` | `#94A3B8` | `#47586E` | Metadados técnicos e legendas (`>= 4.8:1` WCAG AA) |
| `--accent-cobalt` | `#3B82F6` (hover `#60A5FA`) | `#1D56D8` (hover `#1643B0`) | Cor de ação primária derivada do ícone oficial DScale |
| `--signal-watchdog` | `#F59E0B` | `#C27803` | Indicador semântico exclusivo do countdown de 15 s do `dscale-watchdog` |
| `--signal-verified` | `#10B981` | `#0E8A5F` | Checksum SHA-256 verificado / status X11 ativo |

### 3.2 Sistema Tipográfico Estrito (5 Degraus, 2 Famílias + CJK)

Eliminamos a dispersão de 12 tamanhos de fonte por uma escala enxuta de **5 degraus rigorosos**:
- **Família Sans (Display & Corpo):** `Plus Jakarta Sans` ou `Inter Variable` (com fallback `Noto Sans SC` para `简体中文` e `system-ui`), garantindo excelente legibilidade tanto em títulos curtos quanto na documentação Wiki.
- **Família Mono (Código, CLI, Matrizes `XFixed` e EDID):** `JetBrains Mono` — usada **exclusivamente** dentro de `<pre>/<code>`, leituras numéricas tabulares (`tabular-nums`) de matrizes/resoluções e teclas de atalho.
- **5 Degraus Únicos:**
  1. `--text-display`: `clamp(2.6rem, 4.8vw, 4.4rem)` · `line-height: 1.02` · `letter-spacing: -0.04em` (máximo 2 linhas em qualquer viewport!).
  2. `--text-h2`: `clamp(1.85rem, 3vw, 2.65rem)` · `line-height: 1.08` · `letter-spacing: -0.03em`.
  3. `--text-lead`: `clamp(1.125rem, 1.35vw, 1.25rem)` · `line-height: 1.5`.
  4. `--text-body`: `1.0625rem` (`17px`) · `line-height: 1.6` · medida máxima `62ch` (corrige o corpo de `14px` atual).
  5. `--text-meta`: `0.875rem` (`14px`) · `line-height: 1.4` (nenhum texto legível abaixo de `13px`).

### 3.3 Evolução dos Ativos de Marca
- **Logotipo Principal (`dscale.svg`):** Mantém a geometria icônica aprovada (dois monitores sobrepostos com marcadores de canto de escala), refinando o alinhamento óptico para funcionar em `16px` (favicon/nav), `36px` (header) e versão monocromática vetorial no rodapé.
- **Fragmentos Reais de UI (`data-ui`) em vez de Capturas Encolhidas:** Em vez de depender apenas de um `.webp` estático reduzido onde os textos viram borrões, os recortes de demonstração (mapa proporcional de monitores, seletor de escala/Hz/DDC e modal de confirmação de 15 s) são renderizados em **HTML/CSS fiel ao DTK 6 em tamanho real (`1:1`) e traduzidos dinamicamente em `pt-BR`, `en` e `zh-CN`**, acompanhados de galeria lightbox opcional das capturas reais em alta definição do Deepin 25!

---

## 4. Avaliação Comparativa de Stack Frontend (`web/`)

O requisito central é manter o **ecossistema TanStack + Vite** dentro do monorepo, rodando com máxima leveza no servidor **Coolify** (`https://dscale.fabitz.com.br`) e servindo como base unificada para **Landing Page + Wiki Docs + Painel de Suporte**.

| Critério | Stack Atual (`Vite MPA manual + Astryx + site.css`) | Opção A: `Vite + TanStack Router (SPA) + Tailwind v4` | **Opção B (Recomendada): `TanStack Start (Vite) + Tailwind v4 + Motion`** |
|---|---|---|---|
| **Tamanho de Bundle Inicial (Landing)** | `~1.190 KB` brutos (`395 KB` CSS + `798 KB` JS) | `~165 KB` brutos (`~52 KB` gzip) | **`~170 KB` brutos (`~55 KB` gzip) + HTML pré-renderizado instantâneo** |
| **SEO, OpenGraph & `hreflang` (`pt-BR`, `en`, `zh-CN`)** | Script manual `transformIndexHtml` para 3 páginas fixas | Exige plugin extra de prerender para cada rota de doc | **Nativo (SSG/SSR por rota com `head()` tipado em todas as páginas da Landing, Wiki e Suporte)** |
| **Integração com Wiki Docs (Fumadocs)** | Incompatível sem reescrever roteador e remover `astryx.css` | Parcial (apenas cliente) | **Oficial de 1ª classe (`fumadocs-mdx/vite` + `fumadocs-ui/provider/tanstack`)** |
| **Suporte a API / Backend do Painel de Suporte** | Nenhum (apenas Nginx estático) | Exige segundo container/serviço separado | **Server Functions nativas no mesmo container Node 24 no Coolify** (proxy GitHub App, triagem `--diagnose`, rate-limit) |
| **Compartilhamento de Estado Interativo** | `@tanstack/store` isolado | `@tanstack/router` search params + `@tanstack/store` | **`@tanstack/router` (URL state compartilhável, ex: `?hdmi=90&edp=115`) + `@tanstack/store` + `@tanstack/query`** |

### Decisão Técnica Recomendada para a Stack
1. **Substituir `@astryxdesign/core` (`395 KB` CSS + StyleX runtime) por `Tailwind CSS v4` (`@tailwindcss/vite`) + Primitivos Acessíveis Headless (Radix UI / Base UI) + Design Tokens CSS próprios do DScale:**
   - Elimina **mais de `1 MB`** de CSS/JS não utilizado logo no primeiro carregamento.
   - Evita conflitos de CSS Reset com o **Fumadocs** (que também utiliza Tailwind CSS v4 nativamente), garantindo 100% de consistência visual entre Landing, Wiki e Painel de Suporte.
   - Mantém acessibilidade WAI-ARIA completa por teclado (`SegmentedControl`, `Tabs`, `Dialog`, `Slider`, `Tooltip`, `CommandPalette ⌘K`).
2. **Adotar `TanStack Start` (sobre Vite + `TanStack Router` + `TanStack Store` + `TanStack Query`):**
   - Pré-renderiza estaticamente (SSG) a Landing Page trilíngue (`/`, `/en`, `/zh-cn`) e todas as páginas da Wiki (`/docs/...`) para performance de CDN/cache imediata e pontuação máxima no Lighthouse, enquanto habilita rotas dinâmicas e *Server Functions* para o Painel de Suporte (`/support`) no mesmo `Dockerfile` do Coolify!
3. **Camada de Motion Leve (`motion/react` + CSS View/Transform Transitions):**
   - Coreografia baseada exclusivamente em `transform` e `opacity` (`60 fps`), respeitando `prefers-reduced-motion: reduce`.

---

## 5. Nova Arquitetura de Informação e UX da Landing Page

Cada seção possui um formato composicional distinto do vizinho (zero grade repetitiva de cartões com ícones) e conduz o visitante pela jornada real de decisão:

```mermaid
flowchart TD
    Nav["1. Masthead Enxuto: Marca DScale · Produto · Wiki Docs · Suporte · Busca ⌘K · Idioma · GitHub"]
    Hero["2. Hero Assimétrico + One-Line Installer imediato + Bancada Interativa Dual-Monitor X11 (Live Thing)"]
    Metrics["3. Faixa Sólida de Engenharia Real: 0.00% CPU · ~57 MiB RAM · 15s Watchdog · Deepin 25 Solid OK"]
    Capabilities["4. Showcase Interativo das Capacidades (Escala XFixed · Arranjo 2D · Modo/Hz · Brilho DDC/CI)"]
    Safety["5. Demonstração Viva de Segurança Transacional: Simulador do dscale-watchdog (15s / Crash Recovery)"]
    Install["6. Central de Instalação & Verificação: Script sh auditável + .deb direto + Checksum SHA-256 + CLI"]
    Ecosystem["7. Ponte para Wiki Técnica, Matriz de Hardware da Comunidade & Rodapé Tipográfico de Marca"]

    Nav --> Hero --> Metrics --> Capabilities --> Safety --> Install --> Ecosystem
```

### Detalhamento da Experiência Interativa Principal (*"The One Live Thing"* no Hero)
Em vez da imagem estática `tide.webp`, o Hero apresenta a **Bancada de Calibração X11 Interativa**:
- O visitante vê lado a lado um **Monitor Externo `HDMI-1` (`1600×900 · 20" · 94 PPI`)** e a **Tela Integrada `eDP-1` (`1920×1200 · 16" · 142 PPI ★`)** exibindo janelas reais (um terminal com código e uma janela DTK do Deepin).
- Em `100% / 100%` (padrão X11 sem DScale), o visitante **vê imediatamente o problema real**: elementos enormes e pouco espaço útil no monitor externo de `94 PPI`, e fontes minúsculas no painel `142 PPI` do notebook.
- Ao deslizar os sliders (ou clicar no preset `Estação de Trabalho: 90% / 115%` ou arrastar o `HDMI-1` da esquerda para a direita):
  1. A densidade visual das janelas dentro de cada tela se equilibra fisicamente em tempo real;
  2. Um painel técnico compacto abaixo exibe a matemática exata calculada pelo motor do DScale: **Framebuffer Xorg `3448 × 1044`**, matriz `XFixed` `1.111099` (`1778×1000+0+6`) e `0.869553` (`1670×1044+1778+0`), e comando CLI equivalente (`dscale --set HDMI-1 90 --set eDP-1 115`) pronto para copiar!
  3. O estado da bancada reflete na URL via `TanStack Router` search params (`?hdmi=90&edp=115`), permitindo que usuários compartilhem links de setups específicos!

### Melhorias de UX no Fluxo de Instalação via `sh` (`public/install.sh`)
- **Na primeira dobra (Hero):** bloco de comando compacto de 1 clique para copiar (`curl -fsSL https://dscale.fabitz.com.br/install.sh | sh` com toggle para modo auditável em 2 etapas `curl -fsSLo dscale-install.sh ... && less dscale-install.sh && sh dscale-install.sh`), sem quebrar URLs no meio da palavra em `390px` (`overflow-x: auto` limpo com fonte `13.5px` tabular).
- **Evolução do `install.sh`:**
  - Suporte a mensagens claras em `pt-BR`/`en`/`zh-CN` conforme `LANG`;
  - Verificação explícita de sessão (`XDG_SESSION_TYPE`), arquitetura `amd64`, Deepin 25 (`crimson`), integridade `SHA-256` e status do **Deepin Solid** (informando ao usuário que a instalação usa o adaptador oficial do APT sem desativar o Solid);
  - Suporte opcional a flags `--version`, `--dry-run` e `--uninstall-help`.

---

## 6. Plano de Ação Executável & Checklist de Progresso — Frente 1 (Landing Page & Identidade)

Legenda de status: `[x]` Concluído · `[~]` Em andamento · `[ ]` Pendente

### `[x]` Fase L1 — Fundação TanStack, Design Tokens & Masthead Global *(Sprint 1 — Concluída)*
- `[x]` **L1.1** Migrar `web/` para **TanStack + Vite + Tailwind CSS v4**, removendo `@astryxdesign/core` e `@astryxdesign/theme-neutral` (CSS reduzido de `395 KB` para `25 KB` bruto / `5.80 KB` gzip).
- `[x]` **L1.2** Implementar sistema de Design Tokens CSS semânticos (`Calibration Dark #0B0F17` padrão + `Daylight Studio #F5F7FA` com alternância persistida) e escala tipográfica estrita de 5 degraus (`Inter` / `Plus Jakarta Sans` + `JetBrains Mono` + fallback `Noto Sans SC`).
- `[x]` **L1.3** Implementar i18n tipado trilíngue com **identificadores visuais curtos por país junto às bandeiras (`BR`, `US`, `CN`)**, preservando atributos SEO/BCP-47 (`pt-BR`, `en`, `zh-CN`), `hreflang`, `canonical`, OpenGraph, JSON-LD, `robots.txt` e `sitemap.xml` para `https://dscale.fabitz.com.br` (24 rotas pré-renderizadas + aliases `/br`, `/us`, `/cn`).
- `[x]` **L1.4** Construir o **Masthead Global Compartilhado** (`DScale · Produto · Wiki Docs · Suporte · Busca ⌘K · Tema · Seletor [Bandeira + BR/US/CN] · GitHub`) com preservação da subpágina atual ao trocar de região e Rodapé institucional unificado.
- **Critério de Aceite (Gate L1):** `[x] Validado` — Build limpo sem avisos de chunk, CSS `5.80 KB` gzip, chunk principal da aplicação `25.29 KB` gzip, seletor `BR / US / CN` funcional em desktop e mobile, metadados SEO preservados.

### `[ ]` Fase L2 — Hero & Bancada Interativa X11 (`data-ui`) *(Sprint 2)*
- `[ ]` **L2.1** Construir Hero assimétrico com título conciso (`<= 2 linhas` em `BR`, `US` e `CN`) e barra imediata de instalação `sh` na primeira dobra (1 clique para copiar + toggle de inspeção auditável em 2 passos, sem quebra de URL em `390px`).
- `[ ]` **L2.2** Implementar a **Bancada Interativa Dual-Monitor X11** (`HDMI-1 1600×900 94 PPI` + `eDP-1 1920×1200 142 PPI ★`) com janelas reais em escala física, cálculo ao vivo de `XFixed 16.16`, geometria de `Screen 0` e comando `dscale --set` sincronizado via `@tanstack/store` + URL search params (`?hdmi=90&edp=115`).
- **Critério de Aceite (Gate L2):** Operação fluida por mouse, toque (`390px`) e teclado (`Tab`/setas), com renderização inicial pré-populando estado padrão `90% / 115%`.

### `[ ]` Fase L3 — Seções de Produto, Simulador Watchdog & `install.sh` v2 *(Sprint 2)*
- `[ ]` **L3.1** Implementar faixa sólida de métricas auditadas (`0.00% CPU`, `~57 MiB RAM`, `15 s Watchdog`, `Deepin 25 Solid OK`).
- `[ ]` **L3.2** Implementar showcase interativo das capacidades (Escala `XFixed`, Arranjo 2D com snap, Modo/Hz por saída e Brilho Externo DDC/CI `VCP 0x10`) + modal lightbox das capturas reais DTK6.
- `[ ]` **L3.3** Construir simulador interativo do `dscale-watchdog` (contagem regressiva real de 15 s, confirmação, reversão por `Esc` e simulação de falha de processo).
- `[ ]` **L3.4** Evoluir `public/install.sh` v2 (detecção `LANG`, verificação de sessão X11, arquitetura `amd64`, SHA-256, compatibilidade explícita com Deepin Solid e flags `--dry-run` / `--uninstall-help`).
- **Critério de Aceite (Gate L3):** Contraste `>= 4.5:1` nos modos escuro e claro; zero scroll horizontal em `390px`, `768px` e `1440px` nos 3 idiomas (`BR`, `US`, `CN`); `sh -n public/install.sh` aprovado.

### `[ ]` Fase L4 — Camada de Motion, Auditoria Browser & Deploy Coolify *(Sprint 2)*
- `[ ]` **L4.1** Adicionar coreografia `transform/opacity` (`motion/react` + CSS transitions) respeitando `prefers-reduced-motion: reduce`.
- `[ ]` **L4.2** Executar `lint.mjs` e `inspect.mjs` em Chrome real nas larguras `1440px`, `768px` e `390px` até atingir **`0 FAIL`**.
- **Critério de Aceite (Gate L4):** `0 FAIL` no inspetor visual, container Docker validado localmente na porta `80` para o Coolify.
