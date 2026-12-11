import React, { useEffect, useRef, useState } from 'react'
import { Link, useRouterState } from '@tanstack/react-router'
import { Check, ChevronDown, Moon, Search, Sun } from 'lucide-react'
import { MarkGithubIcon } from '@primer/octicons-react'
import {
  getTranslator,
  LOCALE_ORDER,
  LOCALES,
  localizePath,
  REPO_URL,
  resolveLocaleFromPath,
} from '../lib/i18n.js'
import { setSearchOpen, toggleTheme, useUiStore } from '../lib/ui-store.js'

export function BrandLink({ localeKey }) {
  return (
    <Link
      to={localizePath('/', localeKey)}
      className="inline-flex items-center gap-2.5 text-[var(--ink-primary)] no-underline font-semibold tracking-tight"
    >
      <img src="/media/dscale.svg" width="30" height="30" alt="" className="shrink-0" />
      <span className="text-[1.05rem]">DScale</span>
    </Link>
  )
}

export function Masthead() {
  const pathname = useRouterState({ select: s => s.location.pathname })
  const { localeKey, locale, subPath } = resolveLocaleFromPath(pathname)
  const t = getTranslator(localeKey)
  const theme = useUiStore(s => s.theme)
  const [regionOpen, setRegionOpen] = useState(false)
  const dropdownRef = useRef(null)

  useEffect(() => {
    setRegionOpen(false)
  }, [pathname])

  useEffect(() => {
    function onKeyDown(event) {
      if ((event.metaKey || event.ctrlKey) && event.key.toLowerCase() === 'k') {
        event.preventDefault()
        setSearchOpen(true)
      } else if (event.key === 'Escape') {
        setRegionOpen(false)
      }
    }
    function onPointerDown(event) {
      if (dropdownRef.current && !dropdownRef.current.contains(event.target)) {
        setRegionOpen(false)
      }
    }
    window.addEventListener('keydown', onKeyDown)
    window.addEventListener('pointerdown', onPointerDown)
    return () => {
      window.removeEventListener('keydown', onKeyDown)
      window.removeEventListener('pointerdown', onPointerDown)
    }
  }, [])

  const isProduct = subPath === '/'
  const isWiki = subPath === '/docs' || subPath.startsWith('/docs/')
  const isSupport = subPath === '/support' || subPath.startsWith('/support/')

  const navItems = [
    { id: 'product', label: t('navProduct'), to: localizePath('/', localeKey), active: isProduct },
    { id: 'wiki', label: t('navWiki'), to: localizePath('/docs', localeKey), active: isWiki },
    { id: 'support', label: t('navSupport'), to: localizePath('/support', localeKey), active: isSupport },
  ]

  return (
    <header
      className="sticky top-0 z-40 backdrop-blur-md"
      style={{ backgroundColor: 'var(--masthead-bg)' }}
    >
      <a className="skip-link" href="#main-content">
        {t('skip')}
      </a>

      <nav
        aria-label={t('navigation')}
        className="container-shell flex flex-wrap items-center justify-between gap-x-4 gap-y-2 py-2.5"
      >
        <div className="flex items-center gap-6">
          <BrandLink localeKey={localeKey} />

          <ul className="hidden md:flex items-center gap-1 list-none m-0 p-0">
            {navItems.map(item => (
              <li key={item.id}>
                <Link
                  to={item.to}
                  aria-current={item.active ? 'page' : undefined}
                  className={`inline-flex items-center px-3 py-1.5 rounded-md text-[0.9rem] font-medium no-underline transition-colors ${
                    item.active
                      ? 'bg-[var(--bg-surface-2)] text-[var(--ink-primary)]'
                      : 'text-[var(--ink-secondary)] hover:text-[var(--ink-primary)] hover:bg-[var(--bg-surface-1)]'
                  }`}
                >
                  {item.label}
                </Link>
              </li>
            ))}
          </ul>
        </div>

        <div className="flex items-center gap-2">
          {/* Global Instant Search Trigger (⌘K) */}
          <button
            type="button"
            onClick={() => setSearchOpen(true)}
            aria-label={`${t('searchButton')} (Ctrl+K)`}
            className="inline-flex items-center gap-2 px-2.5 py-1.5 rounded-md border border-[var(--border-subtle)] bg-[var(--bg-surface-1)] hover:border-[var(--border-strong)] text-[var(--ink-secondary)] hover:text-[var(--ink-primary)] text-[0.85rem] cursor-pointer transition-colors"
          >
            <Search size={15} strokeWidth={1.9} aria-hidden="true" />
            <span className="hidden sm:inline">{t('searchButton')}</span>
            <kbd className="hidden sm:inline-block px-1.5 py-0.5 text-[0.75rem] rounded bg-[var(--bg-surface-2)] border border-[var(--border-subtle)] text-[var(--ink-secondary)]">
              ⌘K
            </kbd>
          </button>

          {/* Theme Switcher: Calibration Dark / Daylight Studio */}
          <button
            type="button"
            onClick={toggleTheme}
            aria-label={theme === 'dark' ? t('themeToggleLight') : t('themeToggleDark')}
            title={theme === 'dark' ? t('themeToggleLight') : t('themeToggleDark')}
            className="inline-flex items-center justify-center w-8 h-8 rounded-md border border-[var(--border-subtle)] bg-[var(--bg-surface-1)] hover:border-[var(--border-strong)] text-[var(--ink-secondary)] hover:text-[var(--ink-primary)] cursor-pointer transition-colors"
          >
            {theme === 'dark' ? (
              <Sun size={16} strokeWidth={1.85} aria-hidden="true" />
            ) : (
              <Moon size={16} strokeWidth={1.85} aria-hidden="true" />
            )}
          </button>

          {/* Region & Language Switcher — strictly paired Flag + 2-letter Country Code (BR / US / CN) */}
          <div className="relative" ref={dropdownRef}>
            <button
              type="button"
              onClick={() => setRegionOpen(open => !open)}
              aria-expanded={regionOpen}
              aria-haspopup="menu"
              aria-label={`${t('language')}: ${locale.regionCode} (${locale.nativeName})`}
              className="inline-flex items-center gap-1.5 px-2.5 py-1.5 rounded-md border border-[var(--border-subtle)] bg-[var(--bg-surface-1)] hover:border-[var(--border-strong)] text-[var(--ink-primary)] text-[0.83rem] font-medium cursor-pointer transition-colors"
            >
              <img
                src={locale.flagSrc}
                width="18"
                height="13"
                alt=""
                className="rounded-[2px] shrink-0"
              />
              <span className="font-mono-tabular font-semibold tracking-wide">
                {locale.regionCode}
              </span>
              <ChevronDown size={13} aria-hidden="true" className="text-[var(--ink-secondary)]" />
            </button>

            {regionOpen && (
              <ul
                role="menu"
                aria-label={t('language')}
                className="absolute right-0 mt-1.5 w-44 list-none m-0 p-1 rounded-lg border border-[var(--border-strong)] bg-[var(--bg-elevated)] z-50"
              >
                {LOCALE_ORDER.map(key => {
                  const opt = LOCALES[key]
                  const active = key === localeKey
                  return (
                    <li key={key} role="none">
                      <Link
                        role="menuitem"
                        to={localizePath(subPath, key)}
                        hrefLang={opt.bcp47}
                        lang={opt.bcp47}
                        onClick={() => setRegionOpen(false)}
                        className={`flex items-center justify-between gap-2 px-2.5 py-2 rounded-md text-[0.86rem] no-underline transition-colors ${
                          active
                            ? 'bg-[var(--bg-surface-2)] text-[var(--ink-primary)] font-semibold'
                            : 'text-[var(--ink-secondary)] hover:bg-[var(--bg-surface-1)] hover:text-[var(--ink-primary)]'
                        }`}
                      >
                        <span className="inline-flex items-center gap-2">
                          <img
                            src={opt.flagSrc}
                            width="18"
                            height="13"
                            alt=""
                            className="rounded-[2px] shrink-0"
                          />
                          <span className="font-mono-tabular font-semibold text-[var(--ink-primary)]">
                            {opt.regionCode}
                          </span>
                          <span>{opt.nativeName}</span>
                        </span>
                        {active && <Check size={14} className="text-[var(--accent-cobalt)]" />}
                      </Link>
                    </li>
                  )
                })}
              </ul>
            )}
          </div>

          {/* GitHub Repository Link */}
          <a
            href={REPO_URL}
            target="_blank"
            rel="noreferrer"
            aria-label="GitHub — vnschneider/dscale"
            className="inline-flex items-center gap-1.5 px-2.5 py-1.5 rounded-md border border-[var(--border-subtle)] bg-[var(--bg-surface-1)] hover:border-[var(--border-strong)] text-[var(--ink-primary)] text-[0.85rem] font-medium no-underline transition-colors"
          >
            <MarkGithubIcon size={16} />
            <span className="hidden lg:inline">GitHub</span>
          </a>
        </div>

        {/* Compact Mobile Navigation Row (< 768px) */}
        <ul className="flex md:hidden w-full items-center gap-1 pt-1 border-t border-[var(--border-subtle)] list-none m-0 p-0">
          {navItems.map(item => (
            <li key={item.id} className="flex-1">
              <Link
                to={item.to}
                aria-current={item.active ? 'page' : undefined}
                className={`flex justify-center items-center py-1.5 rounded-md text-[0.84rem] font-medium no-underline ${
                  item.active
                    ? 'bg-[var(--bg-surface-2)] text-[var(--ink-primary)]'
                    : 'text-[var(--ink-secondary)]'
                }`}
              >
                {item.label}
              </Link>
            </li>
          ))}
        </ul>
      </nav>
    </header>
  )
}
