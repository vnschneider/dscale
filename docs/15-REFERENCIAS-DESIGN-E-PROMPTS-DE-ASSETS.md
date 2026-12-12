# Estudo de Referências Visuais (`DESIGN.md` Reais) & Kit de Prompts para Geração de Assets (`web/public/media/`)

**Data:** 2026-12-11  
**Documento Complementar a:** [web/DESIGN.md](../web/DESIGN.md) · [13-ANALISE-E-PLANO-REDESIGN-LANDING-PAGE.md](13-ANALISE-E-PLANO-REDESIGN-LANDING-PAGE.md)

---

## 1. Diagnóstico Sincero: Por que a versão anterior ficou com cara de *AI Slop*?

Ao comparar o render real da Fase 1 lado a lado com capturas ao vivo e arquivos `DESIGN.md` extraídos de **Linear (`linear.app`)**, **Raycast (`raycast.com`)**, **Lunar (`lunar.fyi` — app real de controle de monitores/DDC)**, **BetterDisplay (`betterdisplay.pro`)**, **Apple Display (`apple.com`)** e **Mintlify (`mintlify.com`)** (catálogo `VoltAgent/awesome-design-md`), cinco vícios típicos de interface gerada por IA ficaram evidentes:

| Sintoma de *AI Slop* na tentativa anterior | Como os sites de referência reais resolvem |
|---|---|
| **1. "Monitor falso" desenhado com caixas CSS e texto de terminal (`Bancada X11 · Screen 0`)** | **Lunar, Apple e Linear** jamais desenham hardware falso com `<div>` e texto dentro. Eles usam **1 cena/objeto renderizado em iluminação de estúdio real** (alumínio anodizado, vidro, luz ambiente suave) combinada com a **captura real do aplicativo nativo em tamanho legível** emoldurada em *double-bezel*. |
| **2. "Sopa de Tailwind Slate Azul" (`#0B0F17` / `#121824`) + botões `bg-blue-600` gritantes** | **Linear (`#010102 → #0F1011`)** e **Raycast (`#07080A → #0D0D0D → #121212`)** usam **grafite/obsidiana 100% neutro** (zero tom azulado no fundo) e um **botão primário branco/off-white (`#F4F4F6` com texto `#09090B`)**. O cromo fica silencioso para que a imagem do produto brilhe. |
| **3. Excesso de caixinhas com borda (`1px border`) em tudo** (4 botões encaixotados na navbar, 3 colunas encaixotadas na Wiki, caixas dentro de caixas no Hero) | Na navbar do **Linear/Raycast**, links e ícones flutuam limpos sem borda individual. Na Wiki do **Mintlify/Zed**, sidebar, texto e TOC respiram abertos sobre o canvas contínuo, sem ficar presos dentro de 3 cartões separados. |
| **4. Faixa de 4 estatísticas com ícones azuis da Lucide (`Cpu`, `HardDrive`, `Timer`, `ShieldCheck`)** | Padrão clássico de template de IA. Referências de alta direção de arte usam apenas **tipografia tabular limpa e espaço amplo** (ou mostram o dado dentro do contexto real). |
| **5. Tentativa de colocar código/comando longo espremido em cartão no topo junto ao texto** | Polui o respiro do título principal (`h1`). O Hero precisa de **espaço calmo**, título curto (2 linhas), 1 CTA primário claro, 1 ação secundária discreta e um grande momento visual memorável. |

Todas essas regras já foram codificadas como lei no novo [web/DESIGN.md](../web/DESIGN.md).

---

## 2. Mapa de Assets Visuais a Gerar (`web/public/media/`)

Para substituir completamente qualquer "diagrama falso em CSS" por direção de arte de nível de estúdio, precisamos de **4 assets visuais coesos** (sendo o **Asset 1** a peça-chave obrigatória do Hero e os **Assets 2 a 4** os momentos visuais das seções de engenharia e suporte).

> **Regra Crítica para Geradores de Imagem:** Todos os prompts abaixo proíbem explicitamente letras, números, textos ou widgets falsos nas telas. Geradores de imagem distorcem microtextos de UI (o que denuncia IA na hora). As telas nos renders emitem apenas **campos abstratos suaves de luz calibrada**, enquanto a UI real do DScale entra na página através das **nossas capturas nativas reais em alta resolução (`dscale-dark.webp`, `dscale-light.webp` e `confirm.webp`)** emolduradas logo abaixo!

