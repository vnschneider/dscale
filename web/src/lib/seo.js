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

export function resolvePageSeo(rawUrl = '/', origin = '', ssrData = {}) {
  const [pathnamePart, searchPart] = String(rawUrl || '/').split('?')
  const { localeKey, locale, subPath } = resolveLocaleFromPath(pathnamePart)
  const t = getTranslator(localeKey)
  const cleanOrigin = origin ? origin.replace(/\/+$/, '') : ''

  let title = t('title')
  let description = t('description')
  let ogType = 'website'
  let keywords = 'DScale, Deepin 25, X11, XRandR, per-monitor scaling, DTK 6, Qt 6, DDC/CI, Linux'
  let robots = 'index, follow, max-image-preview:large, max-snippet:-1, max-video-preview:-1'
  let publishedTime = ''
  let modifiedTime = ''
  let sectionName = ''

  const canonicalPath = localizePath(subPath, localeKey)
  const canonicalUrl = cleanOrigin ? `${cleanOrigin}${canonicalPath}` : ''
  const shareImage = `${cleanOrigin}${locale.shareImage}`

  let jsonLdNodes = []

  // 1. Wiki Documentation Pages (/docs/*)
  if (subPath === '/docs' || subPath.startsWith('/docs/')) {
    const slug = subPath === '/docs' ? 'overview' : subPath.replace('/docs/', '')
    const doc = (DOCS_META[localeKey] || DOCS_META.br).find(d => d.slug === slug)
    ogType = 'article'
    if (doc) {
      title = `${doc.title} — DScale Wiki`
      description = doc.description || description
      sectionName = doc.moduleTitle || 'Wiki'
      keywords = `${doc.title}, ${sectionName}, DScale, Deepin 25, X11, XRandR`
    } else {
      title = `${t('wikiTitle')} — DScale`
    }

    jsonLdNodes.push({
      '@context': 'https://schema.org',
      '@type': 'TechArticle',
      headline: title,
      description,
      inLanguage: locale.bcp47,
      ...(canonicalUrl && { url: canonicalUrl, mainEntityOfPage: canonicalUrl }),
      author: { '@type': 'Organization', name: 'DScale Open Source Community', url: REPO_URL },
      about: { '@type': 'SoftwareApplication', name: 'DScale', operatingSystem: 'Deepin 25 (X11)' },
    })
  }
  // 2. Indexable Community Support Topic Pages (/support/t/:slug)
  else if (subPath.startsWith('/support/t/')) {
    const slug = subPath.slice('/support/t/'.length)
    const detail = ssrData?.topicDetail
    const topic = detail?.topic?.slug === slug ? detail.topic : null
    const replies = topic ? detail.replies || [] : []

    ogType = 'article'
    sectionName = t('supportTitle')

    if (topic) {
      title = `${topic.title} — ${t('supportTitle')} · DScale`
      description = topic.excerpt || description
      publishedTime = topic.createdAt || ''
      modifiedTime = topic.updatedAt || topic.createdAt || ''
      keywords = `${topic.title}, ${topic.category}, Deepin 25, X11, DScale, Linux`

      const accepted = replies.find(r => r.isSolution)

      // Schema.org DiscussionForumPosting + QAPage for rich Google Forum/Q&A search snippets
      jsonLdNodes.push({
        '@context': 'https://schema.org',
        '@type': 'DiscussionForumPosting',
        headline: topic.title,
        text: topic.body,
        datePublished: topic.createdAt,
        dateModified: topic.updatedAt || topic.createdAt,
        inLanguage: locale.bcp47,
        ...(canonicalUrl && { url: canonicalUrl, mainEntityOfPage: canonicalUrl }),
        author: {
          '@type': 'Person',
          name: topic.authorGithub ? `@${topic.authorGithub}` : topic.authorName,
          ...(topic.authorGithub && { url: `https://github.com/${topic.authorGithub}` }),
        },
        interactionStatistic: [
          {
            '@type': 'InteractionCounter',
            interactionType: 'https://schema.org/LikeAction',
            userInteractionCount: topic.upvotes || 1,
          },
          {
            '@type': 'InteractionCounter',
            interactionType: 'https://schema.org/CommentAction',
            userInteractionCount: replies.length,
          },
        ],
        comment: replies.map(r => ({
          '@type': 'Comment',
          text: r.body,
          dateCreated: r.createdAt,
          upvoteCount: r.upvotes || 0,
          author: {
            '@type': 'Person',
            name: r.authorGithub ? `@${r.authorGithub}` : r.authorName,
          },
        })),
      })

      jsonLdNodes.push({
        '@context': 'https://schema.org',
        '@type': 'QAPage',
        mainEntity: {
          '@type': 'Question',
          name: topic.title,
          text: topic.body,
          answerCount: replies.length,
          upvoteCount: topic.upvotes || 1,
          dateCreated: topic.createdAt,
          author: {
            '@type': 'Person',
            name: topic.authorGithub ? `@${topic.authorGithub}` : topic.authorName,
          },
          ...(accepted && {
            acceptedAnswer: {
              '@type': 'Answer',
              text: accepted.body,
              dateCreated: accepted.createdAt,
              upvoteCount: accepted.upvotes || 1,
              author: {
                '@type': 'Person',
                name: accepted.authorGithub ? `@${accepted.authorGithub}` : accepted.authorName,
              },
            },
          }),
        },
      })
    } else {
      title = `${t('supportTitle')} — DScale`
      robots = 'noindex, follow'
    }
  }
  // 3. Community & Support Hub Index (/support)
  else if (subPath === '/support') {
    title = `${t('supportTitle')} — DScale`
    description = t('supportSubtitle')
    if (searchPart || ssrData?.hasSearchQuery) {
      // Prevent duplicate crawl bloat on ?q= filter combinations while following topic links
      robots = 'noindex, follow'
    }

    const topics = Array.isArray(ssrData?.supportTopics) ? ssrData.supportTopics : []
    jsonLdNodes.push({
      '@context': 'https://schema.org',
      '@type': 'CollectionPage',
      name: title,
      description,
      inLanguage: locale.bcp47,
      ...(canonicalUrl && { url: canonicalUrl }),
      ...(cleanOrigin &&
        topics.length > 0 && {
          mainEntity: {
            '@type': 'ItemList',
            itemListElement: topics.slice(0, 20).map((item, idx) => ({
              '@type': 'ListItem',
              position: idx + 1,
              url: `${cleanOrigin}${localizePath(`/support/t/${item.slug}`, localeKey)}`,
              name: item.title,
            })),
          },
        }),
    })
  }
  // 4. Product Home Page (/, /en, /zh-cn)
  else {
    jsonLdNodes.push({
      '@context': 'https://schema.org',
      '@type': 'SoftwareApplication',
      name: 'DScale',
      operatingSystem: 'Deepin 25 (X11, amd64)',
      applicationCategory: 'UtilitiesApplication',
      softwareVersion: ssrData?.githubSummary?.latestRelease?.replace(/^v/, '') || RELEASE_VERSION,
      description,
      downloadUrl: DEB_DOWNLOAD_URL,
      codeRepository: REPO_URL,
      programmingLanguage: 'C++20',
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
    })
  }

  const alternateLinks = cleanOrigin
    ? [
        ...LOCALE_ORDER.map(key => {
          const item = LOCALES[key]
          return `<link rel="alternate" hreflang="${item.bcp47}" href="${escapeHtml(`${cleanOrigin}${localizePath(subPath, key)}`)}">`
        }),
        `<link rel="alternate" hreflang="x-default" href="${escapeHtml(`${cleanOrigin}${localizePath(subPath, 'br')}`)}">`,
      ].join('\n    ')
    : ''

  const headHtml = [
    `<title>${escapeHtml(title)}</title>`,
    `<meta name="description" content="${escapeHtml(description)}">`,
    `<meta name="keywords" content="${escapeHtml(keywords)}">`,
    `<meta name="robots" content="${robots}">`,
    `<meta name="theme-color" content="#020306">`,
    `<meta property="og:type" content="${ogType}">`,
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
    ...(publishedTime ? [`<meta property="article:published_time" content="${escapeHtml(publishedTime)}">`] : []),
    ...(modifiedTime ? [`<meta property="article:modified_time" content="${escapeHtml(modifiedTime)}">`] : []),
    ...(sectionName ? [`<meta property="article:section" content="${escapeHtml(sectionName)}">`] : []),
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
    ...jsonLdNodes.map(node => `<script type="application/ld+json">${JSON.stringify(node)}</script>`),
  ].join('\n    ')

  return {
    langAttr: locale.bcp47,
    title,
    description,
    headHtml,
  }
}
