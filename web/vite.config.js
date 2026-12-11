import { createServer, defineConfig, loadEnv } from 'vite'
import { metadata, locales } from './src/page.js'

export default defineConfig(({ mode }) => {
  const { SITE_URL } = loadEnv(mode, process.cwd(), 'SITE_')
  const origin = SITE_URL && new URL(SITE_URL)
  if (origin && (origin.protocol !== 'https:' || origin.href !== `${origin.origin}/`)) {
    throw new Error('SITE_URL must be an HTTPS origin without a subpath.')
  }
  return {
    build: { rollupOptions: { input: ['index.html', 'en/index.html', 'zh-cn/index.html'] } },
    plugins: [{
      name: 'dscale-static-pages',
      transformIndexHtml: {
        order: 'pre',
        async handler(html, { filename, server }) {
          const lang = Object.keys(locales).find(code => code !== 'pt-BR' && filename.endsWith(`${locales[code]}index.html`)) || 'pt-BR'
          const renderer = server || await createServer({ configFile: false, server: { middlewareMode: true, hmr: false, watch: null }, appType: 'custom' })
          try {
            const { render } = await renderer.ssrLoadModule('/src/render.jsx')
            return html.replace('<!--metadata-->', metadata(lang, origin?.origin))
              .replace('<!--showcase-->', () => `<div id="showcase" data-origin="${origin?.origin || ''}">${render(lang, origin?.origin)}</div>`)
          } finally {
            if (!server) await renderer.close()
          }
        },
      },
      generateBundle() {
        let robots = 'User-agent: *\nAllow: /\n'
        if (origin) {
          robots += `Sitemap: ${origin.origin}/sitemap.xml\n`
          const urls = Object.values(locales).map(path => `<url><loc>${origin.origin}${path}</loc></url>`).join('')
          this.emitFile({ type: 'asset', fileName: 'sitemap.xml', source: `<?xml version="1.0" encoding="UTF-8"?><urlset xmlns="http://www.sitemaps.org/schemas/sitemap/0.9">${urls}</urlset>` })
        }
        this.emitFile({ type: 'asset', fileName: 'robots.txt', source: robots })
      },
    }],
  }
})
