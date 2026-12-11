import fs from 'node:fs'
import path from 'node:path'
import { DatabaseSync } from 'node:sqlite'

let dbInstance = null

function resolveDbPath() {
  if (process.env.DSCALE_DB_PATH) return process.env.DSCALE_DB_PATH
  if (fs.existsSync('/app/data')) return '/app/data/dscale-community.db'
  return path.resolve(process.cwd(), '.data', 'dscale-community.db')
}

export function getDb() {
  if (dbInstance) return dbInstance

  const dbPath = resolveDbPath()
  fs.mkdirSync(path.dirname(dbPath), { recursive: true })
  const db = new DatabaseSync(dbPath)

  db.exec(`
    PRAGMA journal_mode = WAL;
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
  `)

  const countRow = db.prepare('SELECT COUNT(*) AS total FROM hardware_reports').get()
  if (!countRow || Number(countRow.total) === 0) {
    const insert = db.prepare(`
      INSERT INTO hardware_reports (device, gpu, displays, scales, ddc, solid, status)
      VALUES (?, ?, ?, ?, ?, ?, ?)
    `)
    insert.run(
      'Notebook 16" (N160JCE-ELL)',
      'Intel Integrated (X11 modesetting)',
      'eDP-1 1920×1200 (142 PPI) + HDMI-1 1600×900 (94 PPI)',
      '115% + 90%',
      'Supported (VCP 0x10)',
      'Solid Enabled',
      'Verified',
    )
  }

  dbInstance = db
  return db
}

export function listHardwareReports() {
  const db = getDb()
  return db
    .prepare(
      'SELECT id, device, gpu, displays, scales, ddc, solid, status FROM hardware_reports ORDER BY id ASC LIMIT 100',
    )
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
