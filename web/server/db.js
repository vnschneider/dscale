import fs from 'node:fs'
import path from 'node:path'
import { DatabaseSync } from 'node:sqlite'

let dbInstance = null

function resolveDbPath() {
  if (process.env.DSCALE_DB_PATH) return process.env.DSCALE_DB_PATH
  if (fs.existsSync('/app/data')) return '/app/data/dscale-community.db'
  return path.resolve(process.cwd(), '.data', 'dscale-community.db')
}

export function slugifyTopic(title = '') {
  const base = String(title)
    .toLowerCase()
    .normalize('NFD')
    .replace(/[\u0300-\u036f]/g, '')
    .replace(/[^a-z0-9\u4e00-\u9fa5]+/g, '-')
    .replace(/^-+|-+$/g, '')
    .slice(0, 72)
  return base || `topico-${Date.now().toString(36)}`
}

export function sanitizePublicText(raw = '', maxLen = 6000) {
  return String(raw)
    .replace(/\r\n/g, '\n')
    // Redact personal Linux home paths
    .replace(/\/home\/[a-zA-Z0-9._-]+/g, '/home/<user>')
    // Redact long hex blocks (e.g. raw 128-byte EDID dumps)
    .replace(/\b[0-9a-fA-F]{64,}\b/g, '[EDID-REDACTED]')
    .trim()
    .slice(0, maxLen)
}

export function sanitizeDiagnoseInput(rawInput = '') {
  const trimmed = String(rawInput || '').trim()
  if (!trimmed) return null

  try {
    const parsed = JSON.parse(trimmed)
    const session = String(parsed.sessionType || parsed.sessionKind || parsed.session || 'x11').slice(0, 24)
    const screenW = Number(parsed.screenWidth || parsed.framebuffer?.width || 0)
    const screenH = Number(parsed.screenHeight || parsed.framebuffer?.height || 0)
    const rawOutputs = Array.isArray(parsed.outputs) ? parsed.outputs : []
    const outputs = rawOutputs.slice(0, 6).map(o => ({
      name: String(o.name || o.connector || 'Output').slice(0, 24),
      mode: o.width && o.height ? `${Number(o.width)}×${Number(o.height)}` : String(o.nativeMode || '').slice(0, 24),
      scale: Number(o.scalePercent || o.scale || 100),
      ppi: o.ppi ? Number(o.ppi) : undefined,
    }))
    const summaryLabel = [
      session.toUpperCase(),
      screenW && screenH ? `Screen 0: ${screenW}×${screenH}` : null,
      outputs.length ? outputs.map(o => `${o.name} (${o.scale}%)`).join(' + ') : null,
    ]
      .filter(Boolean)
      .join(' · ')

    return JSON.stringify({
      session,
      screen: screenW && screenH ? `${screenW}x${screenH}` : undefined,
      outputs,
      summaryLabel: summaryLabel || 'Deepin 25 · X11',
    })
  } catch {
    // Allow short plain-text hardware summary sanitized
    const clean = sanitizePublicText(trimmed, 240)
    if (!clean) return null
    return JSON.stringify({
      summaryLabel: clean.split('\n')[0].slice(0, 110),
    })
  }
}

export function normalizeGithubHandle(raw = '') {
  const clean = String(raw || '')
    .trim()
    .replace(/^@+/, '')
    .replace(/[^a-zA-Z0-9-]/g, '')
    .slice(0, 39)
  return clean || null
}

