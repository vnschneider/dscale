import React, { useState } from 'react'
import { useQuery } from '@tanstack/react-query'
import { ArrowUpRight, Check, Copy } from 'lucide-react'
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
    <div className="container-shell pt-12 pb-16 flex flex-col gap-16">
      <header className="flex flex-col gap-3 max-w-2xl">
        <h1 className="type-h2 m-0 text-[var(--ink-primary)]">{t('supportTitle')}</h1>
        <p className="type-lead m-0">{t('supportSubtitle')}</p>
      </header>

      <div className="grid gap-12 lg:grid-cols-12 items-start">
        {/* Terminal Diagnostics & Instant Recovery */}
        <section className="lg:col-span-7 flex flex-col gap-5">
          <div className="flex flex-col gap-1.5">
            <h2 className="text-[1.15rem] font-medium m-0 text-[var(--ink-primary)]">
              {t('supportDoctorTitle')}
            </h2>
            <p className="type-meta text-[var(--ink-secondary)] m-0 max-w-[56ch]">
              {t('supportDoctorBody')}
            </p>
          </div>

          <div className="flex flex-col gap-3">
            {[
              { id: 'diag', label: 'JSON diagnóstico sanitizado', cmd: 'dscale --diagnose' },
              { id: 'reset', label: 'Restaurar 100% nativo via TTY/Terminal', cmd: 'DISPLAY=:0 dscale --reset' },
            ].map(item => (
              <div
                key={item.id}
                className="flex items-center justify-between gap-3 rounded-xl bg-[var(--bg-surface-1)] border border-[var(--border-subtle)] px-4 py-3"
              >
                <div className="min-w-0 flex items-center gap-3">
                  <span className="text-[var(--ink-muted)] font-mono text-[0.82rem] select-none">$</span>
                  <code className="overflow-x-auto whitespace-nowrap text-[0.86rem] text-[var(--ink-primary)]">
                    {item.cmd}
                  </code>
                </div>
                <button
                  type="button"
                  onClick={() => copyText(item.id, item.cmd)}
                  className="shrink-0 inline-flex items-center gap-1.5 px-2.5 py-1 rounded-md bg-[var(--bg-surface-2)] text-[var(--ink-secondary)] hover:text-[var(--ink-primary)] text-[0.78rem] border-0 cursor-pointer transition-colors"
                >
                  {copiedCmd === item.id ? <Check size={13} strokeWidth={1.7} /> : <Copy size={13} strokeWidth={1.6} />}
                  <span>{copiedCmd === item.id ? t('copied') : t('copy')}</span>
                </button>
              </div>
            ))}
          </div>
        </section>

        {/* Quiet Repository Status */}
        <section className="lg:col-span-5 flex flex-col gap-5">
          <h2 className="text-[1.15rem] font-medium m-0 text-[var(--ink-primary)]">
            {t('supportGithubTitle')}
          </h2>

          <div className="grid grid-cols-2 gap-6 py-2">
            <div className="flex flex-col gap-1">
              <span className="tabular-nums text-[1.75rem] leading-none font-medium text-[var(--ink-primary)]">
                {gh.openIssues}
              </span>
              <span className="text-[0.82rem] text-[var(--ink-muted)]">{t('supportOpenIssues')}</span>
            </div>
            <div className="flex flex-col gap-1">
              <span className="tabular-nums text-[1.75rem] leading-none font-medium text-[var(--ink-primary)]">
                {gh.latestRelease}
              </span>
              <span className="text-[0.82rem] text-[var(--ink-muted)]">{t('supportLatestRelease')}</span>
            </div>
          </div>

          <div className="flex flex-wrap gap-2">
            {(gh.contributors || BASELINE_GITHUB.contributors).map(person => (
              <a
                key={person.login}
                href={`https://github.com/${person.login}`}
                target="_blank"
                rel="noreferrer"
                className="inline-flex items-center gap-2 pr-3 pl-1.5 py-1 rounded-full bg-[var(--bg-surface-1)] border border-[var(--border-subtle)] hover:border-[var(--border-strong)] text-[0.82rem] text-[var(--ink-secondary)] hover:text-[var(--ink-primary)] no-underline transition-colors"
              >
                <img src={person.avatar} width="20" height="20" alt="" className="rounded-full" />
                <span>@{person.login}</span>
              </a>
            ))}
          </div>

          <div className="flex flex-wrap items-center gap-3 pt-1">
            <a
              href={`${REPO_URL}/issues/new`}
              target="_blank"
              rel="noreferrer"
              className="btn-primary-pill !h-9 !px-4 !text-[0.84rem]"
            >
              <span>{t('supportOpenIssueBtn')}</span>
            </a>
            <a
              href={`${REPO_URL}/blob/main/CONTRIBUTING.md`}
              target="_blank"
              rel="noreferrer"
              className="inline-flex items-center gap-1 text-[0.84rem] text-[var(--ink-secondary)] hover:text-[var(--ink-primary)] no-underline"
            >
              <span>{t('supportDiscussionsBtn')}</span>
              <ArrowUpRight size={14} strokeWidth={1.6} />
            </a>
          </div>
        </section>
      </div>

      {/* Open SQLite Hardware Compatibility Table */}
      <section className="flex flex-col gap-4 pt-4">
        <div className="flex flex-col gap-1">
          <h2 className="text-[1.15rem] font-medium m-0 text-[var(--ink-primary)]">
            {t('supportMatrixTitle')}
          </h2>
          <p className="type-meta text-[var(--ink-muted)] m-0">
            {t('supportMatrixSubtitle')}
          </p>
        </div>

        <div className="overflow-x-auto">
          <table className="w-full border-collapse text-left text-[0.86rem]">
            <thead>
              <tr className="border-b border-[var(--border-strong)] text-[var(--ink-muted)]">
                <th className="py-3 pr-4 font-medium">Hardware</th>
                <th className="py-3 pr-4 font-medium">GPU / Driver</th>
                <th className="py-3 pr-4 font-medium">Outputs</th>
                <th className="py-3 pr-4 font-medium">Scales</th>
                <th className="py-3 pr-4 font-medium">DDC/CI</th>
                <th className="py-3 font-medium">Solid</th>
              </tr>
            </thead>
            <tbody>
              {rows.map(row => (
                <tr key={row.id} className="border-b border-[var(--border-subtle)]">
                  <td className="py-3.5 pr-4 font-medium text-[var(--ink-primary)]">{row.device}</td>
                  <td className="py-3.5 pr-4 text-[var(--ink-secondary)]">{row.gpu}</td>
                  <td className="py-3.5 pr-4 tabular-nums text-[var(--ink-secondary)]">{row.displays}</td>
                  <td className="py-3.5 pr-4 tabular-nums font-medium text-[var(--ink-primary)]">{row.scales}</td>
                  <td className="py-3.5 pr-4 text-[var(--ink-secondary)]">{row.ddc}</td>
                  <td className="py-3.5 text-[var(--signal-verified)]">{row.solid}</td>
                </tr>
              ))}
            </tbody>
          </table>
        </div>
      </section>
    </div>
  )
}
