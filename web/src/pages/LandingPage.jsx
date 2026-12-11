import React, { useState } from 'react'
import { Link } from '@tanstack/react-router'
import {
  ArrowRight,
  ArrowUpRight,
  BookOpen,
  Check,
  Copy,
  Cpu,
  Download,
  HardDrive,
  Laptop,
  Layers,
  Monitor,
  Moon,
  ShieldCheck,
  SlidersHorizontal,
  Sun,
  Timer,
  Wrench,
} from 'lucide-react'
import {
  DEB_DOWNLOAD_URL,
  getTranslator,
  localizePath,
  RELEASE_URL,
} from '../lib/i18n.js'
import { uiStore, useUiStore } from '../lib/ui-store.js'

const INSTALL_CMD = 'curl -fsSL https://dscale.fabitz.com.br/install.sh | sh'

export function LandingPage({ localeKey }) {
  const t = getTranslator(localeKey)
  const profile = useUiStore(s => s.workbenchProfile)
  const dtkTheme = useUiStore(s => s.dtkPreviewTheme)
  const [copied, setCopied] = useState(false)

  const hdmiScale = profile === 'work' ? 90 : 100
  const edpScale = profile === 'work' ? 115 : 100
  const logicalScreen = profile === 'work' ? '3448 × 1044' : '3520 × 1200'

  async function handleCopyInstall() {
    try {
      await navigator.clipboard.writeText(INSTALL_CMD)
      setCopied(true)
      setTimeout(() => setCopied(false), 2200)
    } catch {
      setCopied(false)
    }
  }

  return (
    <div className="pb-10">
      {/* 1. Hero + Immediate One-Line Installer + Dual-Monitor Optical Workbench */}
      <section className="container-shell pt-10 md:pt-16 pb-14 grid gap-10 lg:grid-cols-[1.05fr_1.15fr] items-center">
        <div className="flex flex-col gap-5 min-w-0">
          <h1 className="type-display m-0 max-w-[16ch]">
            {t('headline')}
          </h1>

          <p className="type-lead m-0 max-w-[54ch]">
            {t('pitch')}
          </p>

          {/* First-fold Terminal Installer Bar — never wraps mid-URL on 390px */}
          <div className="rounded-xl border border-[var(--border-strong)] bg-[var(--bg-surface-1)] p-3.5 flex flex-col gap-2.5 min-w-0">
            <div className="flex items-center justify-between gap-2 flex-wrap text-[0.82rem] text-[var(--ink-secondary)]">
              <span className="font-mono-tabular">{t('quickInstallLabel')}</span>
              <a
                href="/install.sh"
                target="_blank"
                rel="noreferrer"
                className="inline-flex items-center gap-1 text-[var(--accent-text)] hover:underline no-underline font-medium"
              >
                <span>{t('viewScript')}</span>
                <ArrowUpRight size={14} />
              </a>
            </div>

            <div className="flex items-center gap-2 rounded-lg bg-[var(--bg-canvas)] border border-[var(--border-subtle)] px-3 py-2 min-w-0">
              <div className="overflow-x-auto whitespace-nowrap flex-1 min-w-0 py-0.5">
                <code className="text-[0.8rem] text-[var(--ink-primary)]">
                  {INSTALL_CMD}
                </code>
              </div>
              <button
                type="button"
                onClick={handleCopyInstall}
                className="shrink-0 inline-flex items-center gap-1.5 px-2.5 py-1.5 rounded-md bg-[var(--accent-cobalt)] hover:bg-[var(--accent-cobalt-hover)] text-[var(--accent-contrast)] text-[0.82rem] font-semibold border-0 cursor-pointer transition-colors"
              >
                {copied ? <Check size={14} /> : <Copy size={14} />}
                <span>{copied ? t('copied') : t('copy')}</span>
              </button>
            </div>
          </div>

          <div className="flex flex-wrap items-center gap-3 pt-1">
            <Link
              to={localizePath('/docs', localeKey)}
              className="inline-flex items-center gap-2 px-4 py-2.5 rounded-lg bg-[var(--accent-cobalt)] hover:bg-[var(--accent-cobalt-hover)] text-[var(--accent-contrast)] text-[0.93rem] font-semibold no-underline transition-colors"
            >
              <BookOpen size={17} />
              <span>{t('exploreWiki')}</span>
              <ArrowRight size={16} />
            </Link>

            <Link
              to={localizePath('/support', localeKey)}
              className="inline-flex items-center gap-2 px-4 py-2.5 rounded-lg border border-[var(--border-strong)] bg-[var(--bg-surface-1)] hover:bg-[var(--bg-surface-2)] text-[var(--ink-primary)] text-[0.93rem] font-medium no-underline transition-colors"
            >
              <Wrench size={16} />
              <span>{t('openSupport')}</span>
            </Link>

            <a
              href={DEB_DOWNLOAD_URL}
              className="inline-flex items-center gap-1.5 px-3.5 py-2.5 rounded-lg text-[var(--ink-secondary)] hover:text-[var(--ink-primary)] text-[0.88rem] font-mono-tabular no-underline"
            >
              <Download size={15} />
              <span>{t('downloadDeb')}</span>
            </a>
          </div>
        </div>

        {/* Optical Calibration Workbench Card (Phase 1 Foundation, expanded into full interactive drag/slider canvas in Sprint 2) */}
        <div
          data-ui="x11-workbench"
          className="rounded-xl border border-[var(--border-strong)] bg-[var(--bg-surface-1)] p-4 sm:p-5 space-y-4 min-w-0"
        >
          <div className="flex items-center justify-between gap-2 flex-wrap border-b border-[var(--border-subtle)] pb-3">
            <div className="inline-flex items-center gap-2 font-semibold text-[0.92rem]">
              <SlidersHorizontal size={16} className="text-[var(--accent-cobalt)]" />
              <span>{t('workstation')}</span>
            </div>
            <span className="font-mono-tabular text-[0.8rem] px-2 py-0.5 rounded bg-[var(--bg-surface-2)] text-[var(--ink-secondary)]">
              Screen 0: {logicalScreen}
            </span>
          </div>

          <div className="grid sm:grid-cols-[1.08fr_0.92fr] gap-3 items-end py-2">
            {/* External Monitor 94 PPI */}
            <div className="rounded-lg border border-[var(--border-strong)] bg-[var(--bg-canvas)] p-3 space-y-2.5">
              <div className="flex items-center justify-between text-[0.8rem] font-mono-tabular">
                <span className="inline-flex items-center gap-1.5 text-[var(--ink-primary)] font-semibold">
                  <Monitor size={14} className="text-[var(--accent-cobalt)]" />
                  HDMI-1 · 94 PPI
                </span>
                <span className="px-1.5 py-0.5 rounded bg-[var(--accent-soft)] text-[var(--accent-text)] font-semibold">
                  {hdmiScale}%
                </span>
              </div>

              <div
                className="rounded border border-[var(--border-subtle)] bg-[var(--bg-surface-1)] p-2.5 font-mono-tabular transition-transform origin-top-left overflow-hidden"
                style={{
                  fontSize: profile === 'work' ? '0.78rem' : '0.91rem',
                  lineHeight: 1.45,
                }}
              >
                <div className="text-[var(--ink-secondary)]">$ dscale --status</div>
                <div className="text-[var(--signal-verified)]">
                  XFixed: {profile === 'work' ? '72817 (1.1111)' : '65536 (1.0000)'}
                </div>
                <div className="text-[var(--ink-primary)]">
                  {profile === 'work' ? '1778 × 1000 +0+6' : '1600 × 900 +0+150'}
                </div>
              </div>

              <div className="text-[0.78rem] font-mono-tabular text-[var(--ink-secondary)]">
                1600 × 900 @ 60.00 Hz
              </div>
            </div>

            {/* Laptop Integrated Panel 142 PPI */}
            <div className="rounded-lg border border-[var(--accent-cobalt)] bg-[var(--bg-canvas)] p-3 space-y-2.5">
              <div className="flex items-center justify-between text-[0.8rem] font-mono-tabular">
                <span className="inline-flex items-center gap-1.5 text-[var(--ink-primary)] font-semibold">
                  <Laptop size={14} className="text-[var(--accent-text)]" />
                  eDP-1 (Primary) · 142 PPI
                </span>
                <span className="px-1.5 py-0.5 rounded bg-[var(--accent-soft)] text-[var(--accent-text)] font-semibold">
                  {edpScale}%
                </span>
              </div>

              <div
                className="rounded border border-[var(--border-subtle)] bg-[var(--bg-surface-1)] p-2.5 font-mono-tabular transition-transform origin-top-left overflow-hidden"
                style={{
                  fontSize: profile === 'work' ? '0.8rem' : '0.67rem',
                  lineHeight: 1.45,
                }}
              >
                <div className="text-[var(--ink-secondary)]">DTK 6 · Deepin 25</div>
                <div className="text-[var(--signal-verified)]">
                  XFixed: {profile === 'work' ? '56987 (0.8696)' : '65536 (1.0000)'}
                </div>
                <div className="text-[var(--ink-primary)]">
                  {profile === 'work' ? '1670 × 1044 +1778+0' : '1920 × 1200 +1600+0'}
                </div>
              </div>

              <div className="text-[0.78rem] font-mono-tabular text-[var(--ink-secondary)]">
                1920 × 1200 @ 60.00 Hz
              </div>
            </div>
          </div>

          <div className="flex items-center justify-between gap-3 flex-wrap pt-2 border-t border-[var(--border-subtle)]">
            <span className="type-meta text-[var(--ink-secondary)]">{t('preview')}</span>
            <div
              role="group"
              aria-label={t('preview')}
              className="inline-flex p-1 rounded-lg bg-[var(--bg-canvas)] border border-[var(--border-subtle)]"
            >
              {[
                ['native', t('default')],
                ['work', t('perScreen')],
              ].map(([id, label]) => {
                const active = profile === id
                return (
                  <button
                    key={id}
                    type="button"
                    aria-pressed={active}
                    onClick={() =>
                      uiStore.setState(prev => ({ ...prev, workbenchProfile: id }))
                    }
                    className={`px-3 py-1.5 rounded-md text-[0.82rem] font-medium border-0 cursor-pointer transition-colors ${
                      active
                        ? 'bg-[var(--accent-cobalt)] text-[var(--accent-contrast)]'
                        : 'bg-transparent text-[var(--ink-secondary)] hover:text-[var(--ink-primary)]'
                    }`}
                  >
                    {label}
                  </button>
                )
              })}
            </div>
          </div>
        </div>
      </section>

      {/* 2. Audited Engineering Metrics Strip */}
      <section className="bg-[var(--bg-surface-1)]">
        <div className="container-shell py-8 grid gap-6 sm:grid-cols-2 lg:grid-cols-4">
          {[
            { icon: Cpu, value: '0.00%', label: t('metricCpu'), note: t('metricCpuNote') },
            { icon: HardDrive, value: '~57 MiB', label: t('metricRam'), note: t('metricRamNote') },
            { icon: Timer, value: '15 s', label: t('metricWatchdog'), note: t('metricWatchdogNote') },
            { icon: ShieldCheck, value: 'APT / Solid', label: t('metricSolid'), note: t('metricSolidNote') },
          ].map(metric => {
            const Icon = metric.icon
            return (
              <div key={metric.label} className="space-y-1">
                <div className="flex items-center gap-2 text-[var(--ink-secondary)] type-meta">
                  <Icon size={16} className="text-[var(--accent-cobalt)]" />
                  <span>{metric.label}</span>
                </div>
                <div className="font-mono-tabular text-[1.65rem] font-bold text-[var(--ink-primary)] tracking-tight">
                  {metric.value}
                </div>
                <p className="m-0 text-[0.83rem] text-[var(--ink-secondary)]">{metric.note}</p>
              </div>
            )
          })}
        </div>
      </section>

      {/* 3. Native DTK 6 Window Preview & Transactional Safety */}
      <section className="container-shell pt-16 grid gap-10 lg:grid-cols-[0.95fr_1.05fr] items-center">
        <div className="flex flex-col gap-5">
          <h2 className="type-h2 m-0">{t('inside')}</h2>
          <p className="type-body text-[var(--ink-secondary)] m-0 max-w-[60ch]">{t('map')}</p>

          <div className="space-y-4 pt-2">
            <div className="rounded-lg border border-[var(--border-subtle)] bg-[var(--bg-surface-1)] p-4 space-y-1.5">
              <div className="flex items-center gap-2 font-semibold text-[0.96rem]">
                <Timer size={18} className="text-[var(--signal-watchdog)]" />
                <span>{t('countdown')}</span>
              </div>
              <p className="m-0 type-meta text-[var(--ink-secondary)]">{t('countdownBody')}</p>
            </div>

            <div className="rounded-lg border border-[var(--border-subtle)] bg-[var(--bg-surface-1)] p-4 space-y-1.5">
              <div className="flex items-center gap-2 font-semibold text-[0.96rem]">
                <Layers size={18} className="text-[var(--accent-cobalt)]" />
                <span>{t('profiles')}</span>
              </div>
              <p className="m-0 type-meta text-[var(--ink-secondary)]">{t('profilesBody')}</p>
            </div>
          </div>

          <div className="rounded-lg border border-[var(--border-subtle)] bg-[var(--bg-surface-1)] p-4 space-y-1">
            <strong className="block text-[0.88rem] text-[var(--ink-primary)]">
              {t('limitationTitle')}
            </strong>
            <p className="m-0 text-[0.84rem] text-[var(--ink-secondary)]">
              {t('limitation')}
            </p>
          </div>
        </div>

        <figure className="m-0 rounded-xl border border-[var(--border-strong)] bg-[var(--bg-surface-1)] p-3 sm:p-4 space-y-3">
          <a
            href={`/media/dscale-${dtkTheme}.webp`}
            target="_blank"
            rel="noreferrer"
            className="block rounded-lg overflow-hidden border border-[var(--border-subtle)]"
          >
            <img
              src={`/media/dscale-${dtkTheme}.webp`}
              width="915"
              height="910"
              loading="lazy"
              alt="DScale Qt 6 / DTK 6 native window"
              className="w-full h-auto block"
            />
          </a>
          <figcaption className="flex items-center justify-between gap-2 flex-wrap px-1">
            <span className="font-mono-tabular text-[0.83rem] text-[var(--ink-secondary)]">
              Qt 6.8 · DTK 6.7 · <a href={RELEASE_URL} target="_blank" rel="noreferrer" className="text-[var(--accent-text)]">v0.1.0</a>
            </span>
            <div className="inline-flex p-1 rounded-lg bg-[var(--bg-canvas)] border border-[var(--border-subtle)]">
              {[
                ['dark', 'Dark', Moon],
                ['light', 'Light', Sun],
              ].map(([id, label, Icon]) => {
                const active = dtkTheme === id
                return (
                  <button
                    key={id}
                    type="button"
                    onClick={() =>
                      uiStore.setState(prev => ({ ...prev, dtkPreviewTheme: id }))
                    }
                    className={`inline-flex items-center gap-1.5 px-2.5 py-1 rounded text-[0.8rem] font-medium border-0 cursor-pointer ${
                      active
                        ? 'bg-[var(--bg-surface-2)] text-[var(--ink-primary)]'
                        : 'bg-transparent text-[var(--ink-secondary)]'
                    }`}
                  >
                    <Icon size={13} />
                    <span>{label}</span>
                  </button>
                )
              })}
            </div>
          </figcaption>
        </figure>
      </section>
    </div>
  )
}
