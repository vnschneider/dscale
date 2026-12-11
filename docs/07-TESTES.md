# Testes e critérios de aceitação

Registrar ambiente, comando, resultado, data, falhas e limitações. Separar testes unitários, integração e testes físicos; não marcar como aprovados sem execução.

| Área | Cenários obrigatórios |
|---|---|
| Matemática | conversão 80–200%, arredondamento, matriz personalizada, limites de framebuffer, coordenadas negativas e rotação |
| Inventário | uma, duas e três ou mais telas; saída conectada porém desativada; EDID ausente/duplicado; espelhamento |
| Hotplug | conectar/desconectar com janela aberta ou bandeja; reconectar em outra porta; rajada de eventos; suspensão/retomada |
| Estado | alteração externa pelo xrandr; mudança de resolução, Hz, primária e layout; leitura de escala real após reinício |
| Escala | referência HDMI 90% e eDP 115%; preservar resolução física, Hz, cursor acessível e disposição; testar 100%, abaixo e acima |
| Segurança | timeout 15 s; cancelamento; erro parcial; falha da GUI; hotplug durante confirmação; snapshot inválido; concorrência |
| Perfis | criação/importação/exportação, monitor ausente/ambíguo, persistir apenas confirmado, desligar automação |
| Desktop | temas claro/escuro, teclado, bandeja ausente, instância única, autostart ligado/desligado |
| Compatibilidade | X11 real, recusa de Wayland/XWayland; Steam/Proton, navegador, apps Qt, captura de tela |
| Distribuição | build limpo, instalação DEB por método suportado, atualização e desinstalação sem alterações indevidas |
| Desempenho | CPU e memória janela aberta e minimizada; ausência de polling intenso e loops; medir em repouso após estabilização |

Aceitação mínima: escala 90/115 funciona no hardware de referência, app lê estado real (inclusive mudanças externas), hotplug não deixa tela inutilizável, bandeja troca presets, rollback validado, instalação reproduzível. O usuário deve conseguir voltar a 100% sem depender da GUI. Não alegar que nitidez ou compatibilidade universal foram garantidas.
