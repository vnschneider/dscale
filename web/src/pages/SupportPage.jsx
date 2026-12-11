import React, { useState } from 'react'
import { useQuery } from '@tanstack/react-query'
import {
  ArrowUpRight,
  Check,
  Copy,
  Cpu,
  GitPullRequest,
  ShieldCheck,
  Terminal,
} from 'lucide-react'
import { MarkGithubIcon } from '@primer/octicons-react'
import { getTranslator, RELEASE_VERSION, REPO_URL } from '../lib/i18n.js'

const BASELINE_HARDWARE = [
  {
    id: 1,
    device: 'Notebook 16" (N160JCE-ELL)',
    gpu: 'Intel Integrated (X11 modesetting)',
    displays: 'eDP-1 1920×1200 (142 PPI) + HDMI-1 1600×900 (94 PPI)',
    scales: '115% + 90%',
    ddc: 'Supported (VCP 0x10)',
    solid: 'Solid Enabled',
    status: 'Verified',
  },
]

const BASELINE_GITHUB = {
  openIssues: 0,
  latestRelease: `v${RELEASE_VERSION}`,
  contributors: [{ login: 'vnschneider', avatar: '/media/vnschneider.jpg' }],
}

export function SupportPage({ localeKey }) {
  const t = getTranslator(localeKey)
  const [copiedCmd, setCopiedCmd] = useState('')

  const githubQuery = useQuery({
    queryKey: ['github-summary'],
    queryFn: async () => {
      const res = await fetch('/api/github/summary')
      if (!res.ok) throw new Error('fallback')
      return res.json()
    },
    initialData: BASELINE_GITHUB,
    staleTime: 60_000,
    retry: false,
  })

  const matrixQuery = useQuery({
    queryKey: ['hardware-matrix'],
    queryFn: async () => {
      const res = await fetch('/api/hardware-matrix')
      if (!res.ok) throw new Error('fallback')
      const data = await res.json()
      return Array.isArray(data.items) && data.items.length ? data.items : BASELINE_HARDWARE
    },
    initialData: BASELINE_HARDWARE,
    staleTime: 60_000,
    retry: false,
  })

  async function copyText(id, text) {
    try {
      await navigator.clipboard.writeText(text)
      setCopiedCmd(id)
      setTimeout(() => setCopiedCmd(''), 2000)
    } catch {
      setCopiedCmd('')
    }
  }

  const gh = githubQuery.data || BASELINE_GITHUB
  const rows = matrixQuery.data || BASELINE_HARDWARE

  return (
    <div className="container-shell pt-10 pb-12 space-y-10">
      <header className="space-y-3 max-w-3xl">
        <h1 className="type-h2 m-0">{t('supportTitle')}</h1>
        <p className="type-lead m-0">{t('supportSubtitle')}</p>
      </header>

      <div className="grid gap-6 lg:grid-cols-[1.2fr_0.8fr]">
        {/* DScale Doctor & Emergency CLI Card (Foundation for Sprint 4 Full Analyzer) */}
        <section className="rounded-xl border border-[var(--border-strong)] bg-[var(--bg-surface-1)] p-6 space-y-4">
          <div className="flex items-center justify-between gap-2 flex-wrap">
            <h2 className="text-[1.15rem] font-semibold m-0 inline-flex items-center gap-2">
              <Terminal size={19} className="text-[var(--accent-cobalt)]" />
              <span>{t('supportDoctorTitle')}</span>
            </h2>
            <span className="inline-flex items-center gap-1 text-[0.78rem] font-mono-tabular px-2 py-0.5 rounded bg-[var(--signal-verified-soft)] text-[var(--signal-verified)] font-semibold">
              <ShieldCheck size={13} />
              Privacy-Sanitized JSON
            </span>
          </div>

          <p className="type-meta text-[var(--ink-secondary)] m-0">
            {t('supportDoctorBody')}
          </p>

          {[
            { id: 'diag', label: 'Exportar diagnóstico sanitizado', cmd: 'dscale --diagnose' },
            { id: 'reset', label: 'Recuperação imediata X11 (100% nativo)', cmd: 'DISPLAY=:0 dscale --reset' },
          ].map(item => (
            <div key={item.id} className="space-y-1.5">
              <div className="text-[0.8rem] text-[var(--ink-secondary)] font-medium">
                {item.label}
              </div>
              <div className="flex items-center gap-2 rounded-lg bg-[var(--bg-canvas)] border border-[var(--border-subtle)] px-3 py-2">
                <code className="flex-1 overflow-x-auto whitespace-nowrap text-[0.85rem] text-[var(--ink-primary)]">
                  {item.cmd}
                </code>
                <button
                  type="button"
                  onClick={() => copyText(item.id, item.cmd)}
                  className="shrink-0 inline-flex items-center gap-1 px-2.5 py-1 rounded bg-[var(--bg-surface-2)] hover:border-[var(--border-strong)] border border-[var(--border-subtle)] text-[var(--ink-primary)] text-[0.78rem] cursor-pointer"
                >
                  {copiedCmd === item.id ? <Check size={13} className="text-[var(--signal-verified)]" /> : <Copy size={13} />}
                  <span>{copiedCmd === item.id ? t('copied') : t('copy')}</span>
                </button>
              </div>
            </div>
          ))}
        </section>

        {/* Server-Cached GitHub Repository Pulse (Zero Client Rate-Limit) */}
        <section className="rounded-xl border border-[var(--border-subtle)] bg-[var(--bg-surface-1)] p-6 space-y-5">
          <div className="flex items-center justify-between gap-2">
            <h2 className="text-[1.1rem] font-semibold m-0 inline-flex items-center gap-2">
              <MarkGithubIcon size={18} />
              <span>{t('supportGithubTitle')}</span>
            </h2>
          </div>

          <div className="grid grid-cols-2 gap-3">
            <div className="rounded-lg bg-[var(--bg-canvas)] border border-[var(--border-subtle)] p-3.5">
              <div className="text-[0.78rem] text-[var(--ink-secondary)]">{t('supportOpenIssues')}</div>
              <div className="font-mono-tabular text-[1.45rem] font-bold text-[var(--ink-primary)]">
                {gh.openIssues}
              </div>
            </div>
            <div className="rounded-lg bg-[var(--bg-canvas)] border border-[var(--border-subtle)] p-3.5">
              <div className="text-[0.78rem] text-[var(--ink-secondary)]">{t('supportLatestRelease')}</div>
              <div className="font-mono-tabular text-[1.45rem] font-bold text-[var(--signal-verified)]">
                {gh.latestRelease}
              </div>
            </div>
          </div>

          <div className="space-y-2">
            <div className="text-[0.8rem] text-[var(--ink-secondary)] font-medium">
              {t('supportContributors')}
            </div>
            <div className="flex flex-wrap gap-2">
              {(gh.contributors || BASELINE_GITHUB.contributors).map(person => (
                <a
                  key={person.login}
                  href={`https://github.com/${person.login}`}
                  target="_blank"
                  rel="noreferrer"
                  className="inline-flex items-center gap-2 px-2.5 py-1.5 rounded-full bg-[var(--bg-canvas)] border border-[var(--border-subtle)] hover:border-[var(--border-strong)] text-[0.82rem] text-[var(--ink-primary)] no-underline"
                >
                  <img
                    src={person.avatar}
                    width="22"
                    height="22"
                    alt=""
                    className="rounded-full"
                  />
                  <span className="font-mono-tabular">@{person.login}</span>
                </a>
              ))}
            </div>
          </div>

          <div className="flex flex-wrap gap-2.5 pt-1">
            <a
              href={`${REPO_URL}/issues/new`}
              target="_blank"
              rel="noreferrer"
              className="inline-flex items-center gap-1.5 px-3.5 py-2 rounded-lg bg-[var(--accent-cobalt)] hover:bg-[var(--accent-cobalt-hover)] text-[var(--accent-contrast)] text-[0.85rem] font-semibold no-underline"
            >
              <GitPullRequest size={15} />
              <span>{t('supportOpenIssueBtn')}</span>
            </a>
            <a
              href={`${REPO_URL}/blob/main/CONTRIBUTING.md`}
              target="_blank"
              rel="noreferrer"
              className="inline-flex items-center gap-1 px-3.5 py-2 rounded-lg border border-[var(--border-strong)] text-[var(--ink-primary)] text-[0.85rem] no-underline"
            >
              <span>{t('supportDiscussionsBtn')}</span>
              <ArrowUpRight size={14} />
            </a>
          </div>
        </section>
      </div>

      {/* SQLite-Backed Community Hardware Compatibility Matrix */}
      <section className="rounded-xl border border-[var(--border-subtle)] bg-[var(--bg-surface-1)] p-6 space-y-4">
        <div className="space-y-1">
          <h2 className="text-[1.15rem] font-semibold m-0 inline-flex items-center gap-2">
            <Cpu size={18} className="text-[var(--accent-cobalt)]" />
            <span>{t('supportMatrixTitle')}</span>
          </h2>
          <p className="type-meta text-[var(--ink-secondary)] m-0">
            {t('supportMatrixSubtitle')}
          </p>
        </div>

        <div className="overflow-x-auto">
          <table className="w-full border-collapse text-left text-[0.85rem]">
            <thead>
              <tr className="border-b border-[var(--border-strong)] text-[var(--ink-secondary)]">
                <th className="py-2.5 pr-4 font-semibold">Hardware</th>
                <th className="py-2.5 pr-4 font-semibold">GPU / Driver</th>
                <th className="py-2.5 pr-4 font-semibold">Outputs &amp; PPI</th>
                <th className="py-2.5 pr-4 font-semibold">Scales</th>
                <th className="py-2.5 pr-4 font-semibold">DDC/CI</th>
                <th className="py-2.5 font-semibold">Deepin Solid</th>
              </tr>
            </thead>
            <tbody>
              {rows.map(row => (
                <tr key={row.id} className="border-b border-[var(--border-subtle)]">
                  <td className="py-3 pr-4 font-medium text-[var(--ink-primary)]">{row.device}</td>
                  <td className="py-3 pr-4 text-[var(--ink-secondary)]">{row.gpu}</td>
                  <td className="py-3 pr-4 font-mono-tabular text-[0.81rem]">{row.displays}</td>
                  <td className="py-3 pr-4 font-mono-tabular font-semibold text-[var(--accent-cobalt)]">
                    {row.scales}
                  </td>
                  <td className="py-3 pr-4 text-[var(--ink-secondary)]">{row.ddc}</td>
                  <td className="py-3 font-mono-tabular text-[var(--signal-verified)]">{row.solid}</td>
                </tr>
              ))}
            </tbody>
          </table>
        </div>
      </section>
    </div>
  )
}
