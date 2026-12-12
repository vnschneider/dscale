# Frente 2 — Análise Arquitetural, Pesquisa de Referências e Plano de Ação: Portal de Documentação (Wiki) & Painel de Suporte e Comunidade

**Data:** 2026-12-11  
**Status Geral da Frente 2:** `[~] Fases W1 + Fórum Comunitário Indexável (SEO/SSR) + Open-Source Sync concluídas`  
**Escopo:** Concepção funcional, pesquisa de referências, definição de stack e plano de implementação de duas novas áreas integradas à plataforma web do **DScale** (`https://dscale.fabitz.com.br` no monorepo `web/`):
1. **Portal de Documentação Técnica Estilo Wiki Avançada (`/docs`)** — trilíngue com identificação visual limpa por bandeira + código curto de país (**`BR`**, **`US`**, **`CN`**), indexado para busca instantânea `⌘K` e LLMs (`llms.txt`).
2. **Painel Interativo de Suporte, Diagnóstico e Comunidade (`/support`)** — central de autoatendimento técnico, analisador automático do `dscale --diagnose`, matriz colaborativa de compatibilidade de hardware e integração híbrida (GitHub API com cache server-side + SQLite persistente no Coolify).

**Decisões Aprovadas (2026-12-11):**
- `[x]` Arquitetura unificada no monorepo `web/` com deploy único no Coolify (porta `80`).
- `[x]` Modelo híbrido de backend no Painel de Suporte (cache server-side da API do GitHub + banco SQLite local no volume do Coolify).
- `[x]` Seletor de idiomas padronizado visualmente como **`[🇧🇷] BR`**, **`[🇺🇸] US`**, **`[🇨🇳] CN`** em toda a plataforma (Landing, Wiki e Suporte).

---

## 1. Visão Estratégica: Por que Evoluir de uma Vitrine Estática para um Hub de Produto?

Utilitários de sistema Linux que lidam com servidor gráfico (**X11 / XRandR / EDID / DDC/CI / Deepin Solid**) possuem duas demandas críticas que uma landing page isolada não resolve:
1. **Profundidade documental navegável (estilo Wiki):** usuários avançados e contribuidores precisam consultar rapidamente flags de CLI, recuperação de emergência via TTY/SSH, matemática de ponto fixo `XFixed 16.16`, permissões `i2c` para brilho DDC/CI, diferenças entre X11 e Wayland/Treeland e guias de empacotamento Debian sem garimpar dezenas de arquivos Markdown soltos no GitHub.
2. **Suporte guiado por diagnóstico real (e não relatos vagos):** quando um usuário relata *"minha segunda tela não aplicou a escala"* ou *"o brilho externo não aparece"*, 90% da resolução depende da saída estruturada já existente no binário (`dscale --diagnose`). Transformar essa saída em um **Painel Web de Diagnóstico e Suporte Comunitário** reduz drasticamente o atrito para o usuário comum e entrega issues limpas, sanitizadas e reproduzíveis para a manutenção do projeto.

---

## 2. Pesquisa de Referências (Benchmarks de Docs Wiki & Hubs de Suporte)

| Referência | Categoria | Pontos Fortes Analisados | Aplicação Direta no DScale |
|---|---|---|---|
| **Hyprland Wiki** (`wiki.hyprland.org`) & **ArchWiki** | Wiki de Sistema Gráfico Linux | Organização impecável por conceitos de display (monitores, escalas fracionárias, EDID, GPUs híbridas Intel/NVIDIA, troubleshooting direto ao ponto). | Estruturar a Wiki do DScale com guias práticos orientados a cenários reais de hardware multi-monitor e recuperação rápida. |
| **Fumadocs** (`fumadocs.dev`) & **Zed Docs** (`zed.dev/docs`) | Engenharia de Documentação Moderna | Navegação lateral hierárquica de altíssima velocidade, TOC com *scrollspy*, busca instantânea `⌘K`, blocos de código Shiki com abas, botão *"Copy Markdown for AI"* e geração nativa de `llms-full.txt`. | Adotar **Fumadocs sobre TanStack Start / Vite** compartilhando os mesmos tokens visuais (`Calibration Dark` / `Daylight Studio`) definidos na [Frente 1](13-ANALISE-E-PLANO-REDESIGN-LANDING-PAGE.md). |
| **Tailscale / Ghostty Support & GitHub Discussions Triage** | Suporte Técnico & Comunidade Open Source | Separação clara entre **Autodiagnóstico**, **Dúvidas/Comunidade (Discussions)** e **Bugs Confirmados (Issues)**, evitando poluir o rastreador de bugs com dúvidas de configuração. | Criar o **DScale Doctor Web** (analisador interativo do JSON de `dscale --diagnose`) como porta de entrada inteligente do Painel de Suporte antes da abertura de tickets. |
| **ProtonDB / Linux Hardware Matrix** | Base Comunitária de Compatibilidade | Catálogo filtrável onde a própria comunidade valida combinações reais de hardware/driver. | Criar a **Matriz Comunitária de Monitores & GPUs no Deepin 25**, alimentada com 1 clique a partir do snapshot sanitizado do próprio `dscale --diagnose`. |

