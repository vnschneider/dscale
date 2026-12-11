# Perfis, integração e persistência

Perfis sugeridos (não aplicar automaticamente sem opt-in): Estação de trabalho HDMI 90% / notebook 115%; Leitura HDMI 100% / notebook 125%; Jogos todos 100%; Notebook móvel integrado 115%.

Criar, editar, renomear, duplicar, excluir, aplicar, importar/exportar e associar a combinações de monitores identificados. Validar schema e limites de perfis importados; não executar comandos contidos neles. Monitor ausente ou ambíguo: preservar saídas existentes, apresentar aviso e pedir confirmação quando necessário. Perfil de topologia diferente não deve reorganizar telas inadvertidamente. Preferência por monitor e por topologia são conceitos distintos.

XDG: `${XDG_CONFIG_HOME:-~/.config}/dscale/`, `${XDG_DATA_HOME:-~/.local/share}/dscale/`, `${XDG_STATE_HOME:-~/.local/state}/dscale/`. Schema versionado, gravação atômica, recuperação de arquivo inválido; salvar apenas estado confirmado. Migração opcional da prova de conceito após inspecionar formato e obter consentimento.

Configurações independentes: iniciar com sessão, iniciar minimizado, fechar para bandeja, restaurar último perfil confirmado, reaplicar perfis em hotplug, solicitar confirmação para novas topologias. XDG Autostart via arquivo .desktop no diretório de configuração do usuário; não criar daemon root. Distinguir iniciar aplicativo de aplicar configurações. Padrão conservador: automação desligada até usuário habilitar. Em automação, guardar fallback seguro e mecanismo para pausar; não repetir aplicação em loop. Instância única por sessão gráfica, IPC e lock para transações concorrentes.

## CLI proposta
`dscale --help`, `--version`, `--list`, `--status`, `--status --json`, `--set eDP-1 115`, `--set HDMI-1 90`, `--profile "Estação de trabalho"`, `--reset`, `--tray`, `--diagnose`. Definir semântica de confirmação também no CLI; não permitir bypass silencioso de rollback. Comandos modificadores usam o mesmo backend e coordenação da GUI. Diagnóstico evita expor números de série/EDID bruto por padrão; logs locais sem dados desnecessários.
