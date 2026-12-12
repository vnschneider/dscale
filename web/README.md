# DScale Web Platform (`web/`)

Plataforma web unificada do **DScale** (`https://dscale.fabitz.com.br`), reunindo:
1. **Landing Page de Produto** (`/`, `/en/`, `/zh-cn/`) com Design System *"Optical Calibration Instrument"* (`Calibration Dark` + `Daylight Studio`).
2. **Portal Wiki de Documentação Técnica** (`/docs`, `/en/docs`, `/zh-cn/docs`) compilado a partir de `content/docs/{br,us,cn}/*.mdx` com syntax highlighting dual-theme (Shiki), TOC lateral com scrollspy, busca instantânea `⌘K` e geração automática de `/llms.txt` e `/llms-full.txt`.
3. **Central de Suporte & Comunidade** (`/support`, `/en/support`, `/zh-cn/support`) servida por Node 24 + `Hono` + banco nativo `node:sqlite`, eliminando rate-limit da API pública do GitHub no navegador.

## Padrão Regional de Idiomas (`BR` / `US` / `CN`)
Como a interface exibe bandeiras nacionais (`/media/flags/{br,us,cn}.svg`), os rótulos curtos visíveis usam estritamente os identificadores de 2 letras **`BR`**, **`US`** e **`CN`** (`BR · Português`, `US · English`, `CN · 简体中文`), mantendo tags BCP-47 (`pt-BR`, `en`, `zh-CN`) exclusivamente nos atributos SEO invisíveis (`<html lang>` e `hreflang`).

## Comandos Locais

```bash
npm install
npm run dev      # Ambiente Vite de desenvolvimento
npm run build    # Indexa MDX + build client/SSR + pré-renderiza rotas SSG + sitemap.xml
npm run preview  # Inicia o servidor Node 24 + SQLite em http://localhost:4173
```

## Deploy no Coolify
O `Dockerfile` multi-stage (`node:24-alpine`) expõe a porta `80` (`PORT=80`) e armazena o banco SQLite comunitário em `/app/data/dscale-community.db` (monte um volume persistente em `/app/data` no Coolify para preservar dados entre deploys).
