# DScale Web — Design System ("Optical Calibration Instrument")

## 1. Conceito Visual
O sistema visual trata a plataforma web (`Landing + Wiki Docs + Painel de Suporte`) como um **instrumento óptico de calibração de displays X11**, combinando precisão matemática (`JetBrains Mono` com `tabular-nums`) e superfícies em degraus sólidos (`surface ladder`) sem gradientes difusos nem sombras decorativas em repouso.

## 2. Temas Semânticos (`data-theme="dark" | "light"`)
- **Padrão:** `Calibration Dark` (`#0B0F17` canvas · `#121824` surface-1 · `#1A2232` surface-2 · `#F1F5F9` ink-primary · `#94A3B8` ink-secondary · `#3B82F6` accent-cobalt).
- **Alternável:** `Daylight Studio` (`#F5F7FA` canvas · `#FFFFFF` surface-1 · `#EBF0F6` surface-2 · `#0F1B2D` ink-primary · `#47586E` ink-secondary · `#1D56D8` accent-cobalt).
- **Sinais Semânticos:** `--signal-watchdog` (`#F59E0B` / `#B45309`) reservado ao countdown de 15 s do `dscale-watchdog`; `--signal-verified` (`#10B981` / `#047857`) reservado a integridade SHA-256, status X11 ativo e verificação de privacidade.

## 3. Escala Tipográfica Estrita (5 Degraus)
1. `--text-display`: `clamp(2.45rem, 4.5vw, 4.1rem)` · `lh 1.04` · `tracking -0.035em` (máx. 2 linhas no Hero).
2. `--text-h2`: `clamp(1.75rem, 2.8vw, 2.5rem)` · `lh 1.1` · `tracking -0.028em`.
3. `--text-lead`: `clamp(1.1rem, 1.3vw, 1.22rem)` · `lh 1.55`.
4. `--text-body`: `1.0625rem` (`17px`) · `lh 1.62` · medida máxima `64ch`.
5. `--text-meta`: `0.875rem` (`14px`) · `lh 1.45` (mínimo absoluto `13px` em badges técnicos).

## 4. Navegação Global & Seletor Regional (`BR` / `US` / `CN`)
- Masthead unificado entre todas as rotas: **Marca DScale · Produto · Wiki · Suporte · Busca `⌘K` · Tema · Idioma (`[🇧🇷] BR` / `[🇺🇸] US` / `[🇨🇳] CN`) · GitHub**.
- Ao trocar de região em qualquer subpágina (ex.: `/docs/internals`), o roteador preserva a subpágina equivalente no idioma escolhido (`/en/docs/internals` ou `/zh-cn/docs/internals`).
