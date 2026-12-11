import React, { useEffect, useMemo, useState } from 'react'
import { Link } from '@tanstack/react-router'
import {
  ArrowLeft,
  ArrowRight,
  ArrowUpRight,
  BookOpen,
  Check,
  Copy,
  Search,
} from 'lucide-react'
import { DOCS_META } from '../generated/content-index.js'
import { getTranslator, REPO_URL } from '../lib/i18n.js'
import { MDX_COMPONENTS_BY_LOCALE } from '../lib/mdx-registry.js'
import { setSearchOpen } from '../lib/ui-store.js'

export function WikiPage({ localeKey, slug = 'overview' }) {
  const t = getTranslator(localeKey)
  const pages = DOCS_META[localeKey] || DOCS_META.br
  const currentMeta = pages.find(p => p.slug === slug) || pages[0]
  const currentIndex = pages.findIndex(p => p.slug === currentMeta.slug)
  const prevPage = currentIndex > 0 ? pages[currentIndex - 1] : null
  const nextPage = currentIndex >= 0 && currentIndex < pages.length - 1 ? pages[currentIndex + 1] : null

  const MdxContent =
    MDX_COMPONENTS_BY_LOCALE[localeKey]?.[currentMeta.slug] ||
    MDX_COMPONENTS_BY_LOCALE.br[currentMeta.slug] ||
    MDX_COMPONENTS_BY_LOCALE.br.overview

  const [copiedMd, setCopiedMd] = useState(false)
  const [activeHeading, setActiveHeading] = useState(currentMeta.headings?.[0]?.id || '')

  const groupedModules = useMemo(() => {
    const map = new Map()
    for (const page of pages) {
      if (!map.has(page.moduleTitle)) {
        map.set(page.moduleTitle, [])
      }
      map.get(page.moduleTitle).push(page)
    }
    return Array.from(map.entries())
  }, [pages])

  useEffect(() => {
    setCopiedMd(false)
    setActiveHeading(currentMeta.headings?.[0]?.id || '')
    if (typeof IntersectionObserver === 'undefined' || !currentMeta.headings?.length) return

    const elements = currentMeta.headings
      .map(h => document.getElementById(h.id))
      .filter(Boolean)

    if (!elements.length) return
    const observer = new IntersectionObserver(
      entries => {
        const visible = entries.find(e => e.isIntersecting)
        if (visible?.target?.id) {
          setActiveHeading(visible.target.id)
        }
      },
      { rootMargin: '-80px 0px -70% 0px', threshold: 0.1 },
    )
    elements.forEach(el => observer.observe(el))
    return () => observer.disconnect()
  }, [currentMeta])

  async function handleCopyMarkdown() {
    try {
      const res = await fetch(currentMeta.rawMdPath)
      const mdText = res.ok ? await res.text() : `# ${currentMeta.title}\n\n${currentMeta.description}`
      await navigator.clipboard.writeText(mdText)
      setCopiedMd(true)
      setTimeout(() => setCopiedMd(false), 2200)
    } catch {
      setCopiedMd(false)
    }
  }

  return (
    <div className="container-shell pt-8 pb-12">
      <div className="grid gap-8 lg:grid-cols-[250px_minmax(0,1fr)] xl:grid-cols-[250px_minmax(0,1fr)_220px] items-start">
        {/* Left Sidebar — Hierarchical Wiki Modules */}
        <aside className="lg:sticky lg:top-20 rounded-xl border border-[var(--border-subtle)] bg-[var(--bg-surface-1)] p-4 space-y-4">
          <div className="flex items-center justify-between gap-2 pb-2 border-b border-[var(--border-subtle)]">
            <span className="inline-flex items-center gap-2 font-semibold text-[0.9rem]">
              <BookOpen size={16} className="text-[var(--accent-cobalt)]" />
              <span>{t('wikiTitle')}</span>
            </span>
            <button
              type="button"
              onClick={() => setSearchOpen(true)}
              aria-label={t('searchButton')}
              className="inline-flex items-center gap-1 px-2 py-1 rounded bg-[var(--bg-surface-2)] border border-[var(--border-subtle)] text-[var(--ink-secondary)] hover:text-[var(--ink-primary)] text-[0.76rem] cursor-pointer"
            >
              <Search size={12} />
              <kbd className="font-mono-tabular">⌘K</kbd>
            </button>
          </div>

          <nav aria-label={t('wikiModulesTitle')} className="space-y-4">
            {groupedModules.map(([moduleName, items]) => (
              <div key={moduleName} className="space-y-1">
                <div className="px-2 text-[0.78rem] font-semibold uppercase tracking-wider text-[var(--ink-secondary)]">
                  {moduleName}
                </div>
                <ul className="list-none m-0 p-0 space-y-0.5">
                  {items.map(item => {
                    const active = item.slug === currentMeta.slug
                    return (
                      <li key={item.slug}>
                        <Link
                          to={item.url}
                          aria-current={active ? 'page' : undefined}
                          className={`block px-2.5 py-1.5 rounded-md text-[0.88rem] no-underline transition-colors ${
                            active
                              ? 'bg-[var(--accent-soft)] text-[var(--accent-cobalt)] font-semibold'
                              : 'text-[var(--ink-secondary)] hover:text-[var(--ink-primary)] hover:bg-[var(--bg-surface-2)]'
                          }`}
                        >
                          {item.title}
                        </Link>
                      </li>
                    )
                  })}
                </ul>
              </div>
            ))}
          </nav>
        </aside>

        {/* Center — Compiled MDX Article */}
        <article className="min-w-0 rounded-xl border border-[var(--border-subtle)] bg-[var(--bg-surface-1)] p-6 sm:p-8 lg:p-10">
          <header className="flex flex-wrap items-center justify-between gap-3 pb-5 mb-6 border-b border-[var(--border-subtle)]">
            <span className="font-mono-tabular text-[0.8rem] px-2.5 py-1 rounded bg-[var(--bg-surface-2)] text-[var(--accent-cobalt)] font-semibold">
              {currentMeta.moduleTitle}
            </span>

            <div className="flex items-center gap-2 flex-wrap">
              <button
                type="button"
                onClick={handleCopyMarkdown}
                className="inline-flex items-center gap-1.5 px-2.5 py-1.5 rounded-md border border-[var(--border-subtle)] bg-[var(--bg-canvas)] hover:border-[var(--border-strong)] text-[var(--ink-secondary)] hover:text-[var(--ink-primary)] text-[0.8rem] cursor-pointer transition-colors"
              >
                {copiedMd ? <Check size={13} className="text-[var(--signal-verified)]" /> : <Copy size={13} />}
                <span>{copiedMd ? t('wikiCopiedMarkdown') : t('wikiCopyMarkdown')}</span>
              </button>

              <a
                href={`${REPO_URL}/blob/dev/${currentMeta.editPath}`}
                target="_blank"
                rel="noreferrer"
                className="inline-flex items-center gap-1 px-2.5 py-1.5 rounded-md border border-[var(--border-subtle)] bg-[var(--bg-canvas)] hover:border-[var(--border-strong)] text-[var(--ink-secondary)] hover:text-[var(--ink-primary)] text-[0.8rem] no-underline transition-colors"
              >
                <span>{t('wikiEditGithub')}</span>
                <ArrowUpRight size={13} />
              </a>
            </div>
          </header>

          <div className="wiki-prose">
            <MdxContent />
          </div>

          {/* Prev / Next Footer Pagination */}
          <footer className="mt-10 pt-6 border-t border-[var(--border-subtle)] grid gap-3 sm:grid-cols-2">
            {prevPage ? (
              <Link
                to={prevPage.url}
                className="flex flex-col gap-1 p-3.5 rounded-lg border border-[var(--border-subtle)] bg-[var(--bg-canvas)] hover:border-[var(--border-strong)] no-underline transition-colors"
              >
                <span className="inline-flex items-center gap-1 text-[0.78rem] text-[var(--ink-secondary)]">
                  <ArrowLeft size={13} />
                  {t('wikiPrev')}
                </span>
                <span className="font-semibold text-[0.92rem] text-[var(--ink-primary)]">
                  {prevPage.title}
                </span>
              </Link>
            ) : (
              <div />
            )}

            {nextPage ? (
              <Link
                to={nextPage.url}
                className="flex flex-col items-end text-right gap-1 p-3.5 rounded-lg border border-[var(--border-subtle)] bg-[var(--bg-canvas)] hover:border-[var(--border-strong)] no-underline transition-colors"
              >
                <span className="inline-flex items-center gap-1 text-[0.78rem] text-[var(--ink-secondary)]">
                  {t('wikiNext')}
                  <ArrowRight size={13} />
                </span>
                <span className="font-semibold text-[0.92rem] text-[var(--ink-primary)]">
                  {nextPage.title}
                </span>
              </Link>
            ) : (
              <div />
            )}
          </footer>
        </article>

        {/* Right Column — Scrollspy Table of Contents */}
        {currentMeta.headings?.length > 0 && (
          <aside className="hidden xl:block sticky top-20 space-y-2.5">
            <div className="text-[0.8rem] font-semibold uppercase tracking-wider text-[var(--ink-secondary)]">
              {t('wikiOnThisPage')}
            </div>
            <ul className="list-none m-0 p-0 space-y-1.5 border-l border-[var(--border-subtle)] pl-3">
              {currentMeta.headings.map(h => {
                const active = activeHeading === h.id
                return (
                  <li key={h.id} className={h.level === 3 ? 'pl-2.5' : ''}>
                    <a
                      href={`#${h.id}`}
                      className={`block text-[0.83rem] leading-snug no-underline transition-colors ${
                        active
                          ? 'text-[var(--accent-cobalt)] font-semibold'
                          : 'text-[var(--ink-secondary)] hover:text-[var(--ink-primary)]'
                      }`}
                    >
                      {h.text}
                    </a>
                  </li>
                )
              })}
            </ul>
          </aside>
        )}
      </div>
    </div>
  )
}
