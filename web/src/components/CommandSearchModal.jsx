import React, { useEffect, useMemo, useRef, useState } from 'react'
import { useNavigate, useRouterState } from '@tanstack/react-router'
import { ArrowRight, BookOpen, Search, Terminal, Wrench, X } from 'lucide-react'
import { getTranslator, resolveLocaleFromPath } from '../lib/i18n.js'
import { setSearchOpen, useUiStore } from '../lib/ui-store.js'
import { DOCS_META } from '../generated/content-index.js'

let cachedSearchEntries = null

function normalizeForSearch(text = '') {
  return text
    .toLowerCase()
    .normalize('NFD')
    .replace(/[\u0300-\u036f]/g, '')
}

export function CommandSearchModal() {
  const open = useUiStore(s => s.searchOpen)
  const pathname = useRouterState({ select: s => s.location.pathname })
  const { localeKey } = resolveLocaleFromPath(pathname)
  const t = getTranslator(localeKey)
  const navigate = useNavigate()
  const [query, setQuery] = useState('')
  const [activeIndex, setActiveIndex] = useState(0)
  const [entries, setEntries] = useState(() => cachedSearchEntries || [])
  const inputRef = useRef(null)

  useEffect(() => {
    if (open) {
      setQuery('')
      setActiveIndex(0)
      requestAnimationFrame(() => inputRef.current?.focus())
      if (!cachedSearchEntries) {
        fetch('/search-index.json')
          .then(r => (r.ok ? r.json() : []))
          .then(data => {
            if (Array.isArray(data)) {
              cachedSearchEntries = data
              setEntries(data)
            }
          })
          .catch(() => {})
      }
    }
  }, [open])

  const results = useMemo(() => {
    const fallbackDocs = (DOCS_META[localeKey] || []).map(d => ({
      id: `${localeKey}-doc-${d.slug}`,
      localeKey,
      kind: d.slug === 'cli-reference' ? 'cli' : 'doc',
      title: d.title,
      moduleTitle: d.moduleTitle,
      description: d.description,
      keywords: (d.headings || []).map(h => h.text).join(' '),
      excerpt: '',
      url: d.url,
    }))
    const poolSource = entries.length ? entries : fallbackDocs
    const localizedPool = poolSource.filter(entry => entry.localeKey === localeKey)
    const trimmed = query.trim()
    if (!trimmed) {
      return localizedPool.slice(0, 8)
    }
    const terms = normalizeForSearch(trimmed).split(/\s+/).filter(Boolean)
    const scored = []
    for (const item of localizedPool) {
      const hayTitle = normalizeForSearch(item.title)
      const hayModule = normalizeForSearch(item.moduleTitle || '')
      const hayBody = normalizeForSearch(`${item.description || ''} ${item.keywords || ''} ${item.excerpt || ''}`)
      let score = 0
      let matchedAll = true
      for (const term of terms) {
        if (hayTitle.includes(term)) {
          score += 8
        } else if (hayModule.includes(term)) {
          score += 4
        } else if (hayBody.includes(term)) {
          score += 2
        } else {
          matchedAll = false
          break
        }
      }
      if (matchedAll && score > 0) {
        scored.push({ item, score })
      }
    }
    scored.sort((a, b) => b.score - a.score)
    return scored.slice(0, 10).map(s => s.item)
  }, [query, localeKey, entries])

  useEffect(() => {
    setActiveIndex(0)
  }, [query, localeKey])

  if (!open) return null

  function selectResult(entry) {
    setSearchOpen(false)
    navigate({ to: entry.url })
  }

  function handleKeyDown(event) {
    if (event.key === 'Escape') {
      event.preventDefault()
      setSearchOpen(false)
    } else if (event.key === 'ArrowDown') {
      event.preventDefault()
      setActiveIndex(i => (results.length ? (i + 1) % results.length : 0))
    } else if (event.key === 'ArrowUp') {
      event.preventDefault()
      setActiveIndex(i => (results.length ? (i - 1 + results.length) % results.length : 0))
    } else if (event.key === 'Enter' && results[activeIndex]) {
      event.preventDefault()
      selectResult(results[activeIndex])
    }
  }

  return (
    <div
      role="dialog"
      aria-modal="true"
      aria-label={t('searchButton')}
      className="fixed inset-0 z-50 flex items-start justify-center pt-[10vh] px-4"
      style={{ backgroundColor: 'var(--backdrop-overlay)' }}
      onClick={e => {
        if (e.target === e.currentTarget) setSearchOpen(false)
      }}
    >
      <div
        onKeyDown={handleKeyDown}
        className="w-full max-w-2xl rounded-xl border border-[var(--border-strong)] bg-[var(--bg-surface-1)] overflow-hidden"
      >
        <div className="flex items-center gap-3 px-4 py-3 border-b border-[var(--border-subtle)]">
          <Search size={18} className="text-[var(--ink-secondary)] shrink-0" aria-hidden="true" />
          <input
            ref={inputRef}
            type="search"
            value={query}
            onChange={e => setQuery(e.target.value)}
            placeholder={t('searchPlaceholder')}
            className="w-full bg-transparent border-0 text-[var(--ink-primary)] placeholder:text-[var(--ink-secondary)] text-[0.98rem] focus:outline-none"
          />
          <button
            type="button"
            onClick={() => setSearchOpen(false)}
            aria-label="Close"
            className="p-1 rounded-md text-[var(--ink-secondary)] hover:text-[var(--ink-primary)] bg-transparent border-0 cursor-pointer"
          >
            <X size={17} />
          </button>
        </div>

        <ul className="max-h-[56vh] overflow-y-auto list-none m-0 p-2 space-y-1">
          {results.length === 0 ? (
            <li className="py-10 px-4 text-center type-meta text-[var(--ink-secondary)]">
              {t('searchEmpty')}
            </li>
          ) : (
            results.map((entry, idx) => {
              const active = idx === activeIndex
              const Icon = entry.kind === 'cli' ? Terminal : entry.kind === 'support' ? Wrench : BookOpen
              return (
                <li key={entry.id}>
                  <button
                    type="button"
                    onMouseEnter={() => setActiveIndex(idx)}
                    onClick={() => selectResult(entry)}
                    className={`w-full text-left flex items-start justify-between gap-3 px-3 py-2.5 rounded-lg border-0 cursor-pointer transition-colors ${
                      active
                        ? 'bg-[var(--bg-surface-2)] text-[var(--ink-primary)]'
                        : 'bg-transparent text-[var(--ink-secondary)] hover:bg-[var(--bg-surface-2)]'
                    }`}
                  >
                    <div className="flex items-start gap-3 min-w-0">
                      <Icon
                        size={16}
                        strokeWidth={1.6}
                        className="mt-0.5 shrink-0 text-[var(--ink-muted)]"
                        aria-hidden="true"
                      />
                      <div className="min-w-0">
                        <div className="flex items-center gap-2 flex-wrap">
                          {entry.moduleTitle && (
                            <span className="text-[0.74rem] px-1.5 py-0.5 rounded bg-[var(--bg-canvas)] text-[var(--ink-muted)]">
                              {entry.moduleTitle}
                            </span>
                          )}
                          <span className="font-medium text-[0.9rem] text-[var(--ink-primary)]">
                            {entry.title}
                          </span>
                        </div>
                        {entry.description && (
                          <p className="m-0 mt-1 text-[0.83rem] text-[var(--ink-secondary)] line-clamp-2">
                            {entry.description}
                          </p>
                        )}
                      </div>
                    </div>
                    <ArrowRight
                      size={14}
                      strokeWidth={1.6}
                      className={`mt-1 shrink-0 ${
                        active ? 'text-[var(--ink-primary)]' : 'opacity-30'
                      }`}
                    />
                  </button>
                </li>
              )
            })
          )}
        </ul>

        <div className="px-4 py-2 border-t border-[var(--border-subtle)] bg-[var(--bg-canvas)] flex items-center justify-between text-[0.78rem] text-[var(--ink-secondary)]">
          <span>{t('searchHint')}</span>
          <span className="font-mono-tabular">DScale Wiki &amp; CLI</span>
        </div>
      </div>
    </div>
  )
}
