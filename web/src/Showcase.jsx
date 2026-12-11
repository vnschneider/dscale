import React, { useEffect, useRef, useState, useSyncExternalStore } from 'react'
import { createStore } from '@tanstack/store'
import { Theme } from '@astryxdesign/core/theme'
import { Button } from '@astryxdesign/core/Button'
import { SegmentedControl, SegmentedControlItem } from '@astryxdesign/core/SegmentedControl'
import {
  ArrowUpRight, Maximize2 as ArrowsOut, BookOpen, Check, Code, Copy, Download as DownloadSimple,
  Laptop, Monitor, Moon, SlidersHorizontal, Grid2X2 as SquaresFour, Layers as Stack,
  Sun, SquareTerminal as TerminalWindow, Timer,
} from 'lucide-react'
import { deb, manuals, release, repo } from './page.js'
import { Navigation } from './Navigation.jsx'
import { Community, SiteFooter } from './Community.jsx'
import { translation } from './translations.js'

function Glyph({ icon: Icon, size = 20 }) {
  return <Icon size={size} strokeWidth={1.75} aria-hidden="true" focusable="false" />
}

function ModeSwitch({ label, value, onChange, options }) {
  return <SegmentedControl size="md" label={label} value={value} onChange={onChange}>
    {options.map(([id, text, icon]) =>
      <SegmentedControlItem key={id} value={id} label={text} icon={<Glyph icon={icon} size={18} />} />)}
  </SegmentedControl>
}

function Screen({ laptop = false, percent }) {
  const kind = laptop ? 'laptop' : 'monitor'
  return <section className={`device ${kind}`} aria-label={laptop ? 'eDP-1' : 'HDMI-1'}>
    <figure className="bezel"><picture className="glass">
      <img className="panorama" src="/media/tide.webp" width="1000" height="650" alt="" fetchPriority="high" />
    </picture><output className="readout" data-percent={kind}>{percent}%</output></figure>
    <i className="foot" aria-hidden="true" />
    <small className="model"><Glyph icon={laptop ? Laptop : Monitor} size={16} />{laptop ? 'eDP-1 · 1920 × 1200' : 'HDMI-1 · 1600 × 900'}</small>
  </section>
}

function ScaleDemo({ t, profile, onChange, ready }) {
  return <figure className="exhibit" data-profile={profile} aria-label={t('illustration')}>
    <header className="stage-top"><b><Glyph icon={SlidersHorizontal} />{t('workstation')}</b><small>XRandR / X11</small></header>
    <section className="devices" aria-label={t('preview')}><Screen percent={profile === 'work' ? 90 : 100} /><Screen laptop percent={profile === 'work' ? 115 : 100} /></section>
    <figcaption><b>{t('preview')}</b>{ready && <ModeSwitch label={t('preview')} value={profile} onChange={onChange}
      options={[['native', t('default'), SquaresFour], ['work', t('perScreen'), SlidersHorizontal]]} />}</figcaption>
  </figure>
}

function Interface({ lang, t, theme, onChange, ready }) {
  const src = `/media/dscale-${theme}.webp`
  return <section className="interface wrap" id="interface"><article className="details">
    <h2>{t('inside')}</h2><p>{t('map')}</p>
    <dl>{[[Timer, 'countdown'], [Stack, 'profiles']].map(([icon, key]) => <React.Fragment key={key}>
      <dt><Glyph icon={icon} size={26} />{t(key)}</dt><dd>{t(`${key}Body`)}</dd>
    </React.Fragment>)}</dl>
    <a className="text-link" href={`${repo}/blob/main/${manuals[lang]}`}><Glyph icon={BookOpen} />{t('manual')}<Glyph icon={ArrowUpRight} size={16} /></a>
  </article><figure className="capture">
    <a id="full-shot" href={src} aria-label={t('fullSize')}><img id="shot" src={src} loading="lazy" width="915" height="910" alt={t('windowAlt')} />
      <i className="expand"><Glyph icon={ArrowsOut} /></i></a>
    <figcaption><b>Qt 6 / DTK 6</b>{ready && <ModeSwitch value={theme} onChange={onChange} label={t('interface')}
      options={[['light', t('light'), Sun], ['dark', t('dark'), Moon]]} />}</figcaption>
  </figure></section>
}