export function getDb() {
  if (dbInstance) return dbInstance

  const dbPath = resolveDbPath()
  fs.mkdirSync(path.dirname(dbPath), { recursive: true })
  const db = new DatabaseSync(dbPath)

  db.exec(`
    PRAGMA journal_mode = WAL;
    PRAGMA foreign_keys = ON;

    CREATE TABLE IF NOT EXISTS hardware_reports (
      id INTEGER PRIMARY KEY AUTOINCREMENT,
      device TEXT NOT NULL,
      gpu TEXT NOT NULL,
      displays TEXT NOT NULL,
      scales TEXT NOT NULL,
      ddc TEXT NOT NULL,
      solid TEXT NOT NULL,
      status TEXT NOT NULL DEFAULT 'Verified',
      created_at TEXT NOT NULL DEFAULT (datetime('now'))
    );

    CREATE TABLE IF NOT EXISTS kv_cache (
      cache_key TEXT PRIMARY KEY,
      payload TEXT NOT NULL,
      updated_at INTEGER NOT NULL
    );

    CREATE TABLE IF NOT EXISTS support_topics (
      id INTEGER PRIMARY KEY AUTOINCREMENT,
      slug TEXT UNIQUE NOT NULL,
      title TEXT NOT NULL,
      category TEXT NOT NULL DEFAULT 'setup',
      status TEXT NOT NULL DEFAULT 'open',
      locale TEXT NOT NULL DEFAULT 'br',
      author_name TEXT NOT NULL,
      author_github TEXT,
      body TEXT NOT NULL,
      diagnose_json TEXT,
      upvotes INTEGER NOT NULL DEFAULT 1,
      views INTEGER NOT NULL DEFAULT 0,
      created_at TEXT NOT NULL DEFAULT (strftime('%Y-%m-%dT%H:%M:%SZ', 'now')),
      updated_at TEXT NOT NULL DEFAULT (strftime('%Y-%m-%dT%H:%M:%SZ', 'now'))
    );

    CREATE TABLE IF NOT EXISTS support_replies (
      id INTEGER PRIMARY KEY AUTOINCREMENT,
      topic_id INTEGER NOT NULL REFERENCES support_topics(id) ON DELETE CASCADE,
      author_name TEXT NOT NULL,
      author_github TEXT,
      body TEXT NOT NULL,
      is_solution INTEGER NOT NULL DEFAULT 0,
      upvotes INTEGER NOT NULL DEFAULT 0,
      created_at TEXT NOT NULL DEFAULT (strftime('%Y-%m-%dT%H:%M:%SZ', 'now'))
    );

    CREATE INDEX IF NOT EXISTS idx_support_topics_updated ON support_topics(updated_at DESC);
    CREATE INDEX IF NOT EXISTS idx_support_topics_category ON support_topics(category);
    CREATE INDEX IF NOT EXISTS idx_support_replies_topic ON support_replies(topic_id);
  `)

  const hwCount = db.prepare('SELECT COUNT(*) AS total FROM hardware_reports').get()
  if (!hwCount || Number(hwCount.total) === 0) {
    db.prepare(`
      INSERT INTO hardware_reports (device, gpu, displays, scales, ddc, solid, status)
      VALUES (?, ?, ?, ?, ?, ?, ?)
    `).run(
      'Notebook 16" (N160JCE-ELL)',
      'Intel Integrated (X11 modesetting)',
      'eDP-1 1920×1200 (142 PPI) + HDMI-1 1600×900 (94 PPI)',
      '115% + 90%',
      'Supported (VCP 0x10)',
      'Solid Enabled',
      'Verified',
    )
  }

  const topicCount = db.prepare('SELECT COUNT(*) AS total FROM support_topics').get()
  if (!topicCount || Number(topicCount.total) === 0) {
    seedInitialTopics(db)
  }

  dbInstance = db
  return db
}

