import ptDict from '../locales/pt-BR.json'
import enDict from '../locales/en.json'
import zhDict from '../locales/zh-CN.json'

export const REPO_URL = 'https://github.com/vnschneider/dscale'
export const RELEASE_VERSION = '0.1.0'
export const RELEASE_URL = `${REPO_URL}/releases/tag/v${RELEASE_VERSION}`
export const DEB_DOWNLOAD_URL = `${REPO_URL}/releases/download/v${RELEASE_VERSION}/dscale_${RELEASE_VERSION}-1_amd64.deb`

/**
 * Region-aligned locale definitions:
 * Because national flags (br.svg, us.svg, cn.svg) are used in the UI,
 * visible short identifiers strictly use 2-letter country codes: BR, US, CN.
 * Standard BCP-47 tags (pt-BR, en, zh-CN) are kept strictly for HTML lang/hreflang SEO attributes.
 */
export const LOCALES = {
  br: {
    key: 'br',
    regionCode: 'BR',
    flagSrc: '/media/flags/br.svg',
    nativeName: 'Português',
    menuLabel: 'BR · Português',
    bcp47: 'pt-BR',
    ogLocale: 'pt_BR',
    prefix: '',
    shareImage: '/media/share.png',
    manualPath: 'docs/README.pt-BR.md',
  },
  us: {
    key: 'us',
    regionCode: 'US',
    flagSrc: '/media/flags/us.svg',
    nativeName: 'English',
    menuLabel: 'US · English',
    bcp47: 'en',
    ogLocale: 'en_US',
    prefix: '/en',
    shareImage: '/media/share-en.png',
    manualPath: 'README.md',
  },
  cn: {
    key: 'cn',
    regionCode: 'CN',
    flagSrc: '/media/flags/cn.svg',
    nativeName: '简体中文',
    menuLabel: 'CN · 简体中文',
    bcp47: 'zh-CN',
    ogLocale: 'zh_CN',
    prefix: '/zh-cn',
    shareImage: '/media/share-zh-cn.png',
    manualPath: 'docs/README.zh-CN.md',
  },
}

export const LOCALE_ORDER = ['br', 'us', 'cn']

const DICTIONARIES = {
  br: ptDict,
  us: enDict,
  cn: zhDict,
}

export function normalizePathname(pathname = '/') {
  if (!pathname || pathname === '') return '/'
  const clean = pathname.split('?')[0].split('#')[0]
  if (clean.length > 1 && clean.endsWith('/')) {
    return clean.slice(0, -1)
  }
  return clean
}

export function resolveLocaleFromPath(pathname = '/') {
  const clean = normalizePathname(pathname)
  if (clean === '/en' || clean.startsWith('/en/')) {
    const subPath = clean.slice(3) || '/'
    return { localeKey: 'us', locale: LOCALES.us, subPath }
  }
  if (clean === '/zh-cn' || clean.startsWith('/zh-cn/')) {
    const subPath = clean.slice(6) || '/'
    return { localeKey: 'cn', locale: LOCALES.cn, subPath }
  }
  return { localeKey: 'br', locale: LOCALES.br, subPath: clean || '/' }
}

export function localizePath(subPath = '/', localeKey = 'br') {
  const target = LOCALES[localeKey] || LOCALES.br
  const normalizedSub = subPath.startsWith('/') ? subPath : `/${subPath}`
  const cleanSub = normalizedSub === '/' ? '/' : normalizedSub.replace(/\/+$/, '')

  if (!target.prefix) {
    return cleanSub
  }
  return cleanSub === '/' ? target.prefix : `${target.prefix}${cleanSub}`
}

export function getTranslator(localeKey = 'br') {
  const dict = DICTIONARIES[localeKey] || DICTIONARIES.br
  const fallback = DICTIONARIES.us
  return (key, defaultValue) => dict[key] ?? fallback[key] ?? defaultValue ?? key
}