function Install({ origin, ready, t }) {
  const command = origin ? `curl -fsSLo dscale-install.sh ${origin}/install.sh && sh dscale-install.sh` : 'sudo apt install ./dscale_0.1.0-1_amd64.deb'
  const codeRef = useRef(null)
  const [feedback, setFeedback] = useState('')
  async function copyCommand() {
    try {
      await navigator.clipboard.writeText(command)
      setFeedback('copied')
    } catch {
      const range = document.createRange()
      range.selectNodeContents(codeRef.current)
      const selection = window.getSelection()
      selection.removeAllRanges()
      selection.addRange(range)
      setFeedback('selected')
    }
  }
  return <section className="install" id="install"><section className="wrap install-grid">
    <article><h2>{t('installTitle')}</h2><p>Deepin 25 · amd64 · X11</p>
      <a className="action" href={deb}><Glyph icon={DownloadSimple} />{t('download')}</a>
      <a className="release" href={release}>Release v0.1.0 <Glyph icon={ArrowUpRight} size={16} /></a></article>
    <article><h3><Glyph icon={TerminalWindow} size={28} />{t('terminal')}</h3><p>{origin ? t('scriptIntro') : t('aptIntro')}</p>
      <pre><code id="command" ref={codeRef}>{command}</code></pre><footer className="command-tools"><a href="/install.sh"><Glyph icon={Code} />{t('viewScript')}</a>
        {ready && <Button label={t('copy')} icon={<Glyph icon={feedback === 'copied' ? Check : Copy} />} onClick={copyCommand} />}</footer>
      <output role="status">{feedback && t(feedback)}</output><p className="note">{t('limitation')}</p></article></section></section>
}

export function Showcase({ lang, origin, pageTheme }) {
  const t = translation(lang)
  const [store] = useState(() => createStore({ profile: 'work', theme: 'light' }))
  const snapshot = () => store.state
  const { profile, theme } = useSyncExternalStore(callback => {
    const subscription = store.subscribe(callback)
    return () => subscription.unsubscribe()
  }, snapshot, snapshot)
  const update = key => value => store.setState(state => ({ ...state, [key]: value }))
  const [ready, setReady] = useState(false)
  useEffect(() => setReady(true), [])
  return <Theme theme={pageTheme} mode="light"><a className="skip" href="#content">{t('skip')}</a><Navigation lang={lang} t={t} />
    <main id="content"><section className="hero wrap"><article className="intro"><p className="platform">DScale · Deepin 25</p><h1>{t('headline')}</h1>
      <p>{t('pitch')}</p><a className="action" href="#install"><Glyph icon={DownloadSimple} />{t('installAction')}</a>
    </article><ScaleDemo t={t} profile={profile} onChange={update('profile')} ready={ready} /></section>
    <Interface lang={lang} t={t} theme={theme} onChange={update('theme')} ready={ready} />
    <aside className="proof wrap"><img src="/media/confirm.webp" width="440" height="168" loading="lazy" alt={t('dialogAlt')} />
      <article><h3>{t('confirmTitle')}</h3><p>{t('dialogBody')}</p><a className="text-link" href={`${repo}/blob/main/docs/11-DECISOES-E-RELATORIO-DE-TESTES.md`}>{t('report')} <Glyph icon={ArrowUpRight} size={16} /></a></article></aside>
    <Install t={t} origin={origin} ready={ready} /><Community t={t} /></main>
    <SiteFooter lang={lang} t={t} /></Theme>
}
