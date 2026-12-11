import React from 'react'
import { ChevronDown } from 'lucide-react'
import { MarkGithubIcon } from '@primer/octicons-react'
import { languageNames, locales, repo } from './page.js'

const flags = { 'pt-BR': 'br', en: 'us', 'zh-CN': 'cn' }

function LanguageFlag({ lang }) {
  return <img src={`/media/flags/${flags[lang]}.svg`} width="20" height="15" alt="" />
}

export function Brand({ lang }) {
  return <a className="brand" href={locales[lang]}><img src="/media/dscale.svg" width="36" height="36" alt="" />DScale</a>
}

export function Navigation({ lang, t }) {
  return <header className="masthead"><nav className="wrap primary-nav" aria-label={t('navigation')}>
    <Brand lang={lang} />
    <ul className="section-links">
      <li><a href="#interface">{t('interface')}</a></li>
      <li><a href="#install">{t('install')}</a></li>
      <li><a href="#contribute">{t('contribute')}</a></li>
    </ul>
    <details className="languages"><summary aria-label={`${t('language')}: ${languageNames[lang]}`}>
      <LanguageFlag lang={lang} />{lang}<ChevronDown size={14} aria-hidden="true" />
    </summary><menu>{Object.entries(locales).filter(([code]) => code !== lang).map(([code, path]) =>
      <li key={code}><a href={path} lang={code} hrefLang={code}><LanguageFlag lang={code} />{languageNames[code]}</a></li>)}</menu></details>
    <a href={repo} className="repo-link"><MarkGithubIcon size={20} />GitHub</a>
  </nav></header>
}
