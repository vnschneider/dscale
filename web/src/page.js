import { translation } from './translations.js'

export const locales = { 'pt-BR': '/', en: '/en/', 'zh-CN': '/zh-cn/' }
export const languageNames = { 'pt-BR': 'Português', en: 'English', 'zh-CN': '简体中文' }
export const manuals = { 'pt-BR': 'docs/README.pt-BR.md', en: 'README.md', 'zh-CN': 'docs/README.zh-CN.md' }
export const repo = 'https://github.com/vnschneider/dscale'
export const release = `${repo}/releases/tag/v0.1.0`
export const deb = `${repo}/releases/download/v0.1.0/dscale_0.1.0-1_amd64.deb`

export function metadata(lang, origin) {
  const t = translation(lang)
  const title = t('title')
  const description = t('description')
  const imagePath = { 'pt-BR': '/media/share.png', en: '/media/share-en.png', 'zh-CN': '/media/share-zh-cn.png' }[lang]
  const image = `${origin || ''}${imagePath}`
  const ogLocale = code => code === 'en' ? 'en_US' : code.replace('-', '_')
  const app = {
    '@context': 'https://schema.org', '@type': 'SoftwareApplication', name: 'DScale',
    operatingSystem: 'Deepin 25 (X11, amd64)', applicationCategory: 'UtilitiesApplication',
    softwareVersion: '0.1.0', description, downloadUrl: deb, license: `${repo}/blob/main/LICENSE`,
    author: { '@type': 'Person', name: 'Vinicius Schneider', url: 'https://github.com/vnschneider' },
    ...(origin && { url: `${origin}${locales[lang]}`, image, screenshot: `${origin}/media/dscale-light.webp` }),
    offers: { '@type': 'Offer', price: '0', priceCurrency: 'USD' },
  }
  return `<meta charset="UTF-8"><meta name="viewport" content="width=device-width,initial-scale=1">
    <title>${title}</title><meta name="description" content="${description}">
    <link rel="icon" href="/media/dscale.svg" type="image/svg+xml">
    <meta property="og:type" content="website"><meta property="og:site_name" content="DScale">
    <meta property="og:locale" content="${ogLocale(lang)}">
    ${Object.keys(locales).filter(code => code !== lang).map(code => `<meta property="og:locale:alternate" content="${ogLocale(code)}">`).join('')}
    <meta property="og:title" content="${title}"><meta property="og:description" content="${description}">
    <meta name="twitter:card" content="summary_large_image">
    <meta name="twitter:title" content="${title}"><meta name="twitter:description" content="${description}">
    <meta name="twitter:image" content="${image}"><meta name="twitter:image:alt" content="${t('socialAlt')}">
    <meta property="og:image" content="${image}"><meta property="og:image:type" content="image/png">
    <meta property="og:image:width" content="1200"><meta property="og:image:height" content="630">
    <meta property="og:image:alt" content="${t('socialAlt')}">
    ${origin ? `<link rel="canonical" href="${origin}${locales[lang]}"><meta property="og:url" content="${origin}${locales[lang]}">
    ${Object.entries(locales).map(([code,path]) => `<link rel="alternate" hreflang="${code}" href="${origin}${path}">`).join('')}
    <link rel="alternate" hreflang="x-default" href="${origin}/">` : ''}
    <script type="application/ld+json">${JSON.stringify(app)}</script>`
}