---

## 3. Análise e Decisão de Stack Tecnológica (Unificada no Monorepo `web/`)

Como o servidor de produção roda no **Coolify** (`https://dscale.fabitz.com.br`) via `Dockerfile` a partir da pasta `/web`, avaliamos três arquiteturas para suportar **Landing + Wiki Docs + Painel de Suporte**:

| Critério | Alternativa 1: Apps Separados (`Vite Landing` + `VitePress/Starlight` + `Backend Node`) | Alternativa 2: `Vite + TanStack Router (SPA pura)` + `Giscus` | **Alternativa 3 (Recomendada): `TanStack Start (Vite)` + `Fumadocs MDX` + `SQLite/Drizzle` + `GitHub App API`** |
|---|---|---|---|
| **Operação no Coolify** | Complexa (2 ou 3 builds/containers ou Nginx reverse-proxy manual) | Simples (1 container estático), porém limitada sem backend próprio | **Simples e Poderosa: 1 único `Dockerfile` Node 24 no Coolify** servindo rotas pré-renderizadas (SSG) e *Server Functions* (`/api/*`) |
| **Consistência de UI/UX e Tema** | Fragmentada entre frameworks diferentes (Vue/Astro vs React) | Unificada em React, mas exige reinventar motor de MDX/TOC/Search | **100% Unificada em React 19 + TanStack + Tailwind v4**, mantendo o mesmo cabeçalho, idioma (`pt-BR`/`en`/`zh-CN`) e tema |
| **Busca Full-Text Trilíngue (incl. CJK Chinês)** | Isolada apenas dentro da subpasta de docs | Pesada se feita manualmente no cliente | **Orama / Pagefind integrado ao Fumadocs** com tokenização para Português, Inglês e `简体中文` acessível de qualquer página via `⌘K` |
| **Capacidade do Painel de Suporte** | Exige CORS e infraestrutura extra | Obriga 100% dos usuários a terem conta GitHub até para enviar diagnóstico rápido | **Híbrida:** sincroniza com GitHub Issues/Discussions **e** permite triagem assistida + matriz de hardware persistida em SQLite local no volume do Coolify |

### Stack Final Recomendada para a Frente 2
- **Framework Base & Roteamento:** `@tanstack/react-start` + `@tanstack/react-router` + `@tanstack/react-query` (Vite).
- **Motor de Wiki & MDX:** `fumadocs-core` + `fumadocs-ui` (`fumadocs-ui/provider/tanstack`) + `fumadocs-mdx/vite` + `shiki` (syntax highlighting para `bash`, `json`, `cpp`, `cmake`, `ini`).
- **Busca Global (`⌘K` / `Ctrl+K`):** Busca estática/híbrida indexando todas as páginas da Wiki, comandos da CLI, códigos de erro do `Types.h` e problemas conhecidos do Troubleshooting nos 3 idiomas.
- **Persistência Leve & Integração Comunitária (no container Coolify):**
  - **Camada Primária (Fonte da Verdade Pública):** **GitHub GraphQL / REST API** (`vnschneider/dscale` Issues & Discussions) com cache em memória/SQLite (evitando *rate-limit* de visitantes anônimos, ao contrário do `fetch` direto no navegador usado hoje em `Community.jsx`).
  - **Camada Local Opcional (Volume Persistente `/data/dscale-web.sqlite` via `better-sqlite3` + `drizzle-orm`):** armazena submissões moderadas da **Matriz de Compatibilidade de Hardware**, votos de priorização do Roadmap e fila de relatórios enviados por usuários sem conta no GitHub (com botão/bot para promover em 1 clique para GitHub Issue oficial).

---

## 4. Arquitetura Funcional — Parte A: Portal Wiki de Documentação (`/[lang]/docs`)

### 4.1 Árvore de Conteúdo da Wiki (Information Architecture)

