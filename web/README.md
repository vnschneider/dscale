# Site do DScale

Vitrine estática em português (`/`), inglês (`/en/`) e chinês simplificado (`/zh-cn/`). O Vite gera o HTML de cada idioma com i18next, incluindo os metadados. TanStack Store sincroniza as duas telas da simulação e a seleção de tema da captura. Não há backend ou acesso ao display do visitante.

```sh
cd web
npm ci
npm run dev
```

O domínio de produção é `https://dscale.fabitz.com.br`, definido em `.env.production`. No Coolify, a aplicação usa o build pack Dockerfile com `/web` como diretório base e porta interna `80`. O Dockerfile gera `dist/` com Node.js 24 e serve os arquivos com Nginx, incluindo `index.html` por diretório. Para conferir o resultado localmente, use `npm run build` e `npm run preview`.

O build com `SITE_URL` gera canonical, hreflang, sitemap, Open Graph com URLs absolutas e o comando de instalação apontando para o script no seu domínio. Sem domínio, a prévia oferece o `.deb` e o comando APT local. Edite os textos em `src/locales/`; mantenha as mesmas chaves nos três idiomas.

## Assets e release

Referências de apresentação: [Loupe, no GNOME Apps](https://apps.gnome.org/Loupe/) para a explicação curta com instalação e contribuição distintas; [Krita](https://krita.org/en/) para a apresentação visual do produto e da licença. As imagens do DScale são próprias.

- `public/media/dscale.svg`: ícone do projeto. `tide.webp`: paisagem original para a comparação ilustrada. `share.png`: cartão social 1200 × 630.
- As capturas WebP de tema e confirmação são da interface Qt/DTK da versão 0.1.0, em português, renderizadas com uma configuração simulada de dois monitores. Não são fotos do hardware.
- O instalador usa APT no Deepin 25 amd64. Em uma nova release, atualize versão e links em `src/page.js`, pacote e SHA-256 em `public/install.sh`. O script só chama o APT após verificar o download.
