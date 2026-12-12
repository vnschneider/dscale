import fs from 'node:fs'
import path from 'node:path'
import { fileURLToPath } from 'node:url'
import { Hono } from 'hono'
import { serve } from '@hono/node-server'
import {
  createSupportReply,
  createSupportTopic,
  getDb,
  getSupportTopicBySlug,
  listAllTopicSlugsForSitemap,
  listHardwareReports,
  listSupportTopics,
  readCache,
  toggleReplySolution,
  upvoteSupportTopic,
  writeCache,
} from './db.js'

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
  '.woff2': 'font/woff2',
  '.txt': 'text/plain; charset=utf-8',
  '.xml': 'application/xml; charset=utf-8',
  '.sh': 'text/x-shellscript; charset=utf-8',
  '.ico': 'image/x-icon',
}

// Fallback used ONLY if GitHub API is completely unreachable on first cold boot
const DEFAULT_GH_SUMMARY = {
  stars: 0,
  forks: 0,
  openIssues: 0,
  latestRelease: 'v0.1.0',
  license: 'GPL-3.0',
  contributors: [
    {
      id: 1,
      login: 'vnschneider',
      contributions: 1,
      profileUrl: 'https://github.com/vnschneider',
      avatar: 'https://github.com/vnschneider.png?size=96',
    },
  ],
}

// Simple per-IP token bucket for write endpoints
const writeBuckets = new Map()
function checkRateLimit(ip, limit = 8, windowMs = 10 * 60 * 1000) {
  const now = Date.now()
  const entry = writeBuckets.get(ip)
  if (!entry || now - entry.start > windowMs) {
    writeBuckets.set(ip, { start: now, count: 1 })
    return true
  }
  if (entry.count >= limit) return false
  entry.count += 1
  return true
}

function getClientIp(c) {
  const xff = c.req.header('x-forwarded-for')
  if (xff) return xff.split(',')[0].trim()
  return c.req.header('x-real-ip') || 'local'
}

/**
 * 100% Automated GitHub Sync (No manual local avatar files!)
 * Pulls live contributors, avatar_url, stars, forks, open issues, and latest release tag
 * directly from GitHub's REST API, caching in SQLite (TTL 10 min) with background refresh.
 */
async function fetchGithubSummary({ force = false } = {}) {
  const cached = readCache('github_summary_v2', 10 * 60 * 1000)
  if (!force && cached?.fresh) return cached.data

  const repoSlug = process.env.GITHUB_REPO || 'vnschneider/dscale'
  const headers = {
    Accept: 'application/vnd.github+json',
    'User-Agent': 'dscale-web-server/0.3.0',
  }
  if (process.env.GITHUB_TOKEN) {
    headers.Authorization = `Bearer ${process.env.GITHUB_TOKEN}`
  }

  try {
    const [repoRes, contribRes, releaseRes] = await Promise.all([
      fetch(`https://api.github.com/repos/${repoSlug}`, { headers }),
      fetch(`https://api.github.com/repos/${repoSlug}/contributors?per_page=36`, { headers }),
      fetch(`https://api.github.com/repos/${repoSlug}/releases/latest`, { headers }),
    ])

    let stars = cached?.data?.stars ?? DEFAULT_GH_SUMMARY.stars
    let forks = cached?.data?.forks ?? DEFAULT_GH_SUMMARY.forks
    let openIssues = cached?.data?.openIssues ?? DEFAULT_GH_SUMMARY.openIssues
    let license = cached?.data?.license ?? DEFAULT_GH_SUMMARY.license

    if (repoRes.ok) {
      const repoJson = await repoRes.json()
      if (typeof repoJson.stargazers_count === 'number') stars = repoJson.stargazers_count
      if (typeof repoJson.forks_count === 'number') forks = repoJson.forks_count
      if (typeof repoJson.open_issues_count === 'number') openIssues = repoJson.open_issues_count
      if (repoJson.license?.spdx_id && repoJson.license.spdx_id !== 'NOASSERTION') {
        license = repoJson.license.spdx_id
      }
    }

    let latestRelease = cached?.data?.latestRelease ?? DEFAULT_GH_SUMMARY.latestRelease
    if (releaseRes.ok) {
      const relJson = await releaseRes.json()
      if (relJson.tag_name) latestRelease = relJson.tag_name
    }

    let contributors = cached?.data?.contributors ?? DEFAULT_GH_SUMMARY.contributors
    if (contribRes.ok) {
      const entries = await contribRes.json()
      if (Array.isArray(entries)) {
        const valid = entries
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
        if (valid.length) contributors = valid
      }
    }

    const payload = {
      stars,
      forks,
      openIssues,
      latestRelease,
      license,
      contributors,
      syncedAt: new Date().toISOString(),
    }
    writeCache('github_summary_v2', payload)
    return payload
  } catch {
    return cached?.data || DEFAULT_GH_SUMMARY
  }
}

