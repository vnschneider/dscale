import React, { useEffect, useRef, useState } from 'react'
import { Link, useNavigate } from '@tanstack/react-router'
import { useQuery, useQueryClient } from '@tanstack/react-query'
import {
  Check,
  CheckCircle2,
  Copy,
  FileEdit,
  MessageSquare,
  Plus,
  Search,
  ThumbsUp,
  X,
} from 'lucide-react'
import { AvatarCircle, getSsrInitial } from '../components/ContributorStack.jsx'
import { getTranslator, localizePath } from '../lib/i18n.js'

const DRAFT_STORAGE_KEY = 'dscale-topic-draft-v1'

const EMPTY_DRAFT = {
  title: '',
  category: 'setup',
  authorName: '',
  authorGithub: '',
  body: '',
  diagnoseRaw: '',
}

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

function readStoredDraft() {
  if (typeof window === 'undefined') return EMPTY_DRAFT
  try {
    const raw = window.localStorage.getItem(DRAFT_STORAGE_KEY)
    if (!raw) return EMPTY_DRAFT
    const parsed = JSON.parse(raw)
    return {
      title: String(parsed.title || ''),
      category: String(parsed.category || 'setup'),
      authorName: String(parsed.authorName || ''),
      authorGithub: String(parsed.authorGithub || ''),
      body: String(parsed.body || ''),
      diagnoseRaw: String(parsed.diagnoseRaw || ''),
    }
  } catch {
    return EMPTY_DRAFT
  }
}

function hasDraftContent(draft) {
  return Boolean(
    draft.title.trim() ||
      draft.body.trim() ||
      draft.diagnoseRaw.trim() ||
      draft.authorName.trim() ||
      draft.authorGithub.trim(),
  )
}

export function formatShortDate(isoString, localeKey = 'br') {
  if (!isoString) return ''
  try {
    const d = new Date(isoString)
    const tag = localeKey === 'cn' ? 'zh-CN' : localeKey === 'us' ? 'en-US' : 'pt-BR'
    return new Intl.DateTimeFormat(tag, {
      year: 'numeric',
      month: 'short',
      day: 'numeric',
    }).format(d)
  } catch {
    return String(isoString).slice(0, 10)
  }
}

export function categoryLabel(cat, t) {
  switch (cat) {
    case 'bug':
      return t('forumCatBug')
    case 'ddc':
      return t('forumCatDdc')
    case 'idea':
      return t('forumCatIdea')
    default:
      return t('forumCatSetup')
  }
}

