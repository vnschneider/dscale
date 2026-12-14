<?xml version="1.0" encoding="utf-8"?>
<!DOCTYPE TS>
<TS version="2.1" language="zh_CN" sourcelanguage="pt_BR">
<context>
    <name>dscale::MainWindow</name>
    <message>
        <source>DScale</source>
        <translation>DScale</translation>
    </message>
    <message>
        <source>Monitores</source>
        <translation>显示器</translation>
    </message>
    <message>
        <source>Ajuste a escala, a resolução e a frequência de cada monitor.</source>
        <translation>调整每台显示器的缩放比例、分辨率和刷新率。</translation>
    </message>
    <message>
        <source>Modo atual: %1 × %2 a %3 Hz · %4 × %5 mm (%6 PPI) · Rotação: %7</source>
        <translation>当前模式：%1 × %2，%3 Hz · %4 × %5 mm（%6 PPI）· 旋转：%7</translation>
    </message>
    <message>
        <source>Escala proposta:</source>
        <translation>目标缩放：</translation>
    </message>
    <message>
        <source>Restaurar padrão (100%)</source>
        <translation>恢复默认 (100%)</translation>
    </message>
    <message>
        <source>Preferências…</source>
        <translation>首选项…</translation>
    </message>
    <message>
        <source>Cancelar</source>
        <translation>取消</translation>
    </message>
    <message>
        <source>Aplicar</source>
        <translation>应用</translation>
    </message>
    <message>
        <source>Arraste uma tela até a borda de outra. Teclado: Espaço marca a tela; setas selecionam a referência; Shift + seta escolhe o lado.</source>
        <translation>将一个显示器拖到另一显示器的边缘。键盘：空格标记要移动的显示器，方向键选择参照屏幕，Shift + 方向键选择放置方向。</translation>
    </message>
    <message>
        <source>Prévia da disposição. Use Aplicar para testar ou Cancelar para descartar.</source>
        <translation>布局预览。点击应用进行测试，或点击取消放弃更改。</translation>
    </message>
    <message>
        <source>Não foi possível aplicar a configuração de telas</source>
        <translation>无法应用显示设置</translation>
    </message>
    <message>
        <source>Configuração de telas confirmada.</source>
        <translation>显示设置已确认。</translation>
    </message>
    <message>
        <source>Resolução</source>
        <translation>分辨率</translation>
    </message>
    <message>
        <source>%1 (recomendada)</source>
        <translation>%1（推荐）</translation>
    </message>
    <message>
        <source>Atual → proposto</source>
        <translation>当前设置 → 预览设置</translation>
    </message>
    <message>
        <source>Modo: %1 → %2</source>
        <translation>显示模式：%1 → %2</translation>
    </message>
    <message>
        <source>Escala: %1 → %2%</source>
        <translation>缩放：%1 → %2%</translation>
    </message>
    <message>
        <source>Personalizada</source>
        <translation>自定义</translation>
    </message>
    <message>
        <source>Posição: (%1, %2) → (%3, %4)</source>
        <translation>位置：（%1，%2）→（%3，%4）</translation>
    </message>
    <message>
        <source>Frequência de atualização</source>
        <translation>刷新率</translation>
    </message>
    <message>
        <source>Mostra as frequências disponíveis para a resolução escolhida.</source>
        <translation>显示所选分辨率支持的刷新率。</translation>
    </message>
    <message>
        <source>Nota X11: A escala por saída utiliza transformação de framebuffer XRandR (preservando o modo de vídeo escolhido), não DPI independente por monitor. Escalas &lt; 100% ampliam a área útil; &gt; 100% ampliam elementos por reamostragem.</source>
        <translation>在 X11 下，缩放通过变换帧缓冲区实现，并保留所选显示模式，并非独立调整每块屏幕的原生 DPI。低于 100% 时工作区域扩大；高于 100% 时通过重采样放大画面元素。</translation>
    </message>
</context>
<context>
    <name>dscale::ConfirmScaleDialog</name>
    <message>
        <source>Confirmar nova escala de exibição</source>
        <translation>确认新的显示缩放比例</translation>
    </message>
    <message>
        <source>Reverter agora</source>
        <translation>立即恢复</translation>
    </message>
    <message>
        <source>Manter configuração</source>
        <translation>保留此配置</translation>
    </message>
    <message>
        <source>Confirmar configuração de telas</source>
        <translation>确认显示设置</translation>
    </message>
    <message>
        <source>Deseja manter esta configuração de telas?
A configuração anterior será restaurada automaticamente em %1 s.</source>
        <translation>是否保留此显示设置？
将在 %1 秒后自动恢复之前的设置。</translation>
    </message>
</context>
<context>
    <name>dscale::MonitorCanvasWidget</name>
    <message>
        <source>%1 marcada. Selecione a tela de referência com as setas.</source>
        <translation>已标记 %1。使用方向键选择参照显示器。</translation>
    </message>
</context>
<context>
    <name>LayoutManager</name>
    <message>
        <source>A disposição das telas mudou. Refaça a prévia.</source>
        <translation>显示配置已更改。请重新预览布局。</translation>
    </message>
    <message>
        <source>Desative o espelhamento antes de mover as telas.</source>
        <translation>请先关闭镜像模式，再移动显示器。</translation>
    </message>
    <message>
        <source>Selecione duas telas ativas diferentes.</source>
        <translation>请选择两个不同的活动显示器。</translation>
    </message>
    <message>
        <source>A disposição proposta sobrepõe telas.</source>
        <translation>当前布局会导致显示器重叠。</translation>
    </message>
    <message>
        <source>Uma tela ficaria isolada. Mova primeiro outra tela.</source>
        <translation>此操作会孤立一个显示器。请先移动其他显示器。</translation>
    </message>
    <message>
        <source>Modo de vídeo indisponível para %1.</source>
        <translation>%1 不支持所选显示模式。</translation>
    </message>
</context>
<context>
    <name>XRandRBackend</name>
    <message>
        <source>Modo de vídeo divergente em %1.</source>
        <translation>%1 的实际显示模式与所选模式不符。</translation>
    </message>
</context>
</TS>
