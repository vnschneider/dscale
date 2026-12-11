# Arquitetura e tecnologias

Preferência: C++17/20, Qt 6, DTK 6, CMake, libX11/libXrandr. Avaliar Qt Widgets + DTK Widgets versus Qt Quick + DTK Declarative conforme pacotes realmente disponíveis. Não misturar versões incompatíveis. D-Bus apenas quando necessário, QSettings ou JSON versionado para configuração. Consultar pacotes com apt-cache e dpkg; usar somente repositórios do Deepin. Confirmar versão, nomes de targets CMake, ABI e suporte de bandeja antes de escolher.

## Componentes
- DisplayBackend: contrato abstrato de inventário, leitura, eventos, validação, aplicação e restauração.
- XRandRBackend: implementação X11 e integração de eventos.
- MonitorManager: identidade, inventário e correspondência de EDIDs.
- ScaleManager e LayoutManager: transformação, geometria, limites e plano de aplicação.
- EventWatcher: debounce e reconciliação de eventos, suspensão e hotplug.
- ProfileManager / ConfigManager: perfis e preferências, migração e gravação atômica.
- RollbackManager / watchdog separado: snapshot e recuperação sem interface gráfica.
- TrayManager, MainWindow, SettingsWindow: interface desacoplada do backend.
- CLI e IPC: reutilizam serviços e serializam operações com a instância ativa.

Modelo: estado observado do X11 separado de alterações pendentes e preferências persistidas. Atualizações imutáveis ou snapshots consistentes; sinalização Qt para UI. Erros tipados e mensagens traduzíveis. Evitar executar shell com dados fornecidos pelo usuário. Se usar xrandr provisoriamente, usar QProcess com argumentos separados, saída e código de retorno verificados e timeout.

## Referências para verificar
- https://github.com/linuxdeepin/dtk
- https://github.com/linuxdeepin/dtkwidget
- https://docs.deepin.org/
- https://doc.qt.io/qt-6/qsystemtrayicon.html
- https://www.x.org/releases/current/doc/randrproto/randrproto.txt
- https://manpages.debian.org/trixie/x11-xserver-utils/xrandr.1.en.html

Estas são referências de investigação, não confirmação de compatibilidade com os pacotes instalados.