A documentação deixa de ser um único `README.md` longo e passa a ser organizada em **6 módulos progressivos**, sincronizados com a evolução técnica do monorepo (incluindo as entregas do [Plano de Expansão](12-PLANO-DE-EXPANSAO.md)):

1. **Início Rápido (`getting-started/`)**
   - Visão Geral & Requisitos (Deepin 25 `crimson`, Sessão X11 vs Wayland/Treeland)
   - Instalação Segura com **Deepin Solid** Ativo (`install.sh`, `.deb` via APT e remoção limpa)
   - Primeiros Passos: Calibrando Notebook + Monitor Externo (`115%` + `90%`)
2. **Guia do Aplicativo Desktop (`desktop-guide/`)**
   - Mapa Proporcional de Monitores & Arranjo 2D (Mouse e Teclado) *(alinhado à Expansão 1)*
   - Escalas (`80–200%`), Presets e Matrizes Personalizadas
   - Resolução Física e Taxa de Atualização (`Hz`) por Saída *(alinhado à Expansão 2)*
   - Controle de Brilho Externo via Hardware **DDC/CI (`VCP 0x10`)** e Permissões `i2c` *(alinhado à Expansão 3)*
   - Perfis por EDID, Bandeja do Sistema (SNI) e XDG Autostart Conservador
3. **Referência de CLI & Automação (`cli-reference/`)**
   - Manual Completo de Comandos (`--list`, `--status --json`, `--set`, `--profile`, `--reset`, `--diagnose`)
   - Semântica de Confirmação no Terminal vs Scripts (`--confirm`) e Códigos de Saída
   - Esquemas JSON (`settings.json`, `profiles.json` e validação de importação)
4. **Segurança & Recuperação de Emergência (`safety-and-recovery/`)**
   - Como Funciona o `dscale-watchdog` (Protocolo IPC, Relógio Monotônico de 15 s e Proteção contra Crash/`SIGKILL`)
   - Playbook de Recuperação Sem Interface Gráfica (TTY `Ctrl+Alt+F2`, SSH e `xrandr` manual)
   - Tratamento de Hotplug Durante Confirmação e Espelhamento (CRTC Compartilhado)
5. **Engenharia & Internals X11 (`internals/`)**
   - Matemática XRandR: Ponto Fixo `XFixed 16.16`, `XDoubleToFixed`, Limites de Framebuffer e Transação em Envelope de 3 Estágios
   - Decodificação Binária de EDID (`0xFC`, fallback `0xFE` para painéis eDP, `0xFF` e Sanitização)
   - Arquitetura de Módulos C++20 / Qt 6 / DTK 6 e Monitoramento Zero-Polling (`QSocketNotifier` + `PrepareForSleep`)
6. **Comunidade & Desenvolvimento (`contributing/`)**
   - Compilando do Código-Fonte, Executando as 5 Suítes `CTest` e Gerando o `.deb`
   - Fluxo de Branches (`dev` → `main`), Guia de Tradução Qt Linguist (`.ts`) e Histórico de Versões (`Changelog`)

### 4.2 Componentes MDX Interativos Exclusivos da Wiki
Para atingir o nível de ferramentas avançadas:
- **`<XFixedCalculator />`:** widget interativo dentro da página de *Internals* onde o leitor digita qualquer resolução física (ex: `2560×1440`) e escala (`115%`) e vê instantaneamente o valor `XFixed` (`56987`), o fator real (`0.869553`), a área lógica resultante (`2226×1253`) e o consumo estimado de framebuffer.
- **`<CliBuilder />`:** construtor visual de linha de comando onde o usuário marca monitores/escalas e copia o comando `dscale --set ...` exato.
- ** Integração Nativa com IA (`LLM-Ready Docs`):** cada página da Wiki oferece botão **"Copiar página em Markdown"** e o build gera automaticamente `/llms.txt` e `/llms-full.txt` atualizados a partir da árvore MDX real.

---

## 5. Arquitetura Funcional — Parte B: Painel de Suporte & Comunidade (`/[lang]/support`)

