import fs from 'node:fs'
import path from 'node:path'
import { fileURLToPath } from 'node:url'
import YAML from 'yaml'

const __dirname = path.dirname(fileURLToPath(import.meta.url))
const webRoot = path.resolve(__dirname, '..')
const docsRoot = path.join(webRoot, 'content', 'docs')
const generatedDir = path.join(webRoot, 'src', 'generated')
const publicDir = path.join(webRoot, 'public')

const LOCALE_PREFIX = {
  br: '',
  us: '/en',
  cn: '/zh-cn',
}

function slugifyHeading(rawText) {
  // Matches github-slugger / rehype-slug behavior across Latin + CJK + numbers
  return rawText
    .trim()
    .toLowerCase()
    .replace(/[`*_~()[\]{}<>!?:;.,/\\|"'@#$%^&+=]/g, '')
    .replace(/\s+/g, '-')
    .replace(/-+/g, '-')
}

function parseMdxFile(fileContent) {
  const match = fileContent.match(/^---\r?\n([\s\S]*?)\r?\n---\r?\n([\s\S]*)$/)
  if (!match) {
    return { frontmatter: {}, body: fileContent.trim() }
  }
  const frontmatter = YAML.parse(match[1]) || {}
  const body = match[2].trim()
  return { frontmatter, body }
}

function extractHeadings(markdownBody) {
  const lines = markdownBody.split(/\r?\n/)
  const headings = []
  let inCodeBlock = false
  for (const line of lines) {
    if (line.trim().startsWith('```')) {
      inCodeBlock = !inCodeBlock
      continue
    }
    if (inCodeBlock) continue
    const hMatch = line.match(/^(#{2,3})\s+(.+)$/)
    if (hMatch) {
      const level = hMatch[1].length
      const cleanText = hMatch[2].replace(/`/g, '').replace(/\*\*/g, '').trim()
      headings.push({
        level,
        text: cleanText,
        id: slugifyHeading(cleanText),
      })
    }
  }
  return headings
}

function stripMarkdown(md) {
  return md
    .replace(/```[\s\S]*?```/g, ' ')
    .replace(/`([^`]+)`/g, '$1')
    .replace(/[#>*_|[\]()-]/g, ' ')
    .replace(/\s+/g, ' ')
    .trim()
}

const docsMeta = { br: [], us: [], cn: [] }
const searchEntries = []

for (const localeKey of ['br', 'us', 'cn']) {
  const localeDir = path.join(docsRoot, localeKey)
  if (!fs.existsSync(localeDir)) continue
  const files = fs.readdirSync(localeDir).filter(f => f.endsWith('.mdx'))

  for (const file of files) {
    const slug = file.replace(/\.mdx$/, '')
    const raw = fs.readFileSync(path.join(localeDir, file), 'utf8')
    const { frontmatter, body } = parseMdxFile(raw)
    const headings = extractHeadings(body)
    const prefix = LOCALE_PREFIX[localeKey]
    const url = slug === 'overview'
      ? `${prefix}/docs`
      : `${prefix}/docs/${slug}`

    const rawMdPath = `/docs-raw/${localeKey}/${slug}.md`
    const rawMdContent = `# ${frontmatter.title || slug}\n\n${body}\n`
    const rawOutFile = path.join(publicDir, 'docs-raw', localeKey, `${slug}.md`)
    fs.mkdirSync(path.dirname(rawOutFile), { recursive: true })
    fs.writeFileSync(rawOutFile, rawMdContent, 'utf8')

    const record = {
      slug,
      localeKey,
      title: frontmatter.title || slug,
      description: frontmatter.description || '',
      moduleTitle: frontmatter.module || 'Docs',
      order: Number(frontmatter.order || 99),
      url,
      editPath: `web/content/docs/${localeKey}/${file}`,
      rawMdPath,
      headings,
    }

    docsMeta[localeKey].push(record)
    record._rawMarkdown = rawMdContent

    searchEntries.push({
      id: `${localeKey}-doc-${slug}`,
      localeKey,
      kind: slug === 'cli-reference' ? 'cli' : 'doc',
      title: record.title,
      moduleTitle: record.moduleTitle,
      description: record.description,
      keywords: `${frontmatter.keywords || ''} ${headings.map(h => h.text).join(' ')}`,
      excerpt: stripMarkdown(body).slice(0, 360),
      url,
    })
  }

  docsMeta[localeKey].sort((a, b) => a.order - b.order)
}

// Add quick-navigation entries for Support & Product per locale
const quickPages = {
  br: [
    {
      id: 'br-support-hub',
      localeKey: 'br',
      kind: 'support',
      title: 'Central de Suporte & DScale Doctor (dscale --diagnose)',
      moduleTitle: 'Suporte',
      description: 'Autodiagnóstico X11, matriz comunitária de hardware Deepin 25 e sincronização com GitHub Issues.',
      keywords: 'suporte bug issue diagnose ddc wayland tela preta hardware',
      excerpt: 'dscale --diagnose dscale --reset suporte comunidade matriz hardware',
      url: '/support',
    },
  ],
  us: [
    {
      id: 'us-support-hub',
      localeKey: 'us',
      kind: 'support',
      title: 'Support Hub & DScale Doctor (dscale --diagnose)',
      moduleTitle: 'Support',
      description: 'X11 self-diagnosis, Deepin 25 community hardware compatibility matrix, and GitHub Issues sync.',
      keywords: 'support bug issue diagnose ddc wayland black screen hardware',
      excerpt: 'dscale --diagnose dscale --reset support community hardware matrix',
      url: '/en/support',
    },
  ],
  cn: [
    {
      id: 'cn-support-hub',
      localeKey: 'cn',
      kind: 'support',
      title: '支持中心与 DScale Doctor (dscale --diagnose)',
      moduleTitle: '支持与社区',
      description: 'X11 隐私自检诊断、深度操作系统 25 硬件兼容矩阵及 GitHub 问题同步。',
      keywords: '支持 故障 诊断 diagnose ddc wayland 黑屏 硬件兼容',
      excerpt: 'dscale --diagnose dscale --reset 支持与社区 硬件矩阵',
      url: '/zh-cn/support',
    },
  ],
}

for (const key of ['br', 'us', 'cn']) {
  searchEntries.push(...quickPages[key])
}

const cleanDocsMeta = Object.fromEntries(
  Object.entries(docsMeta).map(([k, list]) => [
    k,
    list.map(({ _rawMarkdown, ...rest }) => rest),
  ]),
)

fs.mkdirSync(generatedDir, { recursive: true })
const moduleSource = `// AUTO-GENERATED by scripts/build-content-index.mjs — DO NOT EDIT MANUALLY
export const DOCS_META = ${JSON.stringify(cleanDocsMeta, null, 2)}
`
fs.writeFileSync(path.join(generatedDir, 'content-index.js'), moduleSource, 'utf8')
fs.writeFileSync(path.join(publicDir, 'search-index.json'), JSON.stringify(searchEntries), 'utf8')

// Automatically generate /llms.txt and /llms-full.txt from the canonical English & Trilingual Wiki tree
const siteOrigin = process.env.SITE_URL
  ? process.env.SITE_URL.replace(/\/+$/, '')
  : 'https://dscale.fabitz.com.br'

const llmsShort = [
  '# DScale — Native Per-Monitor Display Scaling for Deepin 25 (X11)',
  '',
  '> Independent open-source (GPL-3.0-or-later) C++20 / Qt 6 / DTK 6 / libXrandr display scale and topology manager for Deepin 25 (crimson) on X11, featuring 15-second out-of-process dscale-watchdog rollback and Deepin Solid compatibility.',
  '',
  '## Canonical Entry Points',
  `- Product Landing (BR / Português): ${siteOrigin}/`,
  `- Product Landing (US / English): ${siteOrigin}/en/`,
  `- Product Landing (CN / 简体中文): ${siteOrigin}/zh-cn/`,
  `- Auditable POSIX Installer: ${siteOrigin}/install.sh`,
  `- Support & Hardware Matrix: ${siteOrigin}/en/support`,
  `- Complete LLM Reference: ${siteOrigin}/llms-full.txt`,
  '',
  '## Technical Wiki Pages (English)',
  ...docsMeta.us.map(d => `- [${d.title}](${siteOrigin}${d.url}): ${d.description}`),
  '',
].join('\n')

const llmsFull = [
  '# DScale — Complete Technical Documentation (LLM Reference)',
  '',
  `Generated automatically from the DScale Wiki MDX tree (${siteOrigin}).`,
  'Repository: https://github.com/vnschneider/dscale',
  'License: GPL-3.0-or-later',
  '',
  ...docsMeta.us.map(
    d => `---\nSource: ${siteOrigin}${d.url}\nModule: ${d.moduleTitle}\n\n${d._rawMarkdown}\n`,
  ),
].join('\n')

fs.writeFileSync(path.join(publicDir, 'llms.txt'), llmsShort, 'utf8')
fs.writeFileSync(path.join(publicDir, 'llms-full.txt'), llmsFull, 'utf8')

console.log(
  `[content-index] Indexed ${docsMeta.br.length + docsMeta.us.length + docsMeta.cn.length} MDX pages and updated llms.txt / llms-full.txt.`,
)
