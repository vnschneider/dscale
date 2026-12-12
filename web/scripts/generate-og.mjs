import fs from 'node:fs'
import http from 'node:http'
import path from 'node:path'
import { execFile } from 'node:child_process'
import { fileURLToPath } from 'node:url'
import { promisify } from 'node:util'

const execFileAsync = promisify(execFile)

const __dirname = path.dirname(fileURLToPath(import.meta.url))
const webRoot = path.resolve(__dirname, '..')
const publicDir = path.join(webRoot, 'public')
const geistWoffPath = path.join(
  webRoot,
  'node_modules/@fontsource-variable/geist/files/geist-latin-wght-normal.woff2',
)

const CARDS = [
  {
    out: 'share.png',
    meta: 'Deepin 25 · X11 · GPL-3.0',
    headline: 'Uma escala exata<br>para cada tela',
    sub: '90% monitor externo · 115% tela integrada · rollback 15s',
    urlLabel: 'dscale.fabitz.com.br',
  },
  {
    out: 'share-en.png',
    meta: 'Deepin 25 · X11 · GPL-3.0',
    headline: 'Exact scale for<br>every screen',
    sub: '90% external display · 115% laptop panel · 15s safe rollback',
    urlLabel: 'dscale.fabitz.com.br/en',
  },
  {
    out: 'share-zh-cn.png',
    meta: 'Deepin 25 · X11 · GPL-3.0',
    headline: '每块屏幕<br>精准独立缩放',
    sub: '外接显示器 90% · 笔记本内屏 115% · 15 秒安全回滚',
    urlLabel: 'dscale.fabitz.com.br/zh-cn',
  },
]

function buildCardHtml(card) {
  return `<!doctype html>
<html>
<head>
<meta charset="utf-8">
<style>
  @font-face {
    font-family: 'GeistOG';
    src: url('/geist.woff2') format('woff2');
    font-weight: 100 900;
  }
  * { box-sizing: border-box; margin: 0; padding: 0; }
  html, body {
    width: 1200px;
    height: 630px;
    overflow: hidden;
    background: #020306;
    color: #f4f4f6;
    font-family: 'GeistOG', 'Noto Sans CJK SC', 'Noto Sans SC', system-ui, sans-serif;
    -webkit-font-smoothing: antialiased;
  }
  .stage {
    position: relative;
    width: 1200px;
    height: 630px;
    background: #020306;
  }
  .art {
    position: absolute;
    top: 0;
    right: -20px;
    width: 820px;
    height: 630px;
    object-fit: cover;
    object-position: right center;
    -webkit-mask-image: linear-gradient(90deg, transparent 0%, #000 24%, #000 96%, transparent 100%);
    mask-image: linear-gradient(90deg, transparent 0%, #000 24%, #000 96%, transparent 100%);
  }
  .copy {
    position: relative;
    z-index: 2;
    height: 100%;
    width: 640px;
    padding: 64px 0 58px 68px;
    display: flex;
    flex-direction: column;
    justify-content: space-between;
  }
  .brand {
    display: flex;
    align-items: center;
    gap: 14px;
  }
  .brand img {
    width: 38px;
    height: 38px;
    border-radius: 8px;
  }
  .brand span {
    font-size: 24px;
    font-weight: 600;
    letter-spacing: -0.02em;
    color: #f4f4f6;
  }
  .main {
    display: flex;
    flex-direction: column;
    gap: 18px;
  }
  .meta {
    font-size: 16px;
    font-weight: 500;
    color: #71717a;
    letter-spacing: 0.01em;
  }
  h1 {
    font-size: 62px;
    line-height: 1.04;
    font-weight: 600;
    letter-spacing: -0.036em;
    color: #f4f4f6;
  }
  .sub {
    font-size: 18px;
    line-height: 1.45;
    color: #a1a1aa;
    white-space: nowrap;
  }
  .foot {
    display: inline-flex;
    align-items: center;
    gap: 10px;
    font-size: 16px;
    color: #71717a;
  }
  .pill {
    padding: 6px 14px;
    border-radius: 9999px;
    background: #111318;
    border: 1px solid rgba(255,255,255,0.1);
    color: #d4d4d8;
    font-size: 15px;
    font-weight: 500;
  }
</style>
</head>
<body>
  <div class="stage">
    <img class="art" src="/media/hero-dual-display.webp" alt="">
    <div class="copy">
      <div class="brand">
        <img src="/media/dscale.svg" alt="">
        <span>DScale</span>
      </div>
      <div class="main">
        <div class="meta">${card.meta}</div>
        <h1>${card.headline}</h1>
        <p class="sub">${card.sub}</p>
      </div>
      <div class="foot">
        <span class="pill">${card.urlLabel}</span>
      </div>
    </div>
  </div>
</body>
</html>`
}

const chromeBin = process.env.CHROME_PATH
if (!chromeBin || !fs.existsSync(chromeBin)) {
  throw new Error('Set CHROME_PATH to headless Chromium binary.')
}

const server = http.createServer((req, res) => {
  const u = new URL(req.url, 'http://127.0.0.1')
  if (u.pathname === '/geist.woff2' && fs.existsSync(geistWoffPath)) {
    res.writeHead(200, { 'Content-Type': 'font/woff2' })
    res.end(fs.readFileSync(geistWoffPath))
    return
  }
  if (u.pathname.startsWith('/card/')) {
    const idx = Number(u.pathname.split('/').pop())
    res.writeHead(200, { 'Content-Type': 'text/html; charset=utf-8' })
    res.end(buildCardHtml(CARDS[idx] || CARDS[0]))
    return
  }
  const file = path.join(publicDir, u.pathname)
  if (file.startsWith(publicDir) && fs.existsSync(file) && fs.statSync(file).isFile()) {
    const ext = path.extname(file)
    const mime =
      ext === '.svg'
        ? 'image/svg+xml'
        : ext === '.webp'
          ? 'image/webp'
          : 'application/octet-stream'
    res.writeHead(200, { 'Content-Type': mime })
    res.end(fs.readFileSync(file))
    return
  }
  res.writeHead(404)
  res.end('Not Found')
})

await new Promise(resolve => server.listen(0, '127.0.0.1', resolve))
const port = server.address().port

try {
  for (let i = 0; i < CARDS.length; i++) {
    const outPath = path.join(publicDir, 'media', CARDS[i].out)
    await execFileAsync(chromeBin, [
      '--headless',
      '--no-sandbox',
      '--disable-gpu',
      '--hide-scrollbars',
      '--window-size=1200,630',
      '--virtual-time-budget=2000',
      `--screenshot=${outPath}`,
      `http://127.0.0.1:${port}/card/${i}`,
    ])
    console.log(`[og] Rendered ${CARDS[i].out}`)
  }
} finally {
  server.closeAllConnections?.()
  server.close()
  process.exit(0)
}
