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
    <footer className="mt-24 pt-14 pb-16 bg-[var(--bg-canvas)]">
      <div className="container-shell grid gap-10 md:grid-cols-[1.6fr_1fr_1fr]">
        <div className="flex flex-col gap-3">
          <BrandLink localeKey={localeKey} />
          <p className="type-meta text-[var(--ink-muted)] max-w-[44ch] m-0">
            {t('independent')}
          </p>
          <p className="type-meta text-[var(--ink-muted)] m-0">
            {t('creator')}{' '}
            <a
              href="https://github.com/vnschneider"
              target="_blank"
              rel="noreferrer"
              className="text-[var(--ink-secondary)] hover:text-[var(--ink-primary)] no-underline"
            >
              Vinicius Schneider
            </a>
          </p>
        </div>

        <div className="flex flex-col gap-3">
          <span className="text-[0.82rem] font-medium text-[var(--ink-primary)]">
            {t('project')}
          </span>
          <ul className="list-none m-0 p-0 flex flex-col gap-2 text-[0.85rem]">
            <li>
              <Link
                to={localizePath('/', localeKey)}
                className="text-[var(--ink-muted)] hover:text-[var(--ink-primary)] no-underline"
              >
                {t('navProduct')}
              </Link>
            </li>
            <li>
              <Link
                to={localizePath('/docs', localeKey)}
                className="text-[var(--ink-muted)] hover:text-[var(--ink-primary)] no-underline"
              >
                {t('navWiki')}
              </Link>
            </li>
            <li>
              <Link
                to={localizePath('/support', localeKey)}
                className="text-[var(--ink-muted)] hover:text-[var(--ink-primary)] no-underline"
              >
                {t('navSupport')}
              </Link>
            </li>
            <li>
              <a
                href="/llms.txt"
                className="text-[var(--ink-muted)] hover:text-[var(--ink-primary)] no-underline"
              >
                llms.txt
              </a>
            </li>
          </ul>
        </div>

        <div className="flex flex-col gap-3">
          <span className="text-[0.82rem] font-medium text-[var(--ink-primary)]">
            {t('openSource')}
          </span>
          <ul className="list-none m-0 p-0 flex flex-col gap-2 text-[0.85rem]">
            <li>
              <a
                href={REPO_URL}
                target="_blank"
                rel="noreferrer"
                className="inline-flex items-center gap-1.5 text-[var(--ink-muted)] hover:text-[var(--ink-primary)] no-underline"
              >
                <MarkGithubIcon size={14} />
                <span>vnschneider/dscale</span>
              </a>
            </li>
            <li>
              <a
                href={RELEASE_URL}
                target="_blank"
                rel="noreferrer"
                className="text-[var(--ink-muted)] hover:text-[var(--ink-primary)] no-underline tabular-nums"
              >
                Release v{RELEASE_VERSION}
              </a>
            </li>
            <li>
              <a
                href={`${REPO_URL}/blob/main/LICENSE`}
                target="_blank"
                rel="noreferrer"
                className="text-[var(--ink-muted)] hover:text-[var(--ink-primary)] no-underline"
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