| ID | Nome do Arquivo em `web/public/media/` | Proporção / Resolução Ideal | Onde Entra no Site |
|---|---|---|---|
| **Asset 1 (Principal)** | `hero-dual-display.webp` *(ou `.png`)* | **`16:9`** (`2400 × 1350 px` ou `1920 × 1080 px`) | **Cena de Fundo / Lateral Direita do Hero da Landing Page** — substitui 100% a antiga caixa CSS "Bancada X11". |
| **Asset 2** | `optical-pixel-prism.webp` *(ou `.png`)* | **`16:10`** (`1600 × 1000 px`) | **Seção Engenharia X11 (`XFixed 16.16` & Densidade PPI)** — representa fisicamente a calibração óptica entre painéis `94 PPI` e `142 PPI`. |
| **Asset 3** | `watchdog-dial.webp` *(ou `.png`)* | **`4:3`** (`1200 × 900 px`) | **Seção Segurança Transacional (`dscale-watchdog` 15 s)** — objeto físico usinado de precisão acompanhando o modal real `confirm.webp`. |
| **Asset 4** | `ddc-studio-glow.webp` *(ou `.png`)* | **`4:3`** (`1200 × 900 px`) | **Seção Brilho de Hardware DDC/CI & Perfis por Monitor** — detalhe arquitetônico de painel externo iluminando a mesa escura. |

---

## 3. Prompts em Bloco Único Otimizados para GPT (ChatGPT / GPT-4o Image)

Como o **GPT** não usa campo separado de *Negative Prompt* nem flags como `--ar`, cada prompt abaixo foi escrito em **um único bloco contínuo autossuficiente**, contendo proporção exata, direção fotográfica, materiais físicos, fusão de bordas no fundo `#07080A` e todas as restrições explícitas do que fazer e do que **não** fazer. Basta copiar e colar 1 bloco por vez no ChatGPT.

---

### Asset 1 — `hero-dual-display` (Hero Principal · salvar em `web/public/media/hero-dual-display.png` ou `.webp`)

```text
Generate a photorealistic horizontal widescreen 16:9 commercial studio product photograph created as a website hero image on a seamless pitch-dark obsidian background (#07080A). Compose the scene asymmetrically: keep the entire left 35% of the frame completely empty, flat, pure #07080A near-black negative space with zero objects, zero haze, and zero reflections so clean typography can be overlaid later, and make all four outer borders of the image fade seamlessly into solid #07080A. On the right 65% of the frame, shoot from a refined slightly elevated three-quarter front angle a minimalist unbranded dark space-gray anodized aluminum 24-inch external desktop monitor on a precision-machined matte metal stand placed side by side next to an open ultra-thin 16-inch dark anodized aluminum laptop resting on a matte charcoal-black studio desk. Both displays are powered on and calibrated to match each other visually, showing only a calm, smooth, completely abstract optical glass light gradient transitioning softly from deep midnight cobalt blue (#0D2247) to subtle silver-ice luminance (#8AB4F8) near the center, casting a physically accurate, restrained soft rim reflection onto the brushed metal laptop palm rest and dark desk surface. The laptop keyboard must have completely blank matte dark keycaps with no printed letters or symbols, and both devices must have thin black anti-reflective glass bezels with zero manufacturer logos. Shoot with the aesthetic of an Apple Pro Display XDR or Leica industrial hardware campaign on a Phase One XF medium-format camera, 85mm lens at f/5.6, crisp machined chamfers, realistic anodized metal micro-texture, quiet luxury, zero CGI plastic sheen. Strictly DO NOT include any text, letters, numbers, words, code, desktop icons, taskbars, cursors, window frames, UI widgets, brand logos, cables, hands, people, RGB gaming lights, purple or magenta neon glow, floating particles, lens flares, or watermarks anywhere in the image.
```

---

### Asset 2 — `optical-pixel-prism` (Seção Engenharia Óptica X11 · salvar em `web/public/media/optical-pixel-prism.png` ou `.webp`)

