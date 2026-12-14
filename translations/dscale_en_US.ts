<?xml version="1.0" encoding="utf-8"?>
<!DOCTYPE TS>
<TS version="2.1" language="en_US" sourcelanguage="pt_BR">
<context>
    <name>dscale::MainWindow</name>
    <message>
        <source>DScale</source>
        <translation>DScale</translation>
    </message>
    <message>
        <source>Monitores</source>
        <translation>Displays</translation>
    </message>
    <message>
        <source>Ajuste a escala, a resolução e a frequência de cada monitor.</source>
        <translation>Adjust the scale, resolution, and refresh rate of each display.</translation>
    </message>
    <message>
        <source>Modo atual: %1 × %2 a %3 Hz · %4 × %5 mm (%6 PPI) · Rotação: %7</source>
        <translation>Current mode: %1 × %2 at %3 Hz · %4 × %5 mm (%6 PPI) · Rotation: %7</translation>
    </message>
    <message>
        <source>Escala proposta:</source>
        <translation>Proposed scale:</translation>
    </message>
    <message>
        <source>Restaurar padrão (100%)</source>
        <translation>Restore default (100%)</translation>
    </message>
    <message>
        <source>Cancelar</source>
        <translation>Cancel</translation>
    </message>
    <message>
        <source>Aplicar</source>
        <translation>Apply</translation>
    </message>
    <message>
        <source>Arraste uma tela até a borda de outra. Teclado: Espaço marca a tela; setas selecionam a referência; Shift + seta escolhe o lado.</source>
        <translation>Drag a display to an edge of another display. Keyboard: Space marks the display, arrows select the reference, Shift + arrow chooses the side.</translation>
    </message>
    <message>
        <source>Prévia da disposição. Use Aplicar para testar ou Cancelar para descartar.</source>
        <translation>Layout preview. Apply to try it or cancel to discard.</translation>
    </message>
    <message>
        <source>Não foi possível aplicar a configuração de telas</source>
        <translation>Could not apply display settings</translation>
    </message>
    <message>
        <source>Configuração de telas confirmada.</source>
        <translation>Display settings confirmed.</translation>
    </message>
    <message>
        <source>Resolução</source>
        <translation>Resolution</translation>
    </message>
    <message>
        <source>%1 (recomendada)</source>
        <translation>%1 (recommended)</translation>
    </message>
    <message>
        <source>Atual → proposto</source>
        <translation>Current → proposed</translation>
    </message>
    <message>
        <source>Modo: %1 → %2</source>
        <translation>Mode: %1 → %2</translation>
    </message>
    <message>
        <source>Escala: %1 → %2%</source>
        <translation>Scale: %1 → %2%</translation>
    </message>
    <message>
        <source>Personalizada</source>
        <translation>Custom</translation>
    </message>
    <message>
        <source>Posição: (%1, %2) → (%3, %4)</source>
        <translation>Position: (%1, %2) → (%3, %4)</translation>
    </message>
    <message>
        <source>Frequência de atualização</source>
        <translation>Refresh rate</translation>
    </message>
    <message>
        <source>Mostra as frequências disponíveis para a resolução escolhida.</source>
        <translation>Shows the refresh rates available for the selected resolution.</translation>
    </message>
    <message>
        <source>Nota X11: A escala por saída utiliza transformação de framebuffer XRandR (preservando o modo de vídeo escolhido), não DPI independente por monitor. Escalas &lt; 100% ampliam a área útil; &gt; 100% ampliam elementos por reamostragem.</source>
        <translation>On X11, scaling transforms the framebuffer and preserves the selected video mode. It is not native per-monitor DPI. Below 100% the workspace grows; above 100% elements appear larger through resampling.</translation>
    </message>
</context>
<context>
    <name>dscale::MonitorCanvasWidget</name>
    <message>
        <source>%1 marcada. Selecione a tela de referência com as setas.</source>
        <translation>%1 marked. Use the arrows to select the reference display.</translation>
    </message>
</context>
<context>
    <name>LayoutManager</name>
    <message>
        <source>A disposição das telas mudou. Refaça a prévia.</source>
        <translation>The display configuration changed. Preview the layout again.</translation>
    </message>
    <message>
        <source>Desative o espelhamento antes de mover as telas.</source>
        <translation>Disable mirroring before moving displays.</translation>
    </message>
    <message>
        <source>Selecione duas telas ativas diferentes.</source>
        <translation>Select two different active displays.</translation>
    </message>
    <message>
        <source>A disposição proposta sobrepõe telas.</source>
        <translation>The proposed layout overlaps displays.</translation>
    </message>
    <message>
        <source>Uma tela ficaria isolada. Mova primeiro outra tela.</source>
        <translation>One display would be isolated. Move another display first.</translation>
    </message>
    <message>
        <source>Modo de vídeo indisponível para %1.</source>
        <translation>Video mode unavailable for %1.</translation>
    </message>
</context>
<context>
    <name>dscale::ConfirmScaleDialog</name>
    <message>
        <source>Confirmar configuração de telas</source>
        <translation>Confirm display settings</translation>
    </message>
    <message>
        <source>Deseja manter esta configuração de telas?
A configuração anterior será restaurada automaticamente em %1 s.</source>
        <translation>Keep these display settings?
Previous settings will be restored automatically in %1 s.</translation>
    </message>
</context>
<context>
    <name>XRandRBackend</name>
    <message>
        <source>Modo de vídeo divergente em %1.</source>
        <translation>Video mode mismatch on %1.</translation>
    </message>
</context>
</TS>
