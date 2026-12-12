import React, { useState } from 'react'
import { useQuery } from '@tanstack/react-query'
import { Plus } from 'lucide-react'
import { RELEASE_VERSION, REPO_URL } from '../lib/i18n.js'

const FALLBACK_SUMMARY = {
  stars: 0,
  forks: 0,
  openIssues: 0,
  latestRelease: `v${RELEASE_VERSION}`,
  license: 'GPL-3.0',
  contributors: [
    {
      id: 1,
      login: 'vnschneider',
      contributions: 1,
      profileUrl: 'https://github.com/vnschneider',
      avatar: 'https://github.com/vnschneider.png?size=96',
    },
  ],
}

export function getSsrInitial(key) {
  if (typeof window !== 'undefined' && window.__DSCALE_SSR__ && window.__DSCALE_SSR__[key]) {
    return window.__DSCALE_SSR__[key]
  }
  return undefined
}

export function AvatarCircle({ src, name, size = 44, className = '' }) {
  const [failed, setFailed] = useState(false)
  const initials = String(name || '?')
    .replace(/^@/, '')
    .slice(0, 2)
    .toUpperCase()

  if (!src || failed) {
    return (
      <span
        style={{ width: size, height: size }}
        className={`inline-flex items-center justify-center rounded-full bg-[var(--bg-surface-2)] text-[var(--ink-primary)] text-[0.76rem] font-medium select-none shrink-0 ${className}`}
      >
        {initials}
      </span>
    )
  }

  return (
    <img
      src={src}
      width={size}
      height={size}
      loading="lazy"
      alt={name}
      onError={() => setFailed(true)}
      style={{ width: size, height: size }}
      className={`rounded-full object-cover bg-[var(--bg-surface-2)] shrink-0 ${className}`}
    />
  )
}

export function useGithubSummary(ssrSummary) {
  const initial = ssrSummary || getSsrInitial('githubSummary') || FALLBACK_SUMMARY
  return useQuery({
    queryKey: ['github-summary'],
    queryFn: async () => {
      const res = await fetch('/api/github/summary')
      if (!res.ok) throw new Error('github-summary-failed')
      return res.json()
    },
    initialData: initial,
    staleTime: 120_000,
    retry: false,
  })
}

export function ContributorAvatarCluster({ t, ssrSummary }) {
  const { data } = useGithubSummary(ssrSummary)
  const summary = data || FALLBACK_SUMMARY
  const contributors = summary.contributors?.length
    ? summary.contributors
    : FALLBACK_SUMMARY.contributors

  return (
    <div className="rounded-[20px] bg-[var(--bg-surface-1)] border border-[var(--border-subtle)] p-6 sm:p-8 flex flex-col gap-6">
      <div className="flex items-center justify-between gap-3 flex-wrap">
        <span className="text-[0.8rem] text-[var(--ink-muted)]">
          {t('ossContributorsLabel')}
        </span>
        <span className="tabular-nums text-[0.78rem] px-2.5 py-0.5 rounded-full bg-[var(--bg-surface-2)] text-[var(--ink-secondary)]">
          {summary.license || 'GPL-3.0'} · {summary.latestRelease || `v${RELEASE_VERSION}`}
        </span>
      </div>

      {/* Overlapping Circular Contributor Avatars + Invite Slot */}
      <div className="flex items-center flex-wrap gap-y-3">
        <div className="flex items-center -space-x-2.5">
          {contributors.map(person => (
            <a
              key={person.login}
              href={person.profileUrl || `https://github.com/${person.login}`}
              target="_blank"
              rel="noreferrer"
              title={`@${person.login} (${person.contributions} ${t('ossCommits')})`}
              className="relative inline-block rounded-full ring-[3px] ring-[var(--bg-surface-1)] transition-transform duration-150 hover:-translate-y-1 hover:z-20 focus:z-20"
            >
              <AvatarCircle
                src={person.avatar}
                name={person.login}
                size={46}
              />
            </a>
          ))}

          {/* "+ You?" Invitation Circle */}
          <a
            href={`${REPO_URL}/blob/main/CONTRIBUTING.md`}
            target="_blank"
            rel="noreferrer"
            title={t('ossContributeCta')}
            className="relative inline-flex items-center justify-center w-[46px] h-[46px] rounded-full bg-[var(--bg-canvas)] border border-dashed border-[var(--border-strong)] ring-[3px] ring-[var(--bg-surface-1)] text-[var(--ink-secondary)] hover:text-[var(--ink-primary)] hover:border-[var(--ink-primary)] transition-colors no-underline"
          >
            <Plus size={16} strokeWidth={1.7} />
          </a>
        </div>
      </div>

      {/* Named Contributor Chips */}
      <div className="flex flex-wrap gap-2 pt-1">
        {contributors.slice(0, 10).map(person => (
          <a
            key={person.login}
            href={person.profileUrl || `https://github.com/${person.login}`}
            target="_blank"
            rel="noreferrer"
            className="inline-flex items-center gap-2 px-2.5 py-1 rounded-full bg-[var(--bg-canvas)] border border-[var(--border-subtle)] hover:border-[var(--border-strong)] text-[0.8rem] text-[var(--ink-secondary)] hover:text-[var(--ink-primary)] no-underline transition-colors"
          >
            <span className="font-medium text-[var(--ink-primary)]">@{person.login}</span>
            {person.contributions > 0 && (
              <span className="tabular-nums text-[0.74rem] text-[var(--ink-muted)]">
                {person.contributions} {t('ossCommits')}
              </span>
            )}
          </a>
        ))}
        <a
          href={`${REPO_URL}/blob/main/CONTRIBUTING.md`}
          target="_blank"
          rel="noreferrer"
          className="inline-flex items-center gap-1 px-2.5 py-1 rounded-full bg-transparent border border-dashed border-[var(--border-subtle)] hover:border-[var(--border-strong)] text-[0.8rem] text-[var(--ink-muted)] hover:text-[var(--ink-primary)] no-underline transition-colors"
        >
          <span>+ {t('ossYou')}</span>
        </a>
      </div>
    </div>
  )
}