```text
Generate a photorealistic horizontal landscape 16:9 macro studio product photograph on a seamless dark obsidian background (#07080A), with all four outer edges of the frame vignette-fading smoothly into pure solid #07080A. In the center of the dark matte graphite surface, place two precision-cut rectangular optical crystal glass calibration blocks side by side with a narrow gap between them, shot from a clean elevated three-quarter macro angle on a 100mm macro lens at f/4. Inside the left glass block, reveal a subtle, wider etched micro-prism grid catching cool white studio light; a single clean, focused horizontal plane of soft ice-blue and pure white light (#7CB8FF to #F4F4F6) passes from the left block into the right glass block, where a noticeably finer, denser optical crystal micro-grid aligns the light beam to the exact same physical height and brightness—visually representing optical pixel-density calibration between two different display panels. Use restrained dark laboratory chiaroscuro lighting, physically accurate glass refraction, crisp bevels, subtle natural caustics on the matte dark surface, and a calm monochrome graphite-and-ice-blue palette. Strictly DO NOT include any text, numbers, ruler digits, measurement labels, letters, diagrams, arrows, brand logos, sci-fi holograms, circuit boards, purple or pink neon colors, rainbow chromatic aberration, glossy blobs, or watermarks anywhere in the image.
```

---

### Asset 3 — `watchdog-dial` (Seção Segurança de 15 s · salvar em `web/public/media/watchdog-dial.png` ou `.webp`)

```text
Generate a photorealistic horizontal 4:3 close-up industrial design studio photograph of a single minimalist precision-machined dark charcoal anodized aluminum rotary safety timer dial resting flat in the center of a matte obsidian surface (#07080A), with all outer edges of the image fading seamlessly into pure solid #07080A. Style the hardware object after Teenage Engineering, Braun, and Leica mechanical instrument craft: chamfered bead-blasted dark metal cylinder with fine machined knurling along its outer side wall, a smooth recessed top face, and one ultra-thin precision circular groove inlaid around the dial where exactly one quarter-arc glows softly with a calm, recessed warm amber indicator light (#F59E0B) while the remaining three-quarters of the groove stay unlit dark graphite—evoking a quiet, reliable 15-second hardware safety rollback timer. Light the object with a soft diffused overhead studio key light creating realistic metallic specular roll-off and a crisp, natural contact shadow on the dark surface. Strictly DO NOT include any printed numbers, clock digits, tick numerals, letters, words, text, icons, brand names, logos, digital LCD screens, smoke, sparks, neon purple or blue glows, busy backgrounds, or watermarks anywhere in the image.
```

---

### Asset 4 — `ddc-studio-glow` (Seção Brilho Externo DDC/CI · salvar em `web/public/media/ddc-studio-glow.png` ou `.webp`)

```text
Generate a photorealistic horizontal 4:3 architectural close-up studio photograph on a pitch-dark obsidian background (#07080A), with the outer edges of the frame melting smoothly into pure solid #07080A. Frame an intimate detail shot of the lower-left corner and thin machined dark space-gray aluminum stand of a modern unbranded external desktop monitor suspended above a matte dark graphite desk in a dark room. The monitor screen shows no interface at all—only a serene, silky, perfectly calibrated luminance field transitioning from soft warm-daylight white near the lower glass bezel into deep calm slate-blue darkness upward, casting a smooth, tangible wash of real hardware backlight illumination across the brushed aluminum stand base and the matte dark desk beneath it. Capture realistic anti-reflective glass coating, razor-sharp anodized aluminum edges, quiet chiaroscuro studio lighting, and medium-format photographic depth. Strictly DO NOT include any text, letters, numbers, on-screen display (OSD) menus, brightness icons, sun symbols, taskbars, cursors, brand logos, RGB LED strips, purple neon tones, visible cables, dust, or watermarks anywhere in the image.
```

---

## 4. Fluxo de Continuação Assim que os Assets Estiverem Prontos

1. Você pode gerar **apenas o Asset 1 (`hero-dual-display`)** para começarmos já com o impacto máximo no Hero, ou gerar **os 4 assets** e colocá-los em `web/public/media/` (em `.png`, `.jpg` ou `.webp` — eu faço o recorte, máscara de fusão com `#07080A` e conversão otimizada para `.webp` automaticamente).
2. Com os assets em mãos, reescrevo imediatamente a `LandingPage.jsx`, `Masthead.jsx`, `WikiPage.jsx` e `app.css` seguindo rigorosamente o novo [web/DESIGN.md](../web/DESIGN.md) (grafite neutro `#07080A`, CTA off-white `#F4F4F6`, navbar silenciosa sem caixas, cena de estúdio no Hero + janela real DTK 6 em *double-bezel* e Wiki aberta estilo Mintlify/Linear).
