import { DOCS_META } from '../generated/content-index.js'
import {
  DEB_DOWNLOAD_URL,
  getTranslator,
  LOCALE_ORDER,
  LOCALES,
  localizePath,
  RELEASE_VERSION,
  REPO_URL,
  resolveLocaleFromPath,
} from './i18n.js'

function escapeHtml(value = '') {
  return String(value)
    .replace(/&/g, '&amp;')
    .replace(/</g, '&lt;')
    .replace(/>/g, '&gt;')
    .replace(/"/g, '&quot;')
}

export function resolvePageSeo(pathname = '/', origin = '') {
  const { localeKey, locale, subPath } = resolveLocaleFromPath(pathname)
  const t = getTranslator(localeKey)
  let title = t('title')
  let description = t('description')

  if (subPath === '/docs' || subPath.startsWith('/docs/')) {
    const slug = subPath === '/docs' ? 'overview' : subPath.replace('/docs/', '')
    const doc = (DOCS_META[localeKey] || DOCS_META.br).find(d => d.slug === slug)
    if (doc) {
      title = `${doc.title} — DScale Wiki`
      description = doc.description || description
    } else {
      title = `${t('wikiTitle')} — DScale`
    }
  } else if (subPath === '/support' || subPath.startsWith('/support/')) {
    title = `${t('supportTitle')} — DScale`
    description = t('supportSubtitle')
  }

  const cleanOrigin = origin ? origin.replace(/\/+$/, '') : ''
  const canonicalPath = localizePath(subPath, localeKey)
  const canonicalUrl = cleanOrigin ? `${cleanOrigin}${canonicalPath}` : ''
  const shareImage = `${cleanOrigin}${locale.shareImage}`

  const jsonLd = {
    '@context': 'https://schema.org',
    '@type': 'SoftwareApplication',
    name: 'DScale',
    operatingSystem: 'Deepin 25 (X11, amd64)',
    applicationCategory: 'UtilitiesApplication',
    softwareVersion: RELEASE_VERSION,
    description,
    downloadUrl: DEB_DOWNLOAD_URL,
    license: `${REPO_URL}/blob/main/LICENSE`,
    author: {
      '@type': 'Person',
      name: 'Vinicius Schneider',
      url: 'https://github.com/vnschneider',
    },
    ...(cleanOrigin && {
      url: canonicalUrl,
      image: shareImage,
      screenshot: `${cleanOrigin}/media/dscale-dark.webp`,
    }),
    offers: { '@type': 'Offer', price: '0', priceCurrency: 'USD' },
  }

  const alternateLinks = cleanOrigin
    ? [
        ...LOCALE_ORDER.map(key => {
          const item = LOCALES[key]
          return `<link rel="alternate" hreflang="${item.bcp47}" href="${cleanOrigin}${localizePath(subPath, key)}">`
        }),
        `<link rel="alternate" hreflang="x-default" href="${cleanOrigin}${localizePath(subPath, 'br')}">`,
      ].join('\n    ')
    : ''

  const headHtml = [
    `<title>${escapeHtml(title)}</title>`,
    `<meta name="description" content="${escapeHtml(description)}">`,
    `<meta property="og:type" content="website">`,
    `<meta property="og:site_name" content="DScale">`,
    `<meta property="og:locale" content="${locale.ogLocale}">`,
    ...LOCALE_ORDER.filter(k => k !== localeKey).map(
      k => `<meta property="og:locale:alternate" content="${LOCALES[k].ogLocale}">`,
    ),
    `<meta property="og:title" content="${escapeHtml(title)}">`,
    `<meta property="og:description" content="${escapeHtml(description)}">`,
    `<meta property="og:image" content="${escapeHtml(shareImage)}">`,
    `<meta property="og:image:type" content="image/png">`,
    `<meta property="og:image:width" content="1200">`,
    `<meta property="og:image:height" content="630">`,
    `<meta property="og:image:alt" content="${escapeHtml(t('socialAlt'))}">`,
    `<meta name="twitter:card" content="summary_large_image">`,
    `<meta name="twitter:title" content="${escapeHtml(title)}">`,
    `<meta name="twitter:description" content="${escapeHtml(description)}">`,
    `<meta name="twitter:image" content="${escapeHtml(shareImage)}">`,
    `<meta name="twitter:image:alt" content="${escapeHtml(t('socialAlt'))}">`,
    ...(canonicalUrl
      ? [
          `<link rel="canonical" href="${escapeHtml(canonicalUrl)}">`,
          `<meta property="og:url" content="${escapeHtml(canonicalUrl)}">`,
          alternateLinks,
        ]
      : []),
    `<script type="application/ld+json">${JSON.stringify(jsonLd)}</script>`,
  ].join('\n    ')

  return {
    langAttr: locale.bcp47,
    title,
    description,
    headHtml,
  }
}
