# Backend XRandR

## Descoberta e escala real
Consultar XRRGetScreenResourcesCurrent, XRRGetOutputInfo, XRRGetCrtcInfo, XRRGetCrtcTransform e propriedades EDID (verificar disponibilidade e versão RandR). Identificar saídas conectadas, ativas/inativas, CRTC, modo, frequência real, posição, rotação/reflexão, primária, tamanho físico, PPI, transformação corrente, filtro e panning. Na prototipagem, xrandr --verbose é fallback; tratar locale e falhas de parsing. Diferenciar CurrentTransform de PendingTransform quando aplicável.

Para matriz uniforme diagonal simples, fator t = 100 / escala percentual; escala = 100 / t. Exemplos: 90% → 1,111111; 100% → 1; 110% → 0,909091; 115% → 0,869565; 125% → 0,8. Usar tolerância adequada a ponto fixo; não apresentar precisão falsa. Para matriz não uniforme, cisalhamento, perspectiva, combinação de transformações ou estado desconhecido, indicar “personalizada” ou “indeterminada”; não substituir automaticamente. A escala global do Deepin é outra variável e deve aparecer separadamente. Escala RandR é relativa ao framebuffer, não medida direta do tamanho visual de cada aplicação.

## Geometria e aplicação
- Faixa inicial proposta 80–200%, passo 1%, condicionada a validação do hardware e limites do framebuffer.
- Preservar modo físico, frequência, rotação, primária e disposição atual sempre que possível. Calcular limites lógicos considerando a matriz, arredondamento, deslocamento, panning, coordenadas e restrições RandR. Evitar sobreposição, recortes e regiões inacessíveis ao cursor. Não forçar layout horizontal.
- Considerar espelhamento e CRTC compartilhado: escala independente pode ser impossível; explicar e bloquear operação incompatível.
- Calcular e validar tamanho máximo/mínimo do framebuffer; planejar ordem de redimensionamento e alteração dos CRTCs, verificar retorno de cada operação e estado real após execução. Não assumir atomicidade de uma série de operações RandR.
- Não reativar saídas desligadas pelo usuário, nem alterar configurações desconhecidas sem consentimento.
- Escalas abaixo de 100% aumentam a área lógica com reamostragem; acima de 100% a reduzem. Pode haver desfoque, custo gráfico, limitações de cursor e captura. Mostrar aviso breve e permitir reset.

## Hotplug e sincronização
Assinar eventos RandR com XRRSelectInput (screen/CRTC/output/property conforme suporte) em conexão X11 integrada ao event loop Qt. Avaliar QSocketNotifier em conexão X própria ou integração nativa Qt. Debounce de eventos em rajada (por exemplo 300–800 ms, ajustável após testes); reconsultar inventário e comparar snapshots. Detectar alteração externa, mudança de modo/Hz, primária, posição, transformações e retorno de suspensão. Nem toda alteração precisa emitir evento específico: validar em hardware; usar reconciliação limitada quando necessário, não polling constante. Evitar realimentação dos próprios eventos e reentrância de transações.

## Identidade
Usar EDID (fabricante/modelo/serial/hash) com fallback de conector e contexto. EDIDs podem faltar ou ser duplicados; distinguir monitores idênticos com porta/topologia, indicar ambiguidades e não aplicar perfil incerto automaticamente. Monitor novo preserva estado detectado. Saída desconectada não deve receber comandos. Identidade persistente não é nome fixo de HDMI/DP.

## Wayland
Detectar sessão real e recusar escrita via XRandR em XWayland. Backend futuro separado para compositor compatível; não prometer suporte atual ao Treeland.
