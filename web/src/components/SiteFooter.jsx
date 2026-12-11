import React from 'react'
import { Link, useRouterState } from '@tanstack/react-router'
import { MarkGithubIcon } from '@primer/octicons-react'
import { BrandLink } from './Masthead.jsx'
import {
  getTranslator,
  localizePath,
  RELEASE_URL,
  RELEASE_VERSION,
  REPO_URL,
  resolveLocaleFromPath,
} from '../lib/i18n.js'

export function SiteFooter() {
  const pathname = useRouterState({ select: s => s.location.pathname })
  const { localeKey } = resolveLocaleFromPath(pathname)
  const t = getTranslator(localeKey)

  return (
    <footer className="mt-20 bg-[var(--bg-surface-1)]">
      <div className="container-shell py-12 grid gap-8 md:grid-cols-[1.5fr_1fr_1fr]">
        <div className="space-y-3">
          <BrandLink localeKey={localeKey} />
          <p className="type-meta text-[var(--ink-secondary)] max-w-[44ch] m-0">
            {t('independent')}
          </p>
          <p className="type-meta text-[var(--ink-secondary)] m-0">
            {t('creator')}{' '}
            <a
              href="https://github.com/vnschneider"
              target="_blank"
              rel="noreferrer"
              className="text-[var(--ink-primary)] underline underline-offset-4 hover:text-[var(--accent-cobalt)]"
            >
              Vinicius Schneider
            </a>
          </p>
        </div>

        <div className="space-y-2.5">
          <h3 className="type-meta font-semibold text-[var(--ink-primary)] m-0">
            {t('project')}
          </h3>
          <ul className="list-none m-0 p-0 space-y-2 type-meta">
            <li>
              <Link
                to={localizePath('/', localeKey)}
                className="text-[var(--ink-secondary)] hover:text-[var(--ink-primary)] no-underline"
              >
                {t('navProduct')}
              </Link>
            </li>
            <li>
              <Link
                to={localizePath('/docs', localeKey)}
                className="text-[var(--ink-secondary)] hover:text-[var(--ink-primary)] no-underline"
              >
                {t('navWiki')}
              </Link>
            </li>
            <li>
              <Link
                to={localizePath('/support', localeKey)}
                className="text-[var(--ink-secondary)] hover:text-[var(--ink-primary)] no-underline"
              >
                {t('navSupport')}
              </Link>
            </li>
            <li>
              <a
                href="/llms.txt"
                className="text-[var(--ink-secondary)] hover:text-[var(--ink-primary)] no-underline font-mono-tabular"
              >
                /llms.txt
              </a>
            </li>
          </ul>
        </div>

        <div className="space-y-2.5">
          <h3 className="type-meta font-semibold text-[var(--ink-primary)] m-0">
            {t('openSource')}
          </h3>
          <ul className="list-none m-0 p-0 space-y-2 type-meta">
            <li>
              <a
                href={REPO_URL}
                target="_blank"
                rel="noreferrer"
                className="inline-flex items-center gap-1.5 text-[var(--ink-secondary)] hover:text-[var(--ink-primary)] no-underline"
              >
                <MarkGithubIcon size={15} />
                <span>vnschneider/dscale</span>
              </a>
            </li>
            <li>
              <a
                href={RELEASE_URL}
                target="_blank"
                rel="noreferrer"
                className="text-[var(--ink-secondary)] hover:text-[var(--ink-primary)] no-underline font-mono-tabular"
              >
                Release v{RELEASE_VERSION}
              </a>
            </li>
            <li>
              <a
                href={`${REPO_URL}/blob/main/LICENSE`}
                target="_blank"
                rel="noreferrer"
                className="text-[var(--ink-secondary)] hover:text-[var(--ink-primary)] no-underline font-mono-tabular"
              >
                GPL-3.0-or-later
              </a>
            </li>
          </ul>
        </div>
      </div>
    </footer>
  )
}
