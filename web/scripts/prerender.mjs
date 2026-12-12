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

// Preserve clean un-injected Vite HTML shell for live dynamic SSR routes (/support, /support/t/:slug)
const template = fs.readFileSync(path.join(clientDist, 'index.html'), 'utf8')
fs.writeFileSync(path.join(clientDist, '_shell.html'), template, 'utf8')

// Fetch live GitHub contributors at build time (graceful fallback if offline)
let githubSummary = null
try {
  const headers = {
    Accept: 'application/vnd.github+json',
    'User-Agent': 'dscale-web-prerender/0.3.0',
  }
  const [repoRes, contribRes, relRes] = await Promise.all([
    fetch('https://api.github.com/repos/vnschneider/dscale', { headers }),
    fetch('https://api.github.com/repos/vnschneider/dscale/contributors?per_page=36', { headers }),
    fetch('https://api.github.com/repos/vnschneider/dscale/releases/latest', { headers }),
  ])
  if (contribRes.ok) {
    const entries = await contribRes.json()
    const repoJson = repoRes.ok ? await repoRes.json() : {}
    const relJson = relRes.ok ? await relRes.json() : {}
    const contributors = Array.isArray(entries)
      ? entries
          .filter(p => p.type === 'User' && p.login && Number.isSafeInteger(p.id))
          .map(p => ({
            id: p.id,
            login: p.login,
            contributions: Number(p.contributions || 1),
            profileUrl: p.html_url || `https://github.com/${p.login}`,
            avatar: p.avatar_url
              ? `${p.avatar_url}${p.avatar_url.includes('?') ? '&' : '?'}s=96`
              : `https://avatars.githubusercontent.com/u/${p.id}?v=4&s=96`,
          }))
      : []
    if (contributors.length) {
      githubSummary = {
        stars: Number(repoJson.stargazers_count || 0),
        forks: Number(repoJson.forks_count || 0),
        openIssues: Number(repoJson.open_issues_count || 0),
        latestRelease: relJson.tag_name || 'v0.1.0',
        license: repoJson.license?.spdx_id || 'GPL-3.0',
        contributors,
      }
      console.log(`[prerender] Synced ${contributors.length} live GitHub contributor(s) from API.`)
    }
  }
} catch {
  // Offline build uses default fallback until server runtime syncs
}

const { renderPage } = await import(ssrEntryPath)
const { DOCS_META } = await import(path.join(webRoot, 'src', 'generated', 'content-index.js'))

// Prerender static Landing & Wiki routes (Support routes render dynamically with SQLite SSR, with static fallback too)
const routesToPrerender = new Set([
  '/',
  '/docs',
  '/en',
  '/en/docs',
  '/zh-cn',
  '/zh-cn/docs',
])

for (const localeKey of ['br', 'us', 'cn']) {
  for (const doc of DOCS_META[localeKey] || []) {
    routesToPrerender.add(doc.url)
  }
}

const ssrData = githubSummary ? { githubSummary } : {}
const stateScript = githubSummary
  ? `<script>window.__DSCALE_SSR__=${JSON.stringify(ssrData).replace(/</g, '\\u003c')};</script>`
  : ''

for (const route of routesToPrerender) {
  const { appHtml, seo } = await renderPage(route, origin, ssrData)
  const html = template
    .replace('<html lang="pt-BR"', `<html lang="${seo.langAttr}"`)
    .replace('<!--seo-head-->', `${seo.headHtml}${stateScript ? `\n    ${stateScript}` : ''}`)
    .replace('<!--app-html-->', () => appHtml)

  const outFile =
    route === '/'
      ? path.join(clientDist, 'index.html')
      : path.join(clientDist, route.replace(/^\/+/, ''), 'index.html')

  fs.mkdirSync(path.dirname(outFile), { recursive: true })
  fs.writeFileSync(outFile, html, 'utf8')
}

const robotsTxt = `User-agent: *\nAllow: /\nDisallow: /api/\nSitemap: ${origin}/sitemap.xml\n`
fs.writeFileSync(path.join(clientDist, 'robots.txt'), robotsTxt, 'utf8')

console.log(`[prerender] Pre-rendered ${routesToPrerender.size} static routes + _shell.html + robots.txt.`)