function seedInitialTopics(db) {
  const insertTopic = db.prepare(`
    INSERT INTO support_topics (slug, title, category, status, locale, author_name, author_github, body, diagnose_json, upvotes, views, created_at, updated_at)
    VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)
  `)
  const insertReply = db.prepare(`
    INSERT INTO support_replies (topic_id, author_name, author_github, body, is_solution, upvotes, created_at)
    VALUES (?, ?, ?, ?, ?, ?, ?)
  `)

  const t1 = insertTopic.run(
    'calibrar-monitor-externo-90-e-notebook-115-deepin-25-x11',
    'Como equilibrar monitor externo 94 PPI (90%) e tela integrada 142 PPI (115%) no Deepin 25 X11',
    'setup',
    'solved',
    'br',
    'Vinicius Schneider',
    'vnschneider',
    'Ao usar um monitor externo 1600×900 de 20 polegadas ao lado da tela integrada 1920×1200 de 16 polegadas no Deepin 25, a escala global 100% deixa o notebook pequeno demais e 125% deixa o monitor externo gigante.\n\nQual é o fluxo recomendado para salvar essa combinação como perfil fixo na bandeja sem conflitar com o Control Center do Deepin?',
    JSON.stringify({
      session: 'x11',
      screen: '3448x1044',
      summaryLabel: 'X11 · Screen 0: 3448×1044 · HDMI-1 (90%) + eDP-1 (115%)',
    }),
    6,
    42,
    '2026-12-11T14:00:00Z',
    '2026-12-11T14:20:00Z',
  )

  insertReply.run(
    t1.lastInsertRowid,
    'Vinicius Schneider',
    'vnschneider',
    'Mantenha a escala global do Deepin em `100%` nas configurações do sistema e aplique a calibração por saída diretamente no DScale:\n\n```bash\ndscale --set HDMI-1 90 --set eDP-1 115\n```\n\nDepois de confirmar na janela de 15 segundos, clique em **Salvar atual...** na seção de Perfis (ex.: `Estação de trabalho`) e ative a opção de restaurar perfis ao conectar monitores conhecidos.',
    1,
    5,
    '2026-12-11T14:20:00Z',
  )

  const t2 = insertTopic.run(
    'brilho-externo-ddc-ci-permissao-i2c-deepin-25',
    'Controle de brilho externo DDC/CI não exibe controle deslizante: permissão i2c-dev',
    'ddc',
    'solved',
    'br',
    'Comunidade Deepin',
    null,
    'Meu monitor externo suporta DDC/CI no menu OSD do próprio painel, mas ao abrir o DScale em sessão X11 sem privilégios de root o controle de brilho por hardware (VCP 0x10) informa ausência de acesso ao barramento `/dev/i2c-*`. Como liberar para o usuário normal sem rodar o DScale com sudo?',
    JSON.stringify({
      session: 'x11',
      summaryLabel: 'X11 · Deepin 25 Solid · DDC/CI VCP 0x10',
    }),
    4,
    29,
    '2026-12-11T16:10:00Z',
    '2026-12-11T16:35:00Z',
  )

  insertReply.run(
    t2.lastInsertRowid,
    'Vinicius Schneider',
    'vnschneider',
    'O DScale roda sempre como usuário normal por segurança. Para permitir leitura e escrita em `/dev/i2c-*`, carregue o módulo `i2c-dev` e adicione seu usuário ao grupo `i2c`:\n\n```bash\nsudo modprobe i2c-dev\ngetent group i2c || sudo groupadd i2c\nsudo usermod -aG i2c $USER\n```\n\nEncerre a sessão X11 e faça login novamente para que a permissão de grupo entre em vigor.',
    1,
    4,
    '2026-12-11T16:35:00Z',
  )

  insertTopic.run(
    'compatibilidade-monitores-gpus-deepin-25-solid',
    'Mural de setups testados: compartilhe sua GPU, monitores e escalas no Deepin 25',
    'idea',
    'open',
    'br',
    'Vinicius Schneider',
    'vnschneider',
    'Está rodando o DScale no Deepin 25 com Intel, AMD ou NVIDIA proprietário? Responda neste tópico colando a saída de `dscale --diagnose` e contando quais escalas ficaram mais confortáveis nas suas telas para incluirmos na Matriz de Compatibilidade.',
    JSON.stringify({
      session: 'x11',
      summaryLabel: 'Deepin 25 (crimson) · amd64 · Solid Enabled',
    }),
    5,
    38,
    '2026-12-11T18:00:00Z',
    '2026-12-11T18:00:00Z',
  )
}

export function listHardwareReports() {
  const db = getDb()
  return db
    .prepare(
      'SELECT id, device, gpu, displays, scales, ddc, solid, status FROM hardware_reports ORDER BY id ASC LIMIT 100',
    )
    .all()
}