```mermaid
flowchart LR
    User["Usuário / Comunidade"] --> Hub["Painel /support"]

    subgraph Hub["Painel de Suporte & Comunidade (TanStack Start)"]
        DocWizard["1. DScale Doctor (Analisador Client-Side de dscale --diagnose)"]
        Troubleshoot["2. Assistente Interativo de Troubleshooting X11"]
        HwMatrix["3. Matriz de Compatibilidade de Hardware (Monitores & GPUs)"]
        Board["4. Mural Comunitário: Bugs, Ideias & Votação do Roadmap"]
    end

    DocWizard -->|"Detecta causa conhecida"| Troubleshoot
    DocWizard -->|"Gera relatório sanitizado"| TriageAPI["Server Function (Validação & Rate-Limit)"]
    HwMatrix <--> TriageAPI
    Board <--> TriageAPI
    TriageAPI <-->|"GraphQL + OAuth / App Bot"| GH["GitHub Issues & Discussions (vnschneider/dscale)"]
    TriageAPI <-->|"Cache + Matriz + Votos"| DB[("SQLite Persistente no Coolify")]
```

### 5.1 Módulo 1: *DScale Doctor* — Analisador Interativo de `dscale --diagnose`
O diferencial número 1 do painel de suporte:
1. O painel exibe o comando copiável `dscale --diagnose` (ou `dscale --diagnose | xclip -selection clipboard`).
2. Ao colar o JSON na caixa de inspeção (**processamento inicial 100% local no navegador para máxima privacidade**):
   - **Verificador de Privacidade Visível:** destaca com selo verde que nenhum número de série (`0xFF`), caminho pessoal `/home/<usuario>` ou EDID bruto está presente (e aplica *redaction* extra caso o usuário cole logs livres do terminal!).
   - **Reconstrução Visual do Setup:** desenha na tela o mapa exato dos monitores detectados no JSON do usuário (`screenWidth × screenHeight`, conectores, PPI, fatores `XFixed` e status do `dscale-watchdog`).
   - **Motor de Diagnóstico Automático (Regras Determinísticas):**
     - `sessionKind == "wayland" | "xwayland"` → exibe solução imediata passo a passo para alternar do Treeland/Wayland para **Deepin X11** na tela de login LightDM.
     - `sharesCrtc == true | isMirrored == true` → explica por que o XRandR bloqueia escala individual em modo espelhado e como ativar o modo Estendido no Deepin.
     - `legacyPocDetected == true && autostartEnabled == true` → alerta sobre possível conflito no login com o `deepin-display-scale.desktop` antigo e fornece o comando seguro para desativar o autostart legado.
     - *Problema novo não resolvido pelas regras:* habilita o botão **"Abrir Relatório Estruturado com este Diagnóstico"**, preenchendo automaticamente versão, GPU/sessão, topologia sanitizada e passos de reprodução!

### 5.2 Módulo 2: Integração Híbrida com GitHub Issues & Discussions (Com e Sem Conta GitHub)
- **Habilitar GitHub Discussions no repositório `vnschneider/dscale`** com 4 categorias oficiais:
  1. `Announcements` (Releases e notas de atualização)
  2. `Q&A / Suporte` (Dúvidas resolvidas com marcação de resposta aceita)
  3. `Setups & Hardware` (Combinações testadas pela comunidade)
  4. `Ideas & Roadmap` (Sugestões e votação de funcionalidades futuras)
- **Experiência no Painel `/support`:**
  - Lista em tempo real (via cache server-side de 60 s no TanStack Start, sem estourar o limite de 60 req/h da API pública do GitHub no navegador do visitante!) as Issues abertas, problemas conhecidos (*Known Issues*), Discussões recentes e o status das entregas do [Plano de Expansão](12-PLANO-DE-EXPANSAO.md).
  - **Fluxo Autenticado (GitHub OAuth):** usuários com conta GitHub comentam, votam (`+1`) e abrem Issues/Discussions diretamente com sua própria identidade.
  - **Fluxo Rápido Sem Conta (Relato Assistido):** usuários finais do Deepin que não possuem conta GitHub podem enviar um relato estruturado (contendo obrigatoriamente um JSON válido de `dscale --diagnose` + descrição concisa, protegido por validação estrita de schema Zod, *honeypot* e *rate-limiting* por IP no servidor Coolify), que entra em fila moderada / publica via GitHub App Bot com a label `source:support-portal`.

### 5.3 Módulo 3: Matriz Comunitária de Compatibilidade de Hardware
Tabela interativa e pesquisável onde usuários consultam e registram setups validados:
- **Colunas:** Dispositivo/Notebook · GPU/Driver (`Intel i915/Xe`, `AMD amdgpu`, `NVIDIA`) · Monitor Externo (Resolução/Hz) · Escalas Usadas (ex: `90% + 115%`) · Brilho DDC/CI (`Suportado` / `N/A`) · Versão Deepin / Solid · Status.
- Permite filtrar rapidamente (ex: *"NVIDIA"*, *"4K + 1080p"*, *"DDC/CI"*), servindo como prova social real e base técnica para priorizar correções.

