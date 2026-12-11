import React, { useEffect, useState } from 'react'
import { ArrowUpRight } from 'lucide-react'
import { MarkGithubIcon } from '@primer/octicons-react'
import { Brand } from './Navigation.jsx'
import { repo, manuals, release } from './page.js'

const creator = 'vnschneider'
const profile = `https://github.com/${creator}`
const snapshot = [{ login: creator, avatar: '/media/vnschneider.jpg' }]
const guide = `${repo}/blob/main/CONTRIBUTING.md`

export function Community({ t }) {
  const [people, setPeople] = useState(snapshot)
  useEffect(() => {
    const controller = new AbortController()
    async function load() {
      try {
        const response = await fetch('https://api.github.com/repos/vnschneider/dscale/contributors?per_page=12', { signal: controller.signal, credentials: 'omit' })
        if (!response.ok) return
        const entries = await response.json()
        const users = entries.filter(person => person.type === 'User' && person.login && Number.isSafeInteger(person.id))
        if (users.length) setPeople(users.map(({ login, id }) => ({
          login, avatar: login === creator ? snapshot[0].avatar : `https://avatars.githubusercontent.com/u/${id}?s=96`,
        })))
      } catch {
        // Offline, rate-limited and aborted requests keep the static credits.
      }
    }
    load()
    return () => controller.abort()
  }, [])
  return <section id="contribute" className="community"><section className="wrap community-grid">
    <article><h2>{t('communityTitle')}</h2><p>{t('communityBody')}</p>
      <p className="community-actions"><a className="action" href={guide}>{t('guide')} <ArrowUpRight size={17} /></a>
        <a href={`${repo}/issues`}>{t('issues')}</a></p></article>
    <aside className="credits"><h3>{t('contributors')}</h3><p>{t('commitCredits')}</p>
      <ul>{people.map(({ login, avatar }) => <li key={login}><a href={`https://github.com/${login}`}>
        <img src={avatar} loading="lazy" width="46" height="46" alt="" />@{login}</a></li>)}</ul>
      <a className="text-link" href={`${repo}/graphs/contributors`}><MarkGithubIcon size={18} />{t('history')} <ArrowUpRight size={16} /></a>
    </aside>
  </section></section>
}

export function SiteFooter({ lang, t }) {
  return <footer className="project-footer"><section className="wrap footer-grid">
    <article><Brand lang={lang} /><p>{t('independent')}</p><p>{t('creator')} <a href={profile}>Vinicius Schneider</a></p></article>
    <section><h3>{t('project')}</h3><a href={`${repo}/blob/main/${manuals[lang]}`}>{t('manual')}</a>
      <a href={release}>Release v0.1.0</a></section>
    <section><h3>{t('openSource')}</h3><a href={repo}><MarkGithubIcon size={16} /> GitHub</a><a href={`${repo}/blob/main/LICENSE`}>GPL-3.0-or-later</a></section>
  </section></footer>
}