function hydrateTopicRow(row) {
  if (!row) return null
  let diagnose = null
  if (row.diagnose_json) {
    try {
      diagnose = JSON.parse(row.diagnose_json)
    } catch {
      diagnose = null
    }
  }
  const plainBody = String(row.body || '')
    .replace(/```[\s\S]*?```/g, ' ')
    .replace(/[#>*_`]/g, '')
    .replace(/\s+/g, ' ')
    .trim()

  return {
    id: Number(row.id),
    slug: row.slug,
    title: row.title,
    category: row.category,
    status: row.status,
    locale: row.locale,
    authorName: row.author_name,
    authorGithub: row.author_github || null,
    authorAvatar: row.author_github
      ? `https://github.com/${encodeURIComponent(row.author_github)}.png?size=72`
      : null,
    body: row.body,
    excerpt: plainBody.slice(0, 190) + (plainBody.length > 190 ? '…' : ''),
    diagnose,
    upvotes: Number(row.upvotes || 0),
    views: Number(row.views || 0),
    replyCount: Number(row.reply_count || 0),
    createdAt: row.created_at,
    updatedAt: row.updated_at,
  }
}

export function listSupportTopics({ q = '', category = '', status = '', limit = 50 } = {}) {
  const db = getDb()
  const clauses = []
  const params = []

  const trimmedQ = String(q || '').trim()
  if (trimmedQ) {
    const like = `%${trimmedQ}%`
    clauses.push(
      `(t.title LIKE ? OR t.body LIKE ? OR IFNULL(t.diagnose_json, '') LIKE ? OR EXISTS (SELECT 1 FROM support_replies r WHERE r.topic_id = t.id AND r.body LIKE ?))`,
    )
    params.push(like, like, like, like)
  }

  if (category && category !== 'all') {
    clauses.push('t.category = ?')
    params.push(category)
  }

  if (status && status !== 'all') {
    clauses.push('t.status = ?')
    params.push(status)
  }

  const whereSql = clauses.length ? `WHERE ${clauses.join(' AND ')}` : ''
  const sql = `
    SELECT
      t.*,
      (SELECT COUNT(*) FROM support_replies r WHERE r.topic_id = t.id) AS reply_count
    FROM support_topics t
    ${whereSql}
    ORDER BY t.updated_at DESC, t.id DESC
    LIMIT ?
  `
  params.push(Math.min(Math.max(Number(limit) || 50, 1), 100))

  return db.prepare(sql).all(...params).map(hydrateTopicRow)
}

export function getSupportTopicBySlug(slug, { incrementView = false } = {}) {
  const db = getDb()
  if (incrementView) {
    db.prepare('UPDATE support_topics SET views = views + 1 WHERE slug = ?').run(slug)
  }
  const row = db
    .prepare(
      `SELECT t.*, (SELECT COUNT(*) FROM support_replies r WHERE r.topic_id = t.id) AS reply_count
       FROM support_topics t
       WHERE t.slug = ?`,
    )
    .get(slug)

  if (!row) return null

  const replies = db
    .prepare(
      `SELECT * FROM support_replies
       WHERE topic_id = ?
       ORDER BY is_solution DESC, id ASC`,
    )
    .all(row.id)
    .map(r => ({
      id: Number(r.id),
      topicId: Number(r.topic_id),
      authorName: r.author_name,
      authorGithub: r.author_github || null,
      authorAvatar: r.author_github
        ? `https://github.com/${encodeURIComponent(r.author_github)}.png?size=72`
        : null,
      body: r.body,
      isSolution: Boolean(r.is_solution),
      upvotes: Number(r.upvotes || 0),
      createdAt: r.created_at,
    }))

  return {
    topic: hydrateTopicRow(row),
    replies,
  }
}

export function createSupportTopic({
  title,
  category = 'setup',
  locale = 'br',
  authorName,
  authorGithub,
  body,
  diagnoseRaw,
}) {
  const db = getDb()
  const cleanTitle = sanitizePublicText(title, 140)
  const cleanBody = sanitizePublicText(body, 6000)
  const cleanAuthor = sanitizePublicText(authorName, 48) || 'Usuário Deepin'
  const cleanGithub = normalizeGithubHandle(authorGithub)
  const validCategories = new Set(['bug', 'setup', 'ddc', 'idea'])
  const cleanCategory = validCategories.has(category) ? category : 'setup'
  const validLocales = new Set(['br', 'us', 'cn'])
  const cleanLocale = validLocales.has(locale) ? locale : 'br'
  const diagnoseJson = sanitizeDiagnoseInput(diagnoseRaw)

  if (cleanTitle.length < 6 || cleanBody.length < 12) {
    throw new Error('INVALID_LENGTH')
  }

  let slug = slugifyTopic(cleanTitle)
  const exists = db.prepare('SELECT id FROM support_topics WHERE slug = ?').get(slug)
  if (exists) {
    slug = `${slug}-${Date.now().toString(36).slice(-4)}`
  }

  const now = new Date().toISOString().replace(/\.\d{3}Z$/, 'Z')
  db.prepare(`
    INSERT INTO support_topics (slug, title, category, status, locale, author_name, author_github, body, diagnose_json, upvotes, views, created_at, updated_at)
    VALUES (?, ?, ?, 'open', ?, ?, ?, ?, ?, 1, 1, ?, ?)
  `).run(
    slug,
    cleanTitle,
    cleanCategory,
    cleanLocale,
    cleanAuthor,
    cleanGithub,
    cleanBody,
    diagnoseJson,
    now,
    now,
  )

  return getSupportTopicBySlug(slug)
}

export function createSupportReply(
  slug,
  { authorName, authorGithub, body, proposeSolution = false },
) {
  const db = getDb()
  const topicRow = db.prepare('SELECT id, status FROM support_topics WHERE slug = ?').get(slug)
  if (!topicRow) {
    throw new Error('NOT_FOUND')
  }

  const cleanBody = sanitizePublicText(body, 5000)
  const cleanAuthor = sanitizePublicText(authorName, 48) || 'Comunidade'
  const cleanGithub = normalizeGithubHandle(authorGithub)
  if (cleanBody.length < 6) {
    throw new Error('INVALID_LENGTH')
  }

  const isSol = proposeSolution ? 1 : 0
  const now = new Date().toISOString().replace(/\.\d{3}Z$/, 'Z')

  db.prepare(`
    INSERT INTO support_replies (topic_id, author_name, author_github, body, is_solution, upvotes, created_at)
    VALUES (?, ?, ?, ?, ?, 1, ?)
  `).run(topicRow.id, cleanAuthor, cleanGithub, cleanBody, isSol, now)

  const nextStatus = isSol ? 'solved' : topicRow.status
  db.prepare('UPDATE support_topics SET updated_at = ?, status = ? WHERE id = ?').run(
    now,
    nextStatus,
    topicRow.id,
  )

  return getSupportTopicBySlug(slug)
}

export function upvoteSupportTopic(slug) {
  const db = getDb()
  db.prepare('UPDATE support_topics SET upvotes = upvotes + 1 WHERE slug = ?').run(slug)
  return getSupportTopicBySlug(slug)
}

export function toggleReplySolution(slug, replyId) {
  const db = getDb()
  const topicRow = db.prepare('SELECT id FROM support_topics WHERE slug = ?').get(slug)
  if (!topicRow) throw new Error('NOT_FOUND')
  const replyRow = db
    .prepare('SELECT id, is_solution FROM support_replies WHERE id = ? AND topic_id = ?')
    .get(Number(replyId), topicRow.id)
  if (!replyRow) throw new Error('NOT_FOUND')

  const nextVal = replyRow.is_solution ? 0 : 1
  db.prepare('UPDATE support_replies SET is_solution = ? WHERE id = ?').run(nextVal, replyRow.id)

  const anySol = db
    .prepare('SELECT COUNT(*) AS total FROM support_replies WHERE topic_id = ? AND is_solution = 1')
    .get(topicRow.id)
  const nextStatus = Number(anySol?.total || 0) > 0 ? 'solved' : 'open'
  db.prepare('UPDATE support_topics SET status = ? WHERE id = ?').run(nextStatus, topicRow.id)

  return getSupportTopicBySlug(slug)
}

export function listAllTopicSlugsForSitemap() {
  const db = getDb()
  return db
    .prepare('SELECT slug, updated_at FROM support_topics ORDER BY updated_at DESC LIMIT 500')
    .all()
}

export function readCache(key, maxAgeMs) {
  const db = getDb()
  const row = db
    .prepare('SELECT payload, updated_at FROM kv_cache WHERE cache_key = ?')
    .get(key)
  if (!row) return null
  const fresh = Date.now() - Number(row.updated_at) <= maxAgeMs
  try {
    return { data: JSON.parse(row.payload), fresh }
  } catch {
    return null
  }
}

export function writeCache(key, data) {
  const db = getDb()
  db.prepare(
    `INSERT INTO kv_cache (cache_key, payload, updated_at)
     VALUES (?, ?, ?)
     ON CONFLICT(cache_key) DO UPDATE SET payload = excluded.payload, updated_at = excluded.updated_at`,
  ).run(key, JSON.stringify(data), Date.now())
}
