import React, { useState } from 'react'
import { Link } from '@tanstack/react-router'
import { ArrowRight, ArrowUpRight, Check, Copy, Download } from 'lucide-react'
import {
  DEB_DOWNLOAD_URL,
  getTranslator,
  localizePath,
  REPO_URL,
} from '../lib/i18n.js'
import { uiStore, useUiStore } from '../lib/ui-store.js'
import { ContributorAvatarCluster } from '../components/ContributorStack.jsx'

const INSTALL_CMD = 'curl -fsSL https://dscale.fabitz.com.br/install.sh | sh'

export function LandingPage({ localeKey }) {
  const t = getTranslator(localeKey)
  const dtkTheme = useUiStore(s => s.dtkPreviewTheme)
  const [copiedHero, setCopiedHero] = useState(false)
  const [copiedBottom, setCopiedBottom] = useState(false)

  async function copyCommand(setter) {
    try {
      await navigator.clipboard.writeText(INSTALL_CMD)
      setter(true)
      setTimeout(() => setter(false), 2000)
    } catch {
      setter(false)
    }
  }

  return (
    <div>
      {/* ACT 1 — Asymmetric Studio Scene Hero (Always Obsidian #020306 Studio Stage, Apple Pro Display style) */}
      <section className="relative overflow-hidden bg-[#020306] text-[#f4f4f6] pt-10 pb-16 md:pt-16 md:pb-24 lg:min-h-[620px] flex items-center">
        {/* Studio Hardware Photography anchored to the right, melting seamlessly into #020306 */}
        <div
          aria-hidden="true"
          className="hidden lg:block pointer-events-none absolute inset-y-0 right-0 w-[68%] select-none"
        >
          <div className="w-full h-full bg-[#020306] overflow-hidden">
            <img
              src="/media/hero-dual-display.webp"
              width="1671"
              height="941"
              alt=""
              fetchPriority="high"
              className="w-full h-full object-cover object-right studio-hero-mask"
            />
          </div>
        </div>

        <div className="container-shell relative z-10 grid gap-8 lg:grid-cols-12 items-center">
          <div className="lg:col-span-6 flex flex-col gap-6 min-w-0">
            <span className="animate-rise-1 text-[0.82rem] text-[#71717a] tracking-[0.01em]">
              {t('heroMeta')}
            </span>

            <h1 className="animate-rise-1 type-display m-0 max-w-[14ch] text-[#f4f4f6]">
              {t('headline')}
            </h1>

            <p className="animate-rise-2 type-lead !text-[#a1a1aa] m-0 max-w-[46ch]">
              {t('pitch')}
            </p>

            {/* Primary Off-White Pill CTA + Quiet Secondary Pill */}
            <div className="animate-rise-2 flex flex-wrap items-center gap-3 pt-1">
              <a
                href="#install"
                className="inline-flex items-center justify-center h-[2.65rem] px-5 rounded-full bg-[#f4f4f6] hover:bg-white text-[#09090b] text-[0.9rem] font-medium no-underline transition-transform active:scale-[0.98]"
              >
                <span>{t('installAction')}</span>
              </a>

              <Link
                to={localizePath('/docs', localeKey)}
                className="inline-flex items-center justify-center gap-2 h-[2.65rem] px-4 rounded-full bg-[#13151a] hover:bg-[#1a1d24] text-[#f4f4f6] text-[0.9rem] font-medium no-underline border border-white/10 transition-colors"
              >
                <span>{t('exploreWiki')}</span>
                <ArrowRight size={15} strokeWidth={1.7} />
              </Link>
            </div>

            {/* Minimal One-Line Terminal Copy Bar */}
            <div className="animate-rise-3 pt-1 max-w-full">
              <div className="inline-flex items-center gap-2.5 max-w-full rounded-full bg-[#0b0c0f] border border-white/10 pl-4 pr-2 py-1.5">
                <span className="text-[#71717a] select-none text-[0.8rem] font-mono">$</span>
                <div className="overflow-x-auto whitespace-nowrap min-w-0">
                  <code className="text-[0.8rem] text-[#a1a1aa]">
                    {INSTALL_CMD}
                  </code>
                </div>
                <button
                  type="button"
                  onClick={() => copyCommand(setCopiedHero)}
                  aria-label={t('copy')}
                  className="shrink-0 inline-flex items-center gap-1 px-2.5 py-1 rounded-full bg-[#16181e] hover:text-white text-[#a1a1aa] text-[0.76rem] border-0 cursor-pointer transition-colors"
                >
                  {copiedHero ? <Check size={13} strokeWidth={1.8} /> : <Copy size={13} strokeWidth={1.6} />}
                  <span>{copiedHero ? t('copied') : t('copy')}</span>
                </button>
              </div>
            </div>
          </div>

          {/* Mobile / Tablet Studio Hero Render — centered onto the hardware subject */}
          <div className="lg:hidden studio-photo-stage">
            <img
              src="/media/hero-dual-display.webp"
              width="1671"
              height="941"
              alt={t('socialAlt')}
              fetchPriority="high"
              className="w-[136%] max-w-none -ml-[34%] h-auto block studio-photo-vignette"
            />
          </div>
        </div>
      </section>

      {/* ACT 2 — Real Native DTK 6 Window in Double-Bezel Enclosure + Quiet Tabular Facts */}
      <section className="container-shell pt-4 pb-24 md:pb-32">
        <div className="max-w-[980px] mx-auto flex flex-col gap-4">
          <div className="flex items-center justify-between gap-3 flex-wrap px-1">
            <span className="text-[0.83rem] text-[var(--ink-muted)]">
              {t('windowCaption')}
            </span>

            <div
              role="group"
              aria-label="DTK theme preview"
              className="inline-flex p-0.5 rounded-full bg-[var(--bg-surface-1)] border border-[var(--border-subtle)]"
            >
              {[
                ['dark', t('dtkDark')],
                ['light', t('dtkLight')],
              ].map(([id, label]) => {
                const active = dtkTheme === id
                return (
                  <button
                    key={id}
                    type="button"
                    aria-pressed={active}
                    onClick={() =>
                      uiStore.setState(prev => ({ ...prev, dtkPreviewTheme: id }))
                    }
                    className={`px-3 py-1 rounded-full text-[0.78rem] font-medium border-0 cursor-pointer transition-colors ${
                      active
                        ? 'bg-[var(--bg-surface-2)] text-[var(--ink-primary)]'
                        : 'bg-transparent text-[var(--ink-muted)] hover:text-[var(--ink-primary)]'
                    }`}
                  >
                    {label}
                  </button>
                )
              })}
            </div>
          </div>

          <figure className="m-0 double-bezel">
            <div className="double-bezel-inner">
              <img
                src={`/media/dscale-${dtkTheme}.webp`}
                width="915"
                height="910"
                loading="lazy"
                alt={t('windowCaption')}
                className="w-full h-auto block"
              />
            </div>
          </figure>

          {/* Quiet Typographic Engineering Numbers — Zero Icons, Pure Tabular Precision */}
          <div className="pt-12 grid grid-cols-2 lg:grid-cols-4 gap-8">
            {[
              { value: '0.00%', label: t('metricCpu'), note: t('metricCpuNote') },
              { value: '57 MiB', label: t('metricRam'), note: t('metricRamNote') },
              { value: '15 s', label: t('metricWatchdog'), note: t('metricWatchdogNote') },
              { value: 'Solid', label: t('metricSolid'), note: t('metricSolidNote') },
            ].map(item => (
              <div key={item.label} className="flex flex-col gap-1">
                <span className="tabular-nums text-[1.85rem] leading-none font-medium tracking-[-0.03em] text-[var(--ink-primary)]">
                  {item.value}
                </span>
                <span className="text-[0.88rem] font-medium text-[var(--ink-secondary)] pt-1">
                  {item.label}
                </span>
                <span className="text-[0.81rem] text-[var(--ink-muted)]">
                  {item.note}
                </span>
              </div>
            ))}
          </div>
        </div>
      </section>

      {/* ACT 3 — Asymmetric Editorial Split: Optical Crystal Density Calibration */}
      <section className="container-shell py-20 md:py-28 grid gap-12 lg:grid-cols-12 items-center">
        <div className="lg:col-span-5 flex flex-col gap-4">
          <span className="text-[0.81rem] text-[var(--ink-muted)]">
            {t('opticsLabel')}
          </span>
          <h2 className="type-h2 m-0 text-[var(--ink-primary)]">
            {t('opticsTitle')}
          </h2>
          <p className="type-body text-[var(--ink-secondary)] m-0">
            {t('opticsBody')}
          </p>
          <div className="pt-2">
            <Link
              to={localizePath('/docs/internals', localeKey)}
              className="inline-flex items-center gap-1.5 text-[0.9rem] font-medium text-[var(--ink-primary)] hover:text-[var(--accent-text)] no-underline transition-colors"
            >
              <span>{t('opticsLink')}</span>
              <ArrowRight size={15} strokeWidth={1.7} />
            </Link>
          </div>
        </div>

        <div className="lg:col-span-7 studio-photo-stage">
          <img
            src="/media/optical-pixel-prism.webp"
            width="1672"
            height="941"
            loading="lazy"
            alt={t('opticsTitle')}
            className="w-full h-auto block studio-photo-vignette"
          />
        </div>
      </section>

      {/* ACT 4 — Asymmetric 7 / 5 Hardware Moments (Watchdog Safety Dial + DDC/CI Luminance) */}
      <section className="container-shell py-20 md:py-28 grid gap-10 lg:grid-cols-12 items-start">
        {/* 7-Column Moment: 15-Second Watchdog Rotary Dial */}
        <article className="lg:col-span-7 flex flex-col gap-6">
          <div className="studio-photo-stage">
            <img
              src="/media/watchdog-dial.webp"
              width="1448"
              height="1086"
              loading="lazy"
              alt={t('watchdogTitle')}
              className="w-full aspect-[16/11] object-cover block studio-photo-vignette"
            />
          </div>

          <div className="flex flex-col gap-2.5 max-w-[56ch]">
            <span className="text-[0.81rem] text-[var(--signal-watchdog)]">
              {t('watchdogLabel')}
            </span>
            <h3 className="text-[1.4rem] leading-[1.2] tracking-[-0.02em] font-semibold m-0 text-[var(--ink-primary)]">
              {t('watchdogTitle')}
            </h3>
            <p className="type-body text-[var(--ink-secondary)] m-0">
              {t('watchdogBody')}
            </p>
          </div>
        </article>

        {/* 5-Column Moment: Hardware DDC/CI Backlight & EDID Profiles */}
        <article className="lg:col-span-5 flex flex-col gap-6">
          <div className="studio-photo-stage">
            <img
              src="/media/ddc-studio-glow.webp"
              width="1448"
              height="1086"
              loading="lazy"
              alt={t('ddcTitle')}
              className="w-full aspect-[4/3] object-cover block studio-photo-vignette"
            />
          </div>

          <div className="flex flex-col gap-2.5">
            <span className="text-[0.81rem] text-[var(--ink-muted)]">
              {t('ddcLabel')}
            </span>
            <h3 className="text-[1.4rem] leading-[1.2] tracking-[-0.02em] font-semibold m-0 text-[var(--ink-primary)]">
              {t('ddcTitle')}
            </h3>
            <p className="type-body text-[var(--ink-secondary)] m-0">
              {t('ddcBody')}
            </p>
          </div>
        </article>
      </section>

      {/* ACT 4.5 — Open Source & Live GitHub Contributors Section */}
      <section className="container-shell py-20 md:py-28 grid gap-10 lg:grid-cols-12 items-center">
        <div className="lg:col-span-6 flex flex-col gap-4">
          <span className="text-[0.81rem] text-[var(--ink-muted)]">
            {t('ossLabel')}
          </span>
          <h2 className="type-h2 m-0 text-[var(--ink-primary)] max-w-[18ch]">
            {t('ossTitle')}
          </h2>
          <p className="type-body text-[var(--ink-secondary)] m-0 max-w-[50ch]">
            {t('ossBody')}
          </p>
          <div className="flex flex-wrap items-center gap-3 pt-2">
            <a
              href={`${REPO_URL}/blob/main/CONTRIBUTING.md`}
              target="_blank"
              rel="noreferrer"
              className="btn-primary-pill"
            >
              <span>{t('ossContributeCta')}</span>
              <ArrowUpRight size={15} strokeWidth={1.7} />
            </a>

            <Link
              to={localizePath('/support', localeKey)}
              className="btn-ghost-pill"
            >
              <span>{t('ossForumCta')}</span>
              <ArrowRight size={15} strokeWidth={1.7} />
            </Link>
          </div>
        </div>

        <div className="lg:col-span-6">
          <ContributorAvatarCluster t={t} />
        </div>
      </section>

      {/* ACT 5 — Restrained Warp-Style Terminal Install Block */}
      <section id="install" className="container-shell pt-16 pb-12">
        <div className="rounded-[22px] bg-[var(--bg-surface-1)] border border-[var(--border-subtle)] p-7 sm:p-10 lg:p-12 grid gap-8 lg:grid-cols-12 items-center">
          <div className="lg:col-span-6 flex flex-col gap-3">
            <h2 className="type-h2 m-0 text-[var(--ink-primary)]">
              {t('terminalTitle')}
            </h2>
            <p className="type-body text-[var(--ink-secondary)] m-0 max-w-[48ch]">
              {t('terminalSubtitle')}
            </p>
          </div>

          <div className="lg:col-span-6 flex flex-col gap-4 min-w-0">
            <div className="flex items-center gap-3 rounded-xl bg-[var(--bg-canvas)] border border-[var(--border-subtle)] px-4 py-3 min-w-0">
              <span className="text-[var(--ink-muted)] font-mono text-[0.85rem] select-none">$</span>
              <div className="overflow-x-auto whitespace-nowrap flex-1 min-w-0">
                <code className="text-[0.85rem] text-[var(--ink-primary)]">
                  {INSTALL_CMD}
                </code>
              </div>
              <button
                type="button"
                onClick={() => copyCommand(setCopiedBottom)}
                className="btn-primary-pill !h-8 !px-3.5 !text-[0.8rem] shrink-0"
              >
                {copiedBottom ? <Check size={13} strokeWidth={1.9} /> : <Copy size={13} strokeWidth={1.7} />}
                <span>{copiedBottom ? t('copied') : t('copy')}</span>
              </button>
            </div>

            <div className="flex flex-wrap items-center gap-5 text-[0.84rem]">
              <a
                href={DEB_DOWNLOAD_URL}
                className="inline-flex items-center gap-1.5 text-[var(--ink-primary)] hover:text-[var(--accent-text)] no-underline font-medium"
              >
                <Download size={14} strokeWidth={1.7} />
                <span>{t('downloadDeb')}</span>
              </a>

              <a
                href="/install.sh"
                target="_blank"
                rel="noreferrer"
                className="inline-flex items-center gap-1 text-[var(--ink-secondary)] hover:text-[var(--ink-primary)] no-underline"
              >
                <span>{t('viewScript')}</span>
                <ArrowUpRight size={14} strokeWidth={1.6} />
              </a>

              <Link
                to={localizePath('/support', localeKey)}
                className="text-[var(--ink-secondary)] hover:text-[var(--ink-primary)] no-underline"
              >
                {t('openSupport')}
              </Link>
            </div>

            <p className="m-0 pt-1 text-[0.79rem] leading-relaxed text-[var(--ink-muted)]">
              {t('limitation')}
            </p>
          </div>
        </div>
      </section>
    </div>
  )
}
