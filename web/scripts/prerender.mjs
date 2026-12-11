import fs from 'node:fs'
import path from 'node:path'
import { fileURLToPath } from 'node:url'
import { loadEnv } from 'vite'

const __dirname = path.dirname(fileURLToPath(import.meta.url))
const webRoot = path.resolve(__dirname, '..')
const clientDist = path.join(webRoot, 'dist', 'client')
const ssrEntryPath = path.join(webRoot, 'dist', 'ssr', 'entry-server.js')

const env = loadEnv('production', webRoot, 'SITE_')
const origin = (process.env.SITE_URL || env.SITE_URL || 'https://dscale.fabitz.com.br').replace(
  /\/+$/,
  '',
)

const template = fs.readFileSync(path.join(clientDist, 'index.html'), 'utf8')
const { renderPage } = await import(ssrEntryPath)
const { DOCS_META } = await import(path.join(webRoot, 'src', 'generated', 'content-index.js'))

const routesToPrerender = new Set([
  '/',
  '/docs',
  '/support',
  '/en',
  '/en/docs',
  '/en/support',
  '/zh-cn',
  '/zh-cn/docs',
  '/zh-cn/support',
])

for (const localeKey of ['br', 'us', 'cn']) {
  for (const doc of DOCS_META[localeKey] || []) {
    routesToPrerender.add(doc.url)
  }
}

for (const route of routesToPrerender) {
  const { appHtml, seo } = await renderPage(route, origin)
  const html = template
    .replace('<html lang="pt-BR"', `<html lang="${seo.langAttr}"`)
    .replace('<!--seo-head-->', seo.headHtml)
    .replace('<!--app-html-->', () => appHtml)

  const outFile =
    route === '/'
      ? path.join(clientDist, 'index.html')
      : path.join(clientDist, route.replace(/^\/+/, ''), 'index.html')

  fs.mkdirSync(path.dirname(outFile), { recursive: true })
  fs.writeFileSync(outFile, html, 'utf8')
}

// Emit sitemap.xml & robots.txt
const sitemapUrls = Array.from(routesToPrerender)
  .map(r => {
    const loc = r === '/' ? `${origin}/` : `${origin}${r}`
    return `  <url><loc>${loc}</loc></url>`
  })
  .join('\n')

const sitemapXml = `<?xml version="1.0" encoding="UTF-8"?>\n<urlset xmlns="http://www.sitemaps.org/schemas/sitemap/0.9">\n${sitemapUrls}\n</urlset>\n`
fs.writeFileSync(path.join(clientDist, 'sitemap.xml'), sitemapXml, 'utf8')

const robotsTxt = `User-agent: *\nAllow: /\nSitemap: ${origin}/sitemap.xml\n`
fs.writeFileSync(path.join(clientDist, 'robots.txt'), robotsTxt, 'utf8')

console.log(`[prerender] Pre-rendered ${routesToPrerender.size} localized routes + sitemap.xml + robots.txt.`)
