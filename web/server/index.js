import fs from 'node:fs'
import path from 'node:path'
import { fileURLToPath } from 'node:url'
import { Hono } from 'hono'
import { serve } from '@hono/node-server'
import { getDb, listHardwareReports, readCache, writeCache } from './db.js'

const __dirname = path.dirname(fileURLToPath(import.meta.url))
const webRoot = path.resolve(__dirname, '..')
const clientDist = path.join(webRoot, 'dist', 'client')
const ssrEntryPath = path.join(webRoot, 'dist', 'ssr', 'entry-server.js')

const MIME_TYPES = {
  '.html': 'text/html; charset=utf-8',
  '.js': 'application/javascript; charset=utf-8',
  '.mjs': 'application/javascript; charset=utf-8',
  '.css': 'text/css; charset=utf-8',
  '.json': 'application/json; charset=utf-8',
  '.svg': 'image/svg+xml',
  '.png': 'image/png',
  '.jpg': 'image/jpeg',
  '.jpeg': 'image/jpeg',
  '.webp': 'image/webp',
  '.txt': 'text/plain; charset=utf-8',
  '.xml': 'application/xml; charset=utf-8',
  '.sh': 'text/x-shellscript; charset=utf-8',
  '.ico': 'image/x-icon',
}

const DEFAULT_GH_SUMMARY = {
  openIssues: 0,
  latestRelease: 'v0.1.0',
  contributors: [{ login: 'vnschneider', avatar: '/media/vnschneider.jpg' }],
}

async function fetchGithubSummary() {
  const cached = readCache('github_summary', 5 * 60 * 1000)
  if (cached?.fresh) return cached.data

  const repoSlug = process.env.GITHUB_REPO || 'vnschneider/dscale'
  const headers = {
    Accept: 'application/vnd.github+json',
    'User-Agent': 'dscale-web-server/0.2.0',
  }
  if (process.env.GITHUB_TOKEN) {
    headers.Authorization = `Bearer ${process.env.GITHUB_TOKEN}`
  }

  try {
    const [repoRes, contribRes] = await Promise.all([
      fetch(`https://api.github.com/repos/${repoSlug}`, { headers }),
      fetch(`https://api.github.com/repos/${repoSlug}/contributors?per_page=12`, { headers }),
    ])

    let openIssues = cached?.data?.openIssues ?? DEFAULT_GH_SUMMARY.openIssues
    if (repoRes.ok) {
      const repoJson = await repoRes.json()
      if (typeof repoJson.open_issues_count === 'number') {
        openIssues = repoJson.open_issues_count
      }
    }

    let contributors = cached?.data?.contributors ?? DEFAULT_GH_SUMMARY.contributors
    if (contribRes.ok) {
      const entries = await contribRes.json()
      const valid = entries
        .filter(p => p.type === 'User' && p.login && Number.isSafeInteger(p.id))
        .map(p => ({
          login: p.login,
          avatar:
            p.login === 'vnschneider'
              ? '/media/vnschneider.jpg'
              : `https://avatars.githubusercontent.com/u/${p.id}?s=96`,
        }))
      if (valid.length) contributors = valid
    }

    const payload = {
      openIssues,
      latestRelease: 'v0.1.0',
      contributors,
    }
    writeCache('github_summary', payload)
    return payload
  } catch {
    return cached?.data || DEFAULT_GH_SUMMARY
  }
}

// Initialize SQLite on boot
getDb()

const app = new Hono()

// API Endpoints
app.get('/api/health', c =>
  c.json({
    ok: true,
    service: 'dscale-web',
    version: '0.2.0',
    sqlite: true,
  }),
)

app.get('/api/github/summary', async c => {
  const summary = await fetchGithubSummary()
  c.header('Cache-Control', 'public, max-age=60')
  return c.json(summary)
})

app.get('/api/hardware-matrix', c => {
  const items = listHardwareReports()
  return c.json({ items })
})

// Short country-code URL aliases (/br, /us, /cn)
app.get('/br', c => c.redirect('/', 302))
app.get('/us', c => c.redirect('/en', 302))
app.get('/cn', c => c.redirect('/zh-cn', 302))

// Static & Pre-rendered SSG File Serving + SSR Fallback
app.get('*', async c => {
  const urlObj = new URL(c.req.url)
  const reqPath = decodeURIComponent(urlObj.pathname)
  const safeRel = path.normalize(reqPath).replace(/^(\.\.(\/|\\|$))+/, '').replace(/^\/+/, '')

  const candidates = [
    path.join(clientDist, safeRel),
    path.join(clientDist, safeRel, 'index.html'),
  ]

  for (const filePath of candidates) {
    if (!filePath.startsWith(clientDist)) continue
    if (fs.existsSync(filePath) && fs.statSync(filePath).isFile()) {
      const ext = path.extname(filePath).toLowerCase()
      const mime = MIME_TYPES[ext] || 'application/octet-stream'
      const cacheControl = safeRel.startsWith('assets/')
        ? 'public, max-age=31536000, immutable'
        : 'public, max-age=60'
      const body = fs.readFileSync(filePath)
      return new Response(body, {
        status: 200,
        headers: {
          'Content-Type': mime,
          'Cache-Control': cacheControl,
        },
      })
    }
  }

  // Dynamic SSR fallback if route wasn't pre-rendered
  if (fs.existsSync(ssrEntryPath)) {
    const { renderPage } = await import(ssrEntryPath)
    const origin = (process.env.SITE_URL || 'https://dscale.fabitz.com.br').replace(/\/+$/, '')
    const template = fs.readFileSync(path.join(clientDist, 'index.html'), 'utf8')
    const { appHtml, seo } = await renderPage(reqPath, origin)
    const html = template
      .replace('<html lang="pt-BR"', `<html lang="${seo.langAttr}"`)
      .replace('<!--seo-head-->', seo.headHtml)
      .replace('<!--app-html-->', () => appHtml)
    return c.html(html, 200)
  }

  return c.text('Not Found', 404)
})

const port = Number(process.env.PORT || 80)
serve({ fetch: app.fetch, port }, info => {
  console.log(`[dscale-web] Listening on http://0.0.0.0:${info.port}`)
})
