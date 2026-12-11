# Segurança e recuperação

Tratar alterações como transações compensáveis, não como atomicidade garantida do XRandR. Capturar configuração real completa: saídas/CRTC/modos, geometria, primária, matriz e filtro, rotação/reflexão, panning e framebuffer. Validar plano e identidade da topologia. Preparar watchdog separado antes de qualquer escrita. Aplicar com verificação de retorno e releitura; mostrar confirmação de 15 segundos (manter/reverter). Timeout, erro parcial, encerramento ou falha da GUI devem disparar rollback independente, quando sessão X e topologia permitirem. Não persistir mudanças não confirmadas.

Watchdog precisa ter acesso à mesma sessão X autorizada, snapshot seguro, protocolo de confirmação explícito e timeout monotônico. Não executar como root. Testar encerramento abrupto da janela; não prometer recuperação se o próprio servidor X falhar. Hotplug durante transação invalida snapshot integral: restaurar apenas o que continua válido ou plano seguro para as saídas restantes. Nunca desligar todas as telas. Se não houver saída ativa recuperável, informar erro sem entrar em loop. Nunca restaurar topologia antiga cegamente.

Oferecer recuperação pela CLI (`dscale --reset`) e instruções manuais. Exemplo de recuperação parcial para a máquina de referência, somente em sessão X11 e com saídas ativas:
```sh
xrandr --output eDP-1 --scale 1x1 --output HDMI-1 --scale 1x1
```
Isso restaura fatores, não necessariamente posições/framebuffer/panning; consultar `xrandr --verbose` e reconstruir layout seguro conforme estado real. Não executar automaticamente o exemplo. Testes de risco somente com consentimento, acesso alternativo e trabalhos salvos. Confirmar que alterações não entram em disputa com o gerenciador de monitores do Deepin.
