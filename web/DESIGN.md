# DScale na web

A [página do deepin](https://www.deepin.org/en/) apresenta primeiro o produto e depois explica seus recursos por situações de uso. A vitrine do DScale segue essa sequência em uma escala menor: **ver a diferença entre duas telas → reconhecer os controles da janela → entender como reverter → instalar**. O DScale é um projeto independente. O ícone, as capturas e a arte dos monitores são do projeto.

## Superfícies e contraste

- A página tem aparência clara estável, inclusive quando o navegador prefere escuro. O seletor Claro/Escuro muda **a captura da janela**. Configure o provedor de tema junto com as superfícies; trocar só a cor de fundo deixa textos e controles ilegíveis.
- Fundo gelo `#fafcff`, texto principal `#14243a`, secundário `#435670`, azul de ação `#075ec8`. A bancada dos monitores usa azul muito claro; a arte fica dentro das telas. A faixa escura `#142c49` identifica a instalação. Texto claro pertence às superfícies escuras.
- Use a fonte do sistema, títulos com peso médio e poucas linhas, parágrafos curtos. Reserve o maior título para a função do aplicativo. Na primeira dobra, nome, plataforma e ação devem ser legíveis sem interagir.

## Componentes e imagens

- **Lucide React:** contornos de 1,75, tamanho habitual de 20, cor herdada do rótulo. Monitor e notebook identificam saídas; seta diagonal indica destino externo. Não usar ícones decorativos no lugar de textos. O logotipo mantém sua arte original.
- Use os seletores segmentados do Astryx para escolhas mutuamente exclusivas. Preserve seleção por teclado e foco visível. A opção inativa também precisa ser legível.
- A comparação é uma simulação de XRandR. Mantenha sua legenda próxima ao seletor. A imagem da janela é uma captura real com ampliação; reduza primeiro sua moldura, não a área útil da imagem.
- Apresente a reversão como decisão do usuário. O histórico de travamento e os detalhes de teste pertencem ao relatório vinculado.

## Revisão visual

Na navegação, agrupar os destinos internos e separar idioma e repositório. Usar a marca GitHub do **Primer Octicons** nos destinos da plataforma; os ícones de ação continuam em Lucide. A seção de contribuição segue o padrão de reconhecimento nominal do [All Contributors](https://allcontributors.org/): avatar, nome e perfil. Aqui a lista automática representa apenas commits, não todas as formas de colaboração. Há crédito local no HTML estático caso a API pública esteja indisponível. O rodapé mantém a autoria e a licença independentes dessa contagem.

Verificar a página com preferências **clara e escura** do navegador, da navegação ao rodapé. Conferir os dois estados dos seletores, foco de teclado e contraste mínimo de 4,5:1 para texto comum. A 390 px e nas três línguas, rótulos, percentuais e comandos devem caber sem rolagem horizontal.