export function SupportPage({ localeKey }) {
  const t = getTranslator(localeKey)
  const navigate = useNavigate()
  const queryClient = useQueryClient()

  const [searchInput, setSearchInput] = useState(() => {
    if (typeof window === 'undefined') return ''
    return new URLSearchParams(window.location.search).get('q') || ''
  })
  const [debouncedQ, setDebouncedQ] = useState(searchInput)
  const [category, setCategory] = useState('all')
  const [statusFilter, setStatusFilter] = useState('all')
  const [modalOpen, setModalOpen] = useState(false)
  const [copiedCmd, setCopiedCmd] = useState('')

  // Auto-persisted Topic Draft State
  const [draft, setDraft] = useState(EMPTY_DRAFT)
  const [hydrated, setHydrated] = useState(false)
  const [submitting, setSubmitting] = useState(false)
  const [formError, setFormError] = useState('')
  const titleInputRef = useRef(null)

  useEffect(() => {
    setDraft(readStoredDraft())
    setHydrated(true)
  }, [])

  useEffect(() => {
    if (!hydrated || typeof window === 'undefined') return
    try {
      if (hasDraftContent(draft)) {
        window.localStorage.setItem(DRAFT_STORAGE_KEY, JSON.stringify(draft))
      } else {
        window.localStorage.removeItem(DRAFT_STORAGE_KEY)
      }
    } catch {
      // Ignore storage quota errors
    }
  }, [draft, hydrated])

  useEffect(() => {
    if (!modalOpen) return
    requestAnimationFrame(() => titleInputRef.current?.focus())
    function onKeyDown(event) {
      if (event.key === 'Escape') {
        event.preventDefault()
        // Closing via Escape keeps the draft saved!
        setModalOpen(false)
      }
    }
    window.addEventListener('keydown', onKeyDown)
    return () => window.removeEventListener('keydown', onKeyDown)
  }, [modalOpen])

  useEffect(() => {
    const timer = setTimeout(() => {
      setDebouncedQ(searchInput.trim())
    }, 180)
    return () => clearTimeout(timer)
  }, [searchInput])

  function updateDraftField(field, value) {
    setDraft(prev => ({ ...prev, [field]: value }))
  }

  function clearDraftAndClose() {
    setDraft(EMPTY_DRAFT)
    setFormError('')
    try {
      window.localStorage.removeItem(DRAFT_STORAGE_KEY)
    } catch {
      // Ignore
    }
    setModalOpen(false)
  }

  const ssrTopics = getSsrInitial('supportTopics')
  const isDefaultFilter = !debouncedQ && category === 'all' && statusFilter === 'all'

  const topicsQuery = useQuery({
    queryKey: ['support-topics', debouncedQ, category, statusFilter],
    queryFn: async () => {
      const params = new URLSearchParams()
      if (debouncedQ) params.set('q', debouncedQ)
      if (category !== 'all') params.set('category', category)
      if (statusFilter !== 'all') params.set('status', statusFilter)
      const res = await fetch(`/api/support/topics?${params.toString()}`)
      if (!res.ok) throw new Error('topics-failed')
      const json = await res.json()
      return Array.isArray(json.topics) ? json.topics : []
    },
    initialData: isDefaultFilter && Array.isArray(ssrTopics) ? ssrTopics : undefined,
    staleTime: 15_000,
  })

  const matrixQuery = useQuery({
    queryKey: ['hardware-matrix'],
    queryFn: async () => {
      const res = await fetch('/api/hardware-matrix')
      if (!res.ok) throw new Error('fallback')
      const data = await res.json()
      return Array.isArray(data.items) && data.items.length ? data.items : BASELINE_HARDWARE
    },
    initialData: getSsrInitial('hardwareMatrix') || BASELINE_HARDWARE,
    staleTime: 60_000,
    retry: false,
  })

  async function handleCreateTopic(event) {
    event.preventDefault()
    setFormError('')
    setSubmitting(true)
    try {
      const res = await fetch('/api/support/topics', {
        method: 'POST',
        headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify({
          title: draft.title,
          category: draft.category,
          locale: localeKey,
          authorName: draft.authorName,
          authorGithub: draft.authorGithub,
          body: draft.body,
          diagnoseRaw: draft.diagnoseRaw,
          website_url: '',
        }),
      })
      const json = await res.json()
      if (!res.ok || !json.topic?.slug) {
        throw new Error(json.error || 'Falha ao publicar tópico.')
      }
      await queryClient.invalidateQueries({ queryKey: ['support-topics'] })
      clearDraftAndClose()
      navigate({ to: localizePath(`/support/t/${json.topic.slug}`, localeKey) })
    } catch (err) {
      setFormError(err.message)
    } finally {
      setSubmitting(false)
    }
  }

  async function copyText(id, text) {
    try {
      await navigator.clipboard.writeText(text)
      setCopiedCmd(id)
      setTimeout(() => setCopiedCmd(''), 2000)
    } catch {
      setCopiedCmd('')
    }
  }

  const topics = topicsQuery.data || []
  const rows = matrixQuery.data || BASELINE_HARDWARE
  const draftActive = hydrated && hasDraftContent(draft)

  const categories = [
    ['all', t('forumCatAll')],
    ['bug', t('forumCatBug')],
    ['setup', t('forumCatSetup')],
    ['ddc', t('forumCatDdc')],
    ['idea', t('forumCatIdea')],
  ]

  const statuses = [
    ['all', t('forumStatusAll')],
    ['open', t('forumStatusOpen')],
    ['solved', t('forumStatusSolved')],
  ]

  return (
    <div className="container-shell pt-10 pb-20 flex flex-col gap-12">
      {/* Header + New Topic / Resume Draft Modal Trigger */}
      <header className="flex flex-wrap items-end justify-between gap-6">
        <div className="flex flex-col gap-2.5 max-w-2xl">
          <h1 className="type-h2 m-0 text-[var(--ink-primary)]">{t('supportTitle')}</h1>
          <p className="type-lead m-0">{t('supportSubtitle')}</p>
        </div>

        <button
          type="button"
          onClick={() => setModalOpen(true)}
          className="btn-primary-pill shrink-0"
        >
          {draftActive ? (
            <FileEdit size={15} strokeWidth={1.8} />
          ) : (
            <Plus size={16} strokeWidth={1.8} />
          )}
          <span>{draftActive ? t('forumResumeDraftBtn') : t('forumNewTopicBtn')}</span>
          {draftActive && (
            <span
              aria-hidden="true"
              className="w-2 h-2 rounded-full bg-[var(--signal-watchdog)]"
            />
          )}
        </button>
      </header>

      {/* Modal Dialog for Creating Topic with Auto-Saved Draft */}
      {modalOpen && (
        <div
          role="dialog"
          aria-modal="true"
          aria-labelledby="new-topic-modal-title"
          className="fixed inset-0 z-50 flex items-center justify-center p-4 overflow-y-auto"
          style={{ backgroundColor: 'var(--backdrop-overlay)' }}
          onClick={e => {
            if (e.target === e.currentTarget) {
              // Backdrop click closes modal while preserving draft in localStorage
              setModalOpen(false)
            }
          }}
        >
          <form
            onSubmit={handleCreateTopic}
            className="w-full max-w-2xl my-auto rounded-[22px] bg-[var(--bg-surface-1)] border border-[var(--border-strong)] p-6 sm:p-7 flex flex-col gap-4 max-h-[90dvh] overflow-y-auto"
          >
            <div className="flex items-center justify-between gap-3 pb-2 border-b border-[var(--border-subtle)]">
              <div className="flex items-center gap-3 flex-wrap">
                <h2
                  id="new-topic-modal-title"
                  className="text-[1.1rem] font-semibold m-0 text-[var(--ink-primary)]"
                >
                  {t('forumNewTopicBtn')}
                </h2>
                {draftActive && (
                  <span className="inline-flex items-center gap-1.5 text-[0.75rem] px-2.5 py-0.5 rounded-full bg-[var(--bg-surface-2)] text-[var(--ink-muted)]">
                    <span className="w-1.5 h-1.5 rounded-full bg-[var(--signal-verified)]" />
                    {t('forumDraftSaved')}
                  </span>
                )}
              </div>

              <button
                type="button"
                onClick={() => setModalOpen(false)}
                aria-label="Close"
                className="inline-flex items-center justify-center w-8 h-8 rounded-lg bg-transparent hover:bg-[var(--bg-surface-2)] text-[var(--ink-muted)] hover:text-[var(--ink-primary)] border-0 cursor-pointer"
              >
                <X size={17} strokeWidth={1.7} />
              </button>
            </div>

            <div className="grid gap-4 sm:grid-cols-12">
              <div className="sm:col-span-8 flex flex-col gap-1.5">
                <label htmlFor="topic-title" className="text-[0.81rem] font-medium text-[var(--ink-secondary)]">
                  {t('forumFormTitleLabel')}
                </label>
                <input
                  ref={titleInputRef}
                  id="topic-title"
                  type="text"
                  required
                  minLength={6}
                  maxLength={140}
                  value={draft.title}
                  onChange={e => updateDraftField('title', e.target.value)}
                  placeholder={t('forumFormTitlePlaceholder')}
                  className="h-10 px-3.5 rounded-lg bg-[var(--bg-canvas)] border border-[var(--border-subtle)] focus:border-[var(--border-strong)] text-[var(--ink-primary)] text-[0.9rem] focus:outline-none"
                />
              </div>

              <div className="sm:col-span-4 flex flex-col gap-1.5">
                <label htmlFor="topic-cat" className="text-[0.81rem] font-medium text-[var(--ink-secondary)]">
                  {t('forumFormCategoryLabel')}
                </label>
                <select
                  id="topic-cat"
                  value={draft.category}
                  onChange={e => updateDraftField('category', e.target.value)}
                  className="h-10 px-3 rounded-lg bg-[var(--bg-canvas)] border border-[var(--border-subtle)] text-[var(--ink-primary)] text-[0.88rem] focus:outline-none"
                >
                  <option value="setup">{t('forumCatSetup')}</option>
                  <option value="bug">{t('forumCatBug')}</option>
                  <option value="ddc">{t('forumCatDdc')}</option>
                  <option value="idea">{t('forumCatIdea')}</option>
                </select>
              </div>
            </div>

            <div className="grid gap-4 sm:grid-cols-2">
              <div className="flex flex-col gap-1.5">
                <label htmlFor="topic-author" className="text-[0.81rem] font-medium text-[var(--ink-secondary)]">
                  {t('forumFormNameLabel')}
                </label>
                <input
                  id="topic-author"
                  type="text"
                  required
                  maxLength={48}
                  value={draft.authorName}
                  onChange={e => updateDraftField('authorName', e.target.value)}
                  placeholder="Ex.: Ana Silva"
                  className="h-10 px-3.5 rounded-lg bg-[var(--bg-canvas)] border border-[var(--border-subtle)] text-[var(--ink-primary)] text-[0.88rem] focus:outline-none"
                />
              </div>

              <div className="flex flex-col gap-1.5">
                <label htmlFor="topic-gh" className="text-[0.81rem] font-medium text-[var(--ink-secondary)]">
                  {t('forumFormGithubLabel')}
                </label>
                <input
                  id="topic-gh"
                  type="text"
                  maxLength={39}
                  value={draft.authorGithub}
                  onChange={e => updateDraftField('authorGithub', e.target.value)}
                  placeholder="@usuario"
                  className="h-10 px-3.5 rounded-lg bg-[var(--bg-canvas)] border border-[var(--border-subtle)] text-[var(--ink-primary)] text-[0.88rem] focus:outline-none"
                />
              </div>
            </div>

            <div className="flex flex-col gap-1.5">
              <label htmlFor="topic-body" className="text-[0.81rem] font-medium text-[var(--ink-secondary)]">
                {t('forumFormBodyLabel')}
              </label>
              <textarea
                id="topic-body"
                required
                minLength={12}
                rows={5}
                value={draft.body}
                onChange={e => updateDraftField('body', e.target.value)}
                placeholder={t('forumFormBodyPlaceholder')}
                className="p-3.5 rounded-lg bg-[var(--bg-canvas)] border border-[var(--border-subtle)] text-[var(--ink-primary)] text-[0.9rem] leading-relaxed focus:outline-none resize-y"
              />
            </div>

            <div className="flex flex-col gap-1.5">
              <label htmlFor="topic-diag" className="text-[0.81rem] font-medium text-[var(--ink-secondary)]">
                {t('forumFormDiagLabel')}
              </label>
              <textarea
                id="topic-diag"
                rows={2}
                value={draft.diagnoseRaw}
                onChange={e => updateDraftField('diagnoseRaw', e.target.value)}
                placeholder='{"sessionType":"x11","screenWidth":3448,"screenHeight":1044,...}'
                className="p-3 rounded-lg bg-[var(--bg-canvas)] border border-[var(--border-subtle)] text-[var(--ink-secondary)] font-mono text-[0.78rem] focus:outline-none resize-y"
              />
            </div>

            {formError && (
              <p className="m-0 text-[0.83rem] text-[#ef4444]">{formError}</p>
            )}

            <div className="flex flex-wrap items-center justify-between gap-3 pt-2 border-t border-[var(--border-subtle)]">
              <button
                type="button"
                onClick={clearDraftAndClose}
                className="text-[0.83rem] text-[var(--ink-muted)] hover:text-[#ef4444] bg-transparent border-0 cursor-pointer transition-colors px-1 py-1.5"
              >
                {t('forumDiscardDraftBtn')}
              </button>

              <button
                type="submit"
                disabled={submitting}
                className="btn-primary-pill disabled:opacity-50"
              >
                {submitting ? t('forumSubmitting') : t('forumFormSubmit')}
              </button>
            </div>
          </form>
        </div>
      )}

      {/* Search & Filter Controls */}
      <section className="flex flex-col gap-4">
        <div className="relative">
          <Search
            size={17}
            strokeWidth={1.6}
            aria-hidden="true"
            className="absolute left-4 top-1/2 -translate-y-1/2 text-[var(--ink-muted)] pointer-events-none"
          />
          <input
            type="search"
            value={searchInput}
            onChange={e => setSearchInput(e.target.value)}
            placeholder={t('forumSearchPlaceholder')}
            aria-label={t('forumSearchPlaceholder')}
            className="w-full h-12 pl-11 pr-4 rounded-xl bg-[var(--bg-surface-1)] border border-[var(--border-subtle)] focus:border-[var(--border-strong)] text-[var(--ink-primary)] placeholder:text-[var(--ink-muted)] text-[0.94rem] focus:outline-none transition-colors"
          />
        </div>

        <div className="flex flex-wrap items-center justify-between gap-3">
          <div className="flex flex-wrap items-center gap-1.5">
            {categories.map(([id, label]) => {
              const active = category === id
              return (
                <button
                  key={id}
                  type="button"
                  onClick={() => setCategory(id)}
                  className={`px-3 py-1.5 rounded-full text-[0.81rem] font-medium border-0 cursor-pointer transition-colors ${
                    active
                      ? 'bg-[var(--ink-primary)] text-[var(--bg-canvas)]'
                      : 'bg-[var(--bg-surface-1)] text-[var(--ink-secondary)] hover:text-[var(--ink-primary)]'
                  }`}
                >
                  {label}
                </button>
              )
            })}
          </div>

          <div className="inline-flex p-0.5 rounded-full bg-[var(--bg-surface-1)] border border-[var(--border-subtle)]">
            {statuses.map(([id, label]) => {
              const active = statusFilter === id
              return (
                <button
                  key={id}
                  type="button"
                  onClick={() => setStatusFilter(id)}
                  className={`px-3 py-1 rounded-full text-[0.78rem] font-medium border-0 cursor-pointer transition-colors ${
                    active
                      ? 'bg-[var(--bg-surface-2)] text-[var(--ink-primary)]'
                      : 'bg-transparent text-[var(--ink-muted)] hover:text-[var(--ink-primary)]'
                  }`}
                >
                  {label}
                </button>
              )
            })}
          </div>
        </div>
      </section>

      {/* Indexable Community Topic Feed */}
      <section aria-label="Topics" className="flex flex-col divide-y divide-[var(--border-subtle)] border-y border-[var(--border-subtle)]">
        {topics.length === 0 ? (
          <div className="py-14 text-center flex flex-col items-center gap-4">
            <p className="m-0 text-[0.95rem] text-[var(--ink-secondary)]">
              {t('forumEmptySearch')}
            </p>
            <button
              type="button"
              onClick={() => setModalOpen(true)}
              className="btn-ghost-pill"
            >
              <Plus size={15} />
              <span>{t('forumNewTopicBtn')}</span>
            </button>
          </div>
        ) : (
          topics.map(topic => {
            const solved = topic.status === 'solved'
            const topicUrl = localizePath(`/support/t/${topic.slug}`, localeKey)
            return (
              <article key={topic.id} className="py-5 first:pt-4 last:pb-4">
                <Link
                  to={topicUrl}
                  className="group grid gap-4 sm:grid-cols-[1fr_auto] items-start no-underline"
                >
                  <div className="flex items-start gap-3.5 min-w-0">
                    <AvatarCircle
                      src={topic.authorAvatar}
                      name={topic.authorGithub || topic.authorName}
                      size={38}
                      className="mt-0.5"
                    />
                    <div className="min-w-0 flex flex-col gap-1.5">
                      <div className="flex flex-wrap items-center gap-2 text-[0.76rem]">
                        <span
                          className={`inline-flex items-center gap-1 font-medium ${
                            solved ? 'text-[var(--signal-verified)]' : 'text-[var(--ink-muted)]'
                          }`}
                        >
                          {solved && <CheckCircle2 size={13} strokeWidth={1.9} />}
                          {solved ? t('forumBadgeSolved') : t('forumBadgeOpen')}
                        </span>
                        <span className="text-[var(--ink-muted)]">·</span>
                        <span className="text-[var(--ink-secondary)]">
                          {categoryLabel(topic.category, t)}
                        </span>
                        {topic.diagnose?.summaryLabel && (
                          <span className="px-2 py-0.5 rounded bg-[var(--bg-surface-1)] border border-[var(--border-subtle)] text-[var(--ink-muted)] font-mono text-[0.72rem] truncate max-w-[290px]">
                            {topic.diagnose.summaryLabel}
                          </span>
                        )}
                      </div>

                      <h2 className="m-0 text-[1.05rem] font-medium text-[var(--ink-primary)] group-hover:text-[var(--accent-text)] transition-colors leading-snug">
                        {topic.title}
                      </h2>

                      <p className="m-0 text-[0.87rem] text-[var(--ink-secondary)] line-clamp-2 max-w-[74ch]">
                        {topic.excerpt}
                      </p>

                      <div className="flex items-center gap-2 text-[0.78rem] text-[var(--ink-muted)] pt-0.5">
                        <span>
                          {topic.authorGithub ? `@${topic.authorGithub}` : topic.authorName}
                        </span>
                        <span>·</span>
                        <span>{formatShortDate(topic.updatedAt || topic.createdAt, localeKey)}</span>
                      </div>
                    </div>
                  </div>

                  <div className="flex sm:flex-col items-end gap-3 sm:gap-1.5 pl-12 sm:pl-0 text-[0.8rem] text-[var(--ink-muted)] tabular-nums shrink-0">
                    <span className="inline-flex items-center gap-1.5">
                      <MessageSquare size={14} strokeWidth={1.6} />
                      <span>
                        {topic.replyCount} {t('forumRepliesCount')}
                      </span>
                    </span>
                    <span className="inline-flex items-center gap-1">
                      <ThumbsUp size={13} strokeWidth={1.6} />
                      <span>{topic.upvotes}</span>
                    </span>
                  </div>
                </Link>
              </article>
            )
          })
        )}
      </section>

      {/* Diagnostic CLI & Verified Hardware Matrix */}
      <div className="grid gap-12 lg:grid-cols-12 items-start pt-4">
        <section className="lg:col-span-5 flex flex-col gap-4">
          <div className="flex flex-col gap-1">
            <h2 className="text-[1.05rem] font-medium m-0 text-[var(--ink-primary)]">
              {t('supportDoctorTitle')}
            </h2>
            <p className="type-meta text-[var(--ink-muted)] m-0">
              {t('supportDoctorBody')}
            </p>
          </div>

          <div className="flex flex-col gap-2.5">
            {[
              { id: 'diag', cmd: 'dscale --diagnose' },
              { id: 'reset', cmd: 'DISPLAY=:0 dscale --reset' },
            ].map(item => (
              <div
                key={item.id}
                className="flex items-center justify-between gap-3 rounded-xl bg-[var(--bg-surface-1)] border border-[var(--border-subtle)] px-3.5 py-2.5"
              >
                <code className="overflow-x-auto whitespace-nowrap text-[0.83rem] text-[var(--ink-primary)]">
                  $ {item.cmd}
                </code>
                <button
                  type="button"
                  onClick={() => copyText(item.id, item.cmd)}
                  className="shrink-0 inline-flex items-center gap-1 px-2 py-1 rounded bg-[var(--bg-surface-2)] text-[var(--ink-secondary)] hover:text-[var(--ink-primary)] text-[0.75rem] border-0 cursor-pointer"
                >
                  {copiedCmd === item.id ? <Check size={12} /> : <Copy size={12} />}
                  <span>{copiedCmd === item.id ? t('copied') : t('copy')}</span>
                </button>
              </div>
            ))}
          </div>
        </section>

        <section className="lg:col-span-7 flex flex-col gap-4">
          <div className="flex flex-col gap-1">
            <h2 className="text-[1.05rem] font-medium m-0 text-[var(--ink-primary)]">
              {t('supportMatrixTitle')}
            </h2>
            <p className="type-meta text-[var(--ink-muted)] m-0">
              {t('supportMatrixSubtitle')}
            </p>
          </div>

          <div className="overflow-x-auto">
            <table className="w-full border-collapse text-left text-[0.83rem]">
              <thead>
                <tr className="border-b border-[var(--border-strong)] text-[var(--ink-muted)]">
                  <th className="py-2.5 pr-3 font-medium">Hardware</th>
                  <th className="py-2.5 pr-3 font-medium">Outputs</th>
                  <th className="py-2.5 pr-3 font-medium">Scales</th>
                  <th className="py-2.5 font-medium">Solid</th>
                </tr>
              </thead>
              <tbody>
                {rows.map(row => (
                  <tr key={row.id} className="border-b border-[var(--border-subtle)]">
                    <td className="py-3 pr-3 font-medium text-[var(--ink-primary)]">{row.device}</td>
                    <td className="py-3 pr-3 tabular-nums text-[var(--ink-secondary)]">{row.displays}</td>
                    <td className="py-3 pr-3 tabular-nums font-medium text-[var(--ink-primary)]">{row.scales}</td>
                    <td className="py-3 text-[var(--signal-verified)]">{row.solid}</td>
                  </tr>
                ))}
              </tbody>
            </table>
          </div>
        </section>
      </div>
    </div>
  )
}