### 5.4 Módulo 4: Árvore Interativa de Troubleshooting & Recuperação Rápida
Cartões passo a passo de emergência (acessíveis inclusive pelo celular caso o usuário esteja com a tela do PC desalinhada!):
- *"A tela ficou grande/pequena demais e não consigo clicar"* → Atalho de teclado `Esc` durante os 15 s ou `Ctrl+Alt+T` → `dscale --reset`.
- *"Instalei o `.deb` no Deepin 25 com Solid ativo e quero atualizar/remover"* → Comandos exatos testados.
- *"Brilho externo DDC/CI mostra falta de permissão"* → Guia seguro de módulo `i2c-dev` e grupo `i2c` + `ddcutil`.

---

## 6. Segurança, Privacidade e Operação no Servidor Coolify

1. **Privacidade por Padrão (Zero Vazamento de Hardware Pessoal):**
   - O sanitizador roda **no cliente antes do envio** e **novamente no servidor** antes de persistir ou encaminhar ao GitHub: remove seriais `0xFF`, `numericSerial`, hashes EDID completos, nomes de host/usuário em caminhos (`/home/fulano` → `/home/<user>`) e rejeita payloads `> 32 KB`.
2. **Proteção Anti-Abuso e Rate Limiting:**
   - Limite de requisições por IP nas *Server Functions* de submissão, validação rígida de schema JSON e bloqueio de links externos/spam em submissões anônimas.
3. **Topologia de Deploy no Coolify (`https://dscale.fabitz.com.br`):**
   - Mantém o diretório base `/web` e `Dockerfile` multi-stage (`node:24-alpine`).
   - Variáveis de ambiente no Coolify:
     - `SITE_URL=https://dscale.fabitz.com.br`
     - `GITHUB_REPO=vnschneider/dscale`
     - `GITHUB_TOKEN` ou credenciais de **GitHub App** com escopo mínimo (`issues:write`, `discussions:write`, `metadata:read`) — **jamais expostas ao bundle cliente**.
     - Volume persistente opcional `/app/data` para o banco SQLite (`dscale-community.db`).

---

## 7. Plano de Ação Executável & Checklist de Progresso — Frente 2 (Wiki Docs & Painel de Suporte)

Legenda de status: `[x]` Concluído · `[~]` Em andamento · `[ ]` Pendente

### `[x]` Fase W1 — Motor Wiki MDX, Busca `⌘K` Trilíngue & Fundação Server/SQLite *(Sprint 1 — Concluída)*
- `[x]` **W1.1** Integrar pipeline MDX/Wiki (`@mdx-js/rollup` + `remark-gfm` + `rehype-slug` + `@shikijs/rehype` dual-theme sobre `TanStack + Vite 8 + Tailwind v4`) compartilhando os Design Tokens `Calibration Dark` e `Daylight Studio` e o seletor de idioma `BR / US / CN`.
- `[x]` **W1.2** Estruturar roteamento trilíngue para Wiki (`/docs/*`, `/en/docs/*`, `/zh-cn/docs/*`) e Suporte (`/support`, `/en/support`, `/zh-cn/support`) com navegação lateral hierárquica por módulo, TOC (*Table of Contents* com scrollspy), botão *"Copiar Markdown p/ IA"*, *"Editar no GitHub"*, paginação Anterior/Próximo e 18 páginas MDX iniciais (6 tópicos × 3 idiomas `BR`, `US`, `CN`).
- `[x]` **W1.3** Implementar **Busca Global Instantânea (`⌘K` / `Ctrl+K`)** acessível pelo Masthead em qualquer página (`/search-index.json` sob demanda), indexando páginas da Wiki e atalhos de Suporte nos 3 idiomas (`BR`, `US`, `CN`), além de geração automatizada de `/llms.txt` e `/llms-full.txt`.
- `[x]` **W1.4** Configurar servidor Node 24 (`Hono`) + banco nativo **`node:sqlite`** (`/app/data/dscale-community.db` com fallback local `.data/`) e endpoints `/api/health`, `/api/github/summary` (cache server-side em SQLite eliminando rate-limit do navegador) e `/api/hardware-matrix`, mantendo `Dockerfile` compatível com a porta `80` do Coolify.
- **Critério de Aceite (Gate W1):** `[x] Validado` — 24 rotas pré-renderizadas (`/`, `/docs/*` e `/support` em `BR`, `US`, `CN`), modal `⌘K` funcional, API server-side + SQLite respondendo `200 OK` e `Dockerfile` multi-stage configurado na porta `80`.

