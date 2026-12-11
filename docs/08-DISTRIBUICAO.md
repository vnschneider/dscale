# Build, empacotamento e distribuição

Estrutura sugerida: src/backend, src/core, src/ui, src/tray, src/cli, src/watchdog, tests, resources/icons, translations, packaging/debian, docs. CMake com dependências declaradas, builds fora da árvore, CTest e versão semântica. Verificar targets e bibliotecas DTK do sistema, evitar bibliotecas vendorizadas sem necessidade. Usar git e commits por etapa.

Entregar DEB amd64, arquivo desktop, ícones SVG/PNG, AppStream, traduções, README, CHANGELOG, licença aberta compatível com dependências, instruções de build/instalação/remoção/recuperação. Escolher identificador desktop/AppStream estável após verificar namespace e nome. Não usar marca Deepin para sugerir autoria oficial. Verificar disponibilidade de DScale antes de publicação pública.

Instalação no Deepin Solid: usar método suportado pela distribuição; não remontar /usr, não desativar proteção. Modo desenvolvimento/local em ~/.local ou diretório de build, sem sobrescrever prova de conceito existente. Dependências instaladas apenas com autorização. Não utilizar sudo na execução normal. Desinstalação deve remover autostart criado pelo app e oferecer opção explícita de manter/apagar perfis; nunca apagar arquivos não pertencentes ao aplicativo. Não resetar telas silenciosamente durante remoção.

Referências adicionais: https://specifications.freedesktop.org/desktop-entry-spec/latest/ ; https://specifications.freedesktop.org/basedir-spec/latest/ ; https://www.freedesktop.org/wiki/Specifications/autostart-spec/ . Conferir documentação atual durante implementação.