// Boot SQLite & warm GitHub contributor cache in background
getDb()
fetchGithubSummary().catch(() => {})

const app = new Hono()

// Health & GitHub Automated Pulse
app.get('/api/health', c =>
  c.json({
    ok: true,
    service: 'dscale-web',
    version: '0.3.0',
    sqlite: true,
  }),
)

app.get('/api/github/summary', async c => {
  const summary = await fetchGithubSummary()
  c.header('Cache-Control', 'public, max-age=120, stale-while-revalidate=600')
  return c.json(summary)
})

app.get('/api/hardware-matrix', c => {
  const items = listHardwareReports()
  return c.json({ items })
})

// Interactive Community Support Forum API
app.get('/api/support/topics', c => {
  const q = c.req.query('q') || ''
  const category = c.req.query('category') || 'all'
  const status = c.req.query('status') || 'all'
  const topics = listSupportTopics({ q, category, status })
  return c.json({ topics })
})

app.get('/api/support/topics/:slug', c => {
  const slug = c.req.param('slug')
  const detail = getSupportTopicBySlug(slug, { incrementView: true })
  if (!detail) return c.json({ error: 'Topic not found' }, 404)
  return c.json(detail)
})

app.post('/api/support/topics', async c => {
  const ip = getClientIp(c)
  if (!checkRateLimit(ip, 6)) {
    return c.json({ error: 'Rate limit exceeded. Try again in a few minutes.' }, 429)
  }
  const body = await c.req.json().catch(() => null)
  if (!body || body.website_url) {
    return c.json({ error: 'Invalid request payload.' }, 400)
  }
  try {
    const created = createSupportTopic({
      title: body.title,
      category: body.category,
      locale: body.locale,
      authorName: body.authorName,
      authorGithub: body.authorGithub,
      body: body.body,
      diagnoseRaw: body.diagnoseRaw,
    })
    return c.json(created, 201)
  } catch (err) {
    return c.json({ error: err.message || 'Could not create topic' }, 400)
  }
})

app.post('/api/support/topics/:slug/replies', async c => {
  const ip = getClientIp(c)
  if (!checkRateLimit(ip, 12)) {
    return c.json({ error: 'Rate limit exceeded.' }, 429)
  }
  const slug = c.req.param('slug')
  const body = await c.req.json().catch(() => null)
  if (!body || body.website_url) {
    return c.json({ error: 'Invalid request payload.' }, 400)
  }
  try {
    const updated = createSupportReply(slug, {
      authorName: body.authorName,
      authorGithub: body.authorGithub,
      body: body.body,
      proposeSolution: Boolean(body.proposeSolution),
    })
    return c.json(updated, 201)
  } catch (err) {
    const status = err.message === 'NOT_FOUND' ? 404 : 400
    return c.json({ error: err.message }, status)
  }
})

app.post('/api/support/topics/:slug/upvote', c => {
  const ip = getClientIp(c)
  if (!checkRateLimit(ip, 25)) return c.json({ error: 'Rate limit exceeded' }, 429)
  const updated = upvoteSupportTopic(c.req.param('slug'))
  if (!updated) return c.json({ error: 'Not found' }, 404)
  return c.json(updated)
})

app.post('/api/support/topics/:slug/replies/:replyId/solution', c => {
  const ip = getClientIp(c)
  if (!checkRateLimit(ip, 15)) return c.json({ error: 'Rate limit exceeded' }, 429)
  try {
    const updated = toggleReplySolution(c.req.param('slug'), c.req.param('replyId'))
    return c.json(updated)
  } catch {
    return c.json({ error: 'Not found' }, 404)
  }
})

// Dynamic SEO Sitemap — merges all static localized pages + every indexable community topic!
app.get('/sitemap.xml', c => {
  const origin = (process.env.SITE_URL || 'https://dscale.fabitz.com.br').replace(/\/+$/, '')
  const staticPaths = [
    '/',
    '/docs',
    '/docs/getting-started',
    '/docs/desktop-guide',
    '/docs/cli-reference',
    '/docs/safety-and-recovery',
    '/docs/internals',
    '/support',
    '/en',
    '/en/docs',
    '/en/docs/getting-started',
    '/en/docs/desktop-guide',
    '/en/docs/cli-reference',
    '/en/docs/safety-and-recovery',
    '/en/docs/internals',
    '/en/support',
    '/zh-cn',
    '/zh-cn/docs',
    '/zh-cn/docs/getting-started',
    '/zh-cn/docs/desktop-guide',
    '/zh-cn/docs/cli-reference',
    '/zh-cn/docs/safety-and-recovery',
    '/zh-cn/docs/internals',
    '/zh-cn/support',
  ]

  const topics = listAllTopicSlugsForSitemap()
  const urls = [
    ...staticPaths.map(p => `  <url><loc>${origin}${p}</loc></url>`),
    ...topics.flatMap(t => [
      `  <url><loc>${origin}/support/t/${encodeURIComponent(t.slug)}</loc><lastmod>${t.updated_at}</lastmod></url>`,
      `  <url><loc>${origin}/en/support/t/${encodeURIComponent(t.slug)}</loc><lastmod>${t.updated_at}</lastmod></url>`,
      `  <url><loc>${origin}/zh-cn/support/t/${encodeURIComponent(t.slug)}</loc><lastmod>${t.updated_at}</lastmod></url>`,
    ]),
  ].join('\n')

  const xml = `<?xml version="1.0" encoding="UTF-8"?>\n<urlset xmlns="http://www.sitemaps.org/schemas/sitemap/0.9">\n${urls}\n</urlset>\n`
  return new Response(xml, {
    status: 200,
    headers: {
      'Content-Type': 'application/xml; charset=utf-8',
      'Cache-Control': 'public, max-age=300',
    },
  })
})

