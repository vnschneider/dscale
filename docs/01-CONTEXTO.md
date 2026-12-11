# Contexto e objetivo

**Nome escolhido:** DScale. Slogan: “Suas telas. Sua escala.” / “Your screens. Your scale.” / “你的屏幕，你的缩放。” Nome de executável, pacote e repositório: `dscale` (`io.github.vnschneider.dscale`). Projeto independente de código aberto (`GPL-3.0-or-later`), sem alegar endosso oficial do projeto Deepin.

## Ambiente de referência
- Deepin 25 Community (Crimson), amd64, Solid ativo; X11, LightDM, KWin X11.
- ASUS VivoBook X1605VA, Intel Core i7-1355U, 16 GB RAM, Intel Iris Xe (i915/Mesa).
- Tela eDP-1 integrada: 1920 × 1200, 60 Hz, 344 × 215 mm, primária.
- HDMI-1 externo: 1600 × 900, 60 Hz, 432 × 240 mm, à esquerda do notebook.
- Escala global Deepin 100%. Os nomes das saídas e a geometria são exemplos reais, não constantes do programa.
- Treeland 0.11.0 foi testado e apresentou bugs; usuário retornou ao X11. Não propor migração obrigatória.
- Prova de conceito Python/Tkinter em `~/.local/share/deepin-display-scale/scale.py`, instalada por `install-display-scale.sh`. Funciona, porém o visual não satisfaz o usuário. Inspecionar código e preferências existentes; não presumir formato nem importar dados automaticamente sem confirmação.
- Preferência validada pelo usuário: HDMI 90%, notebook 115%.

## Escopo
Aplicativo nativo de desktop para gerenciar transformações de escala de cada monitor, ler configuração real, detectar hotplug, salvar perfis e alternar rapidamente pela bandeja. Interface em português brasileiro, preparada para tradução.

Prioridade: estabilidade, nitidez razoável, aparência Deepin, baixo consumo e funcionamento sem root. Não prometer equivalência à escala DPI do Wayland.
