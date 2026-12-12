import React, { useEffect, useMemo, useState } from 'react'
import { Link } from '@tanstack/react-router'
import { ArrowLeft, ArrowRight, ArrowUpRight, Check, Copy } from 'lucide-react'
import { DOCS_META } from '../generated/content-index.js'
import { getTranslator, REPO_URL } from '../lib/i18n.js'
import { MDX_COMPONENTS_BY_LOCALE } from '../lib/mdx-registry.js'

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
      setTimeout(() => setCopiedMd(false), 2000)
    } catch {
      setCopiedMd(false)
    }
  }

  return (
    <div className="container-shell pt-10 pb-16">
      {/* Open 3-Column Documentation Layout (Mintlify / Linear Docs — Zero Nested Card Boxes) */}
      <div className="grid gap-10 lg:grid-cols-[220px_minmax(0,1fr)] xl:grid-cols-[220px_minmax(0,1fr)_200px] items-start">
        {/* Left Navigation Rail */}
        <aside className="lg:sticky lg:top-20 lg:pr-4">
          <nav aria-label={t('wikiModulesTitle')} className="flex flex-col gap-6">
            {groupedModules.map(([moduleName, items]) => (
              <div key={moduleName} className="flex flex-col gap-1.5">
                <span className="text-[0.78rem] font-medium text-[var(--ink-primary)]">
                  {moduleName}
                </span>
                <ul className="list-none m-0 p-0 border-l border-[var(--border-subtle)] flex flex-col">
                  {items.map(item => {
                    const active = item.slug === currentMeta.slug
                    return (
                      <li key={item.slug}>
                        <Link
                          to={item.url}
                          aria-current={active ? 'page' : undefined}
                          className={`block pl-3.5 py-1.5 -ml-px border-l text-[0.86rem] no-underline transition-colors ${
                            active
                              ? 'border-[var(--ink-primary)] text-[var(--ink-primary)] font-medium'
                              : 'border-transparent text-[var(--ink-muted)] hover:text-[var(--ink-primary)]'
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

        {/* Center Open Prose Column */}
        <article className="min-w-0">
          <header className="flex flex-wrap items-center justify-between gap-3 pb-4 mb-6">
            <span className="text-[0.81rem] text-[var(--ink-muted)]">
              {currentMeta.moduleTitle}
            </span>

            <div className="flex items-center gap-3 text-[0.8rem]">
              <button
                type="button"
                onClick={handleCopyMarkdown}
                className="inline-flex items-center gap-1.5 px-2.5 py-1 rounded-md bg-[var(--bg-surface-1)] hover:bg-[var(--bg-surface-2)] text-[var(--ink-secondary)] hover:text-[var(--ink-primary)] border border-[var(--border-subtle)] cursor-pointer transition-colors"
              >
                {copiedMd ? <Check size={13} strokeWidth={1.7} /> : <Copy size={13} strokeWidth={1.6} />}
                <span>{copiedMd ? t('wikiCopiedMarkdown') : t('wikiCopyMarkdown')}</span>
              </button>

              <a
                href={`${REPO_URL}/blob/dev/${currentMeta.editPath}`}
                target="_blank"
                rel="noreferrer"
                className="inline-flex items-center gap-1 text-[var(--ink-muted)] hover:text-[var(--ink-primary)] no-underline transition-colors"
              >
                <span>{t('wikiEditGithub')}</span>
                <ArrowUpRight size={13} strokeWidth={1.6} />
              </a>
            </div>
          </header>

          <div className="wiki-prose">
            <MdxContent />
          </div>

          <footer className="mt-14 pt-8 border-t border-[var(--border-subtle)] max-w-[68ch] flex items-center justify-between gap-4">
            {prevPage ? (
              <Link
                to={prevPage.url}
                className="flex flex-col gap-1 no-underline group"
              >
                <span className="inline-flex items-center gap-1 text-[0.78rem] text-[var(--ink-muted)]">
                  <ArrowLeft size={13} />
                  {t('wikiPrev')}
                </span>
                <span className="text-[0.92rem] font-medium text-[var(--ink-secondary)] group-hover:text-[var(--ink-primary)] transition-colors">
                  {prevPage.title}
                </span>
              </Link>
            ) : (
              <div />
            )}

            {nextPage ? (
              <Link
                to={nextPage.url}
                className="flex flex-col items-end text-right gap-1 no-underline group"
              >
                <span className="inline-flex items-center gap-1 text-[0.78rem] text-[var(--ink-muted)]">
                  {t('wikiNext')}
                  <ArrowRight size={13} />
                </span>
                <span className="text-[0.92rem] font-medium text-[var(--ink-secondary)] group-hover:text-[var(--ink-primary)] transition-colors">
                  {nextPage.title}
                </span>
              </Link>
            ) : (
              <div />
            )}
          </footer>
        </article>

        {/* Right Scrollspy TOC */}
        {currentMeta.headings?.length > 0 && (
          <aside className="hidden xl:block sticky top-20 flex flex-col gap-2.5">
            <span className="text-[0.78rem] font-medium text-[var(--ink-primary)]">
              {t('wikiOnThisPage')}
            </span>
            <ul className="list-none m-0 p-0 flex flex-col gap-2">
              {currentMeta.headings.map(h => {
                const active = activeHeading === h.id
                return (
                  <li key={h.id} className={h.level === 3 ? 'pl-2.5' : ''}>
                    <a
                      href={`#${h.id}`}
                      className={`block text-[0.81rem] leading-snug no-underline transition-colors ${
                        active
                          ? 'text-[var(--ink-primary)] font-medium'
                          : 'text-[var(--ink-muted)] hover:text-[var(--ink-secondary)]'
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