// Short country-code URL aliases (/br, /us, /cn)
app.get('/br', c => c.redirect('/', 302))
app.get('/us', c => c.redirect('/en', 302))
app.get('/cn', c => c.redirect('/zh-cn', 302))

function matchDynamicSupportPath(pathname) {
  const clean = pathname.replace(/\/+$/, '') || '/'
  const topicMatch = clean.match(/^(?:\/(en|zh-cn))?\/support\/t\/([^/]+)$/)
  if (topicMatch) {
    return { kind: 'topic', slug: decodeURIComponent(topicMatch[2]) }
  }
  if (clean === '/support' || clean === '/en/support' || clean === '/zh-cn/support') {
    return { kind: 'support-index' }
  }
  return null
}

async function renderDynamicSsrResponse(c, reqUrl, dynMatch) {
  const { renderPage } = await import(ssrEntryPath)
  const origin = (process.env.SITE_URL || 'https://dscale.fabitz.com.br').replace(/\/+$/, '')
  const template = fs.readFileSync(path.join(clientDist, 'index.html'), 'utf8')
  const urlObj = new URL(reqUrl)

  const githubSummary = await fetchGithubSummary()
  const ssrData = { githubSummary }
  let statusCode = 200

  if (dynMatch?.kind === 'topic') {
    const detail = getSupportTopicBySlug(dynMatch.slug, { incrementView: true })
    if (detail) {
      ssrData.topicDetail = detail
    } else {
      statusCode = 404
    }
  } else if (dynMatch?.kind === 'support-index') {
    const q = urlObj.searchParams.get('q') || ''
    const category = urlObj.searchParams.get('category') || 'all'
    const status = urlObj.searchParams.get('status') || 'all'
    ssrData.supportTopics = listSupportTopics({ q, category, status })
    ssrData.hardwareMatrix = listHardwareReports()
    ssrData.hasSearchQuery = Boolean(q || category !== 'all' || status !== 'all')
  }

  const fullPathWithSearch = urlObj.pathname + urlObj.search
  const { appHtml, seo } = await renderPage(fullPathWithSearch, origin, ssrData)
  const serializedState = JSON.stringify(ssrData).replace(/</g, '\\u003c')
  const stateScript = `<script>window.__DSCALE_SSR__=${serializedState};</script>`

  // Replace pre-baked head tags in clientDist/index.html or template placeholders cleanly
  let rawTemplate = fs.existsSync(path.join(clientDist, '_shell.html'))
    ? fs.readFileSync(path.join(clientDist, '_shell.html'), 'utf8')
    : template

  const html = rawTemplate
    .replace('<html lang="pt-BR"', `<html lang="${seo.langAttr}"`)
    .replace('<!--seo-head-->', `${seo.headHtml}\n    ${stateScript}`)
    .replace('<!--app-html-->', () => appHtml)

  return c.html(html, statusCode)
}

// Dynamic SSR First for Indexable Support Forum & Topic Pages, Static SSG for Landing/Wiki/Assets
app.get('*', async c => {
  const urlObj = new URL(c.req.url)
  const reqPath = decodeURIComponent(urlObj.pathname)
  const dynMatch = matchDynamicSupportPath(reqPath)

  if (dynMatch && fs.existsSync(ssrEntryPath)) {
    return renderDynamicSsrResponse(c, c.req.url, dynMatch)
  }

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

  if (fs.existsSync(ssrEntryPath)) {
    return renderDynamicSsrResponse(c, c.req.url, null)
  }

  return c.text('Not Found', 404)
})

const port = Number(process.env.PORT || 80)
serve({ fetch: app.fetch, port }, info => {
  console.log(`[dscale-web] Listening on http://0.0.0.0:${info.port}`)
})