### `[ ]` Fase W2 — Migração & Expansão Completa do Conteúdo Wiki + Widgets Interativos *(Sprint 3)*
- `[ ]` **W2.1** Redigir e revisar todos os 6 módulos da Wiki (`getting-started`, `desktop-guide`, `cli-reference`, `safety-and-recovery`, `internals`, `contributing`) sincronizados com `v0.1.0` e as features da Expansão (arranjo 2D, modo/Hz e DDC/CI).
- `[ ]` **W2.2** Implementar os widgets interativos MDX `<XFixedCalculator />` e `<CliBuilder />` + botão *"Copiar página em Markdown"* e link *"Editar no GitHub"*.
- **Critério de Aceite (Gate W2):** Zero links quebrados; paridade documental entre `BR`, `US` e `CN` nos guias principais.

### `[ ]` Fase W3 — Painel `/support`: *DScale Doctor* & Troubleshooting Mobile-Ready *(Sprint 4)*
- `[ ]` **W3.1** Construir o **DScale Doctor** (analisador *client-side* de `dscale --diagnose` com selo de verificação/sanitização de privacidade, mapa visual da topologia colada e motor determinístico de regras para Wayland/Treeland, CRTC espelhado, `i2c`/DDC e PoC legado).
- `[ ]` **W3.2** Construir a **Árvore Interativa de Recuperação Rápida** otimizada para consulta em smartphone (`390px`).
- **Critério de Aceite (Gate W3):** Saída real de `./build/dscale --diagnose` reconstruída com fidelidade e zero vazamento de dados pessoais.

### `[x]` Fase W4 — Fórum Comunitário Interativo, SEO Indexável de Tópicos & GitHub Live Sync *(Concluída)*
- `[x]` **W4.1** Sincronização 100% automatizada de contribuidores, avatares (`avatars.githubusercontent.com`), stars e releases via API oficial do GitHub (eliminando downloads manuais de fotos de perfil) + seção dedicada de **Código Aberto** na Home com cluster de avatares circulares.
- `[x]` **W4.2** Fórum interativo em `/support` e `/support/t/:slug` com busca instantânea por palavra-chave/categoria/status, criação de tópicos com sanitização automática de `dscale --diagnose`, respostas da comunidade, marcação de **Solução Proposta** e votos de utilidade (`node:sqlite` + rate-limit por IP).
- `[x]` **W4.3** SEO técnico completo para cada tópico da comunidade: renderização **SSR** completa no primeiro byte HTML, metadados dinâmicos (`<title>`, `description`, `canonical`, `hreflang`, `noindex` para filtros `?q=`), dados estruturados **Schema.org `DiscussionForumPosting` + `QAPage`** e `/sitemap.xml` dinâmico incluindo todos os tópicos criados + novos cartões OpenGraph `1200×630` em Studio Obsidian (`share.png`, `share-en.png`, `share-zh-cn.png`).

---

## 8. Ordem de Execução Integrada (Status dos Sprints)

- `[x]` **Sprint 1 (Fundação Unificada — Fases `L1` + `W1`):** Stack `TanStack + Vite 8 + Tailwind CSS v4 + MDX Wiki (Shiki) + Server Hono/node:sqlite`, Design Tokens (`Calibration Dark` / `Daylight Studio`), Masthead global com seletor `BR / US / CN`, busca `⌘K`, 24 rotas pré-renderizadas (Landing, Wiki e Suporte) + Dockerfile Node 24 na porta `80`.
- `[ ]` **Sprint 2 (Nova Landing Page Completa — Fases `L2` + `L3` + `L4`):** Bancada Interativa Dual-Monitor X11, Simulador do Watchdog de 15 s, showcase de capacidades (incl. 2D/Hz/DDC), `install.sh` v2 e aprovação `0 FAIL` no inspetor visual.
- `[ ]` **Sprint 3 (Portal Wiki Completo — Fase `W2`):** Publicação integral dos 6 módulos trilíngues com `<XFixedCalculator />`, `<CliBuilder />` e `llms-full.txt` completo.
- `[ ]` **Sprint 4 (Painel de Suporte & Comunidade Completo — Fases `W3` + `W4`):** *DScale Doctor* (`dscale --diagnose`), Árvore de Recuperação Mobile-Ready, Matriz de Hardware em SQLite e integração completa GitHub Issues & Discussions.
