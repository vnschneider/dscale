import React, { useState } from 'react'
import { Link } from '@tanstack/react-router'
import { useQuery, useQueryClient } from '@tanstack/react-query'
import {
  ArrowLeft,
  ArrowUpRight,
  CheckCircle2,
  ThumbsUp,
} from 'lucide-react'
import { AvatarCircle, getSsrInitial } from '../components/ContributorStack.jsx'
import { getTranslator, localizePath, REPO_URL } from '../lib/i18n.js'
import { categoryLabel, formatShortDate } from './SupportPage.jsx'

function renderInlineTokens(str) {
  const parts = String(str).split(/(`[^`]+`|\*\*[^*]+\*\*)/g)
  return parts.map((tok, i) => {
    if (tok.startsWith('`') && tok.endsWith('`') && tok.length > 2) {
      return (
        <code
          key={i}
          className="px-1.5 py-0.5 rounded bg-[var(--bg-surface-2)] text-[var(--ink-primary)] text-[0.86em]"
        >
          {tok.slice(1, -1)}
        </code>
      )
    }
    if (tok.startsWith('**') && tok.endsWith('**') && tok.length > 4) {
      return (
        <strong key={i} className="font-medium text-[var(--ink-primary)]">
          {tok.slice(2, -2)}
        </strong>
      )
    }
    return tok
  })
}

function FormattedBody({ text = '' }) {
  // Renders paragraphs, inline **bold** / `code`, and fenced ```code``` blocks without raw HTML injection
  const segments = String(text).split(/(```[\s\S]*?```)/g)
  return (
    <div className="flex flex-col gap-3 text-[0.96rem] leading-relaxed text-[var(--ink-secondary)]">
      {segments.map((part, idx) => {
        if (part.startsWith('```') && part.endsWith('```')) {
          const lines = part.slice(3, -3).replace(/^[a-zA-Z0-9_-]+\n/, '')
          return (
            <pre
              key={idx}
              className="m-0 p-3.5 rounded-xl bg-[var(--bg-canvas)] border border-[var(--border-subtle)] overflow-x-auto text-[0.83rem] text-[var(--ink-primary)]"
            >
              <code>{lines.trim()}</code>
            </pre>
          )
        }
        return part
          .split(/\n{2,}/)
          .map(p => p.trim())
          .filter(Boolean)
          .map((para, pIdx) => (
            <p key={`${idx}-${pIdx}`} className="m-0 whitespace-pre-wrap">
              {renderInlineTokens(para)}
            </p>
          ))
      })}
    </div>
  )
}

export function SupportTopicPage({ localeKey, slug }) {
  const t = getTranslator(localeKey)
  const queryClient = useQueryClient()
  const ssrDetail = getSsrInitial('topicDetail')
  const matchesSsr = ssrDetail?.topic?.slug === slug ? ssrDetail : undefined

  const [authorName, setAuthorName] = useState('')
  const [authorGithub, setAuthorGithub] = useState('')
  const [replyBody, setReplyBody] = useState('')
  const [proposeSolution, setProposeSolution] = useState(false)
  const [submitting, setSubmitting] = useState(false)
  const [errorMsg, setErrorMsg] = useState('')

  const detailQuery = useQuery({
    queryKey: ['support-topic', slug],
    queryFn: async () => {
      const res = await fetch(`/api/support/topics/${encodeURIComponent(slug)}`)
      if (!res.ok) throw new Error('NOT_FOUND')
      return res.json()
    },
    initialData: matchesSsr,
    staleTime: 15_000,
    retry: false,
  })

  const detail = detailQuery.data
  const topic = detail?.topic
  const replies = detail?.replies || []

  async function handleUpvote() {
    if (!topic) return
    const res = await fetch(`/api/support/topics/${encodeURIComponent(slug)}/upvote`, {
      method: 'POST',
    })
    if (res.ok) {
      const updated = await res.json()
      queryClient.setQueryData(['support-topic', slug], updated)
    }
  }

  async function handleToggleSolution(replyId) {
    const res = await fetch(
      `/api/support/topics/${encodeURIComponent(slug)}/replies/${replyId}/solution`,
      { method: 'POST' },
    )
    if (res.ok) {
      const updated = await res.json()
      queryClient.setQueryData(['support-topic', slug], updated)
      queryClient.invalidateQueries({ queryKey: ['support-topics'] })
    }
  }

  async function handleReplySubmit(event) {
    event.preventDefault()
    setErrorMsg('')
    setSubmitting(true)
    try {
      const res = await fetch(`/api/support/topics/${encodeURIComponent(slug)}/replies`, {
        method: 'POST',
        headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify({
          authorName,
          authorGithub,
          body: replyBody,
          proposeSolution,
          website_url: '',
        }),
      })
      const json = await res.json()
      if (!res.ok) throw new Error(json.error || 'Could not post reply')
      queryClient.setQueryData(['support-topic', slug], json)
      queryClient.invalidateQueries({ queryKey: ['support-topics'] })
      setReplyBody('')
      setProposeSolution(false)
    } catch (err) {
      setErrorMsg(err.message)
    } finally {
      setSubmitting(false)
    }
  }

  const backUrl = localizePath('/support', localeKey)

  if (!topic) {
    return (
      <div className="container-shell pt-14 pb-20 max-w-3xl flex flex-col gap-6">
        <Link
          to={backUrl}
          className="inline-flex items-center gap-1.5 text-[0.86rem] text-[var(--ink-secondary)] hover:text-[var(--ink-primary)] no-underline"
        >
          <ArrowLeft size={15} />
          <span>{t('topicBack')}</span>
        </Link>
        <p className="text-[var(--ink-secondary)]">{t('searchEmpty')}</p>
      </div>
    )
  }

  const solved = topic.status === 'solved'
  const githubIssueUrl = `${REPO_URL}/issues/new?title=${encodeURIComponent(topic.title)}`

  return (
    <div className="container-shell pt-10 pb-20 max-w-3xl flex flex-col gap-10">
      <nav>
        <Link
          to={backUrl}
          className="inline-flex items-center gap-1.5 text-[0.85rem] text-[var(--ink-muted)] hover:text-[var(--ink-primary)] no-underline transition-colors"
        >
          <ArrowLeft size={15} strokeWidth={1.6} />
          <span>{t('topicBack')}</span>
        </Link>
      </nav>

      {/* Main Topic Post */}
      <article className="flex flex-col gap-6 pb-8 border-b border-[var(--border-subtle)]">
        <header className="flex flex-col gap-3">
          <div className="flex flex-wrap items-center gap-2.5 text-[0.78rem]">
            <span
              className={`inline-flex items-center gap-1 px-2.5 py-0.5 rounded-full font-medium ${
                solved
                  ? 'bg-[rgba(52,211,153,0.12)] text-[var(--signal-verified)]'
                  : 'bg-[var(--bg-surface-2)] text-[var(--ink-secondary)]'
              }`}
            >
              {solved && <CheckCircle2 size={13} strokeWidth={1.9} />}
              {solved ? t('forumBadgeSolved') : t('forumBadgeOpen')}
            </span>

            <span className="text-[var(--ink-muted)]">{categoryLabel(topic.category, t)}</span>

            {topic.diagnose?.summaryLabel && (
              <span className="px-2.5 py-0.5 rounded-full bg-[var(--bg-surface-1)] border border-[var(--border-subtle)] font-mono text-[0.74rem] text-[var(--ink-muted)]">
                {topic.diagnose.summaryLabel}
              </span>
            )}
          </div>

          <h1 className="type-h2 m-0 text-[var(--ink-primary)]">{topic.title}</h1>

          <div className="flex items-center gap-3 pt-1">
            <AvatarCircle
              src={topic.authorAvatar}
              name={topic.authorGithub || topic.authorName}
              size={34}
            />
            <div className="flex flex-wrap items-center gap-2 text-[0.83rem]">
              {topic.authorGithub ? (
                <a
                  href={`https://github.com/${topic.authorGithub}`}
                  target="_blank"
                  rel="noreferrer"
                  className="font-medium text-[var(--ink-primary)] hover:underline no-underline"
                >
                  @{topic.authorGithub}
                </a>
              ) : (
                <span className="font-medium text-[var(--ink-primary)]">{topic.authorName}</span>
              )}
              <span className="text-[var(--ink-muted)]">·</span>
              <time dateTime={topic.createdAt} className="text-[var(--ink-muted)]">
                {formatShortDate(topic.createdAt, localeKey)}
              </time>
            </div>
          </div>
        </header>

        <FormattedBody text={topic.body} />

        <footer className="flex flex-wrap items-center justify-between gap-3 pt-2">
          <button
            type="button"
            onClick={handleUpvote}
            className="inline-flex items-center gap-1.5 px-3 py-1.5 rounded-full bg-[var(--bg-surface-1)] hover:bg-[var(--bg-surface-2)] border border-[var(--border-subtle)] text-[var(--ink-secondary)] hover:text-[var(--ink-primary)] text-[0.82rem] cursor-pointer transition-colors tabular-nums"
          >
            <ThumbsUp size={14} strokeWidth={1.6} />
            <span>{t('topicUpvote')}</span>
            <span>({topic.upvotes})</span>
          </button>

          <a
            href={githubIssueUrl}
            target="_blank"
            rel="noreferrer"
            className="inline-flex items-center gap-1 text-[0.82rem] text-[var(--ink-muted)] hover:text-[var(--ink-primary)] no-underline transition-colors"
          >
            <span>{t('topicEscalateGithub')}</span>
            <ArrowUpRight size={14} strokeWidth={1.6} />
          </a>
        </footer>
      </article>

      {/* Replies & Proposed Solutions */}
      {replies.length > 0 && (
        <section className="flex flex-col gap-4">
          <h2 className="text-[0.92rem] font-medium text-[var(--ink-muted)] m-0 tabular-nums">
            {replies.length} {t('forumRepliesCount')}
          </h2>

          <div className="flex flex-col gap-4">
            {replies.map(reply => (
              <article
                key={reply.id}
                className={`rounded-2xl p-5 sm:p-6 flex flex-col gap-4 border ${
                  reply.isSolution
                    ? 'bg-[var(--bg-surface-1)] border-[rgba(52,211,153,0.35)]'
                    : 'bg-[var(--bg-surface-1)] border-[var(--border-subtle)]'
                }`}
              >
                <header className="flex flex-wrap items-center justify-between gap-2">
                  <div className="flex items-center gap-2.5">
                    <AvatarCircle
                      src={reply.authorAvatar}
                      name={reply.authorGithub || reply.authorName}
                      size={30}
                    />
                    <div className="flex items-center gap-2 text-[0.83rem]">
                      {reply.authorGithub ? (
                        <a
                          href={`https://github.com/${reply.authorGithub}`}
                          target="_blank"
                          rel="noreferrer"
                          className="font-medium text-[var(--ink-primary)] no-underline hover:underline"
                        >
                          @{reply.authorGithub}
                        </a>
                      ) : (
                        <span className="font-medium text-[var(--ink-primary)]">
                          {reply.authorName}
                        </span>
                      )}
                      <span className="text-[var(--ink-muted)]">·</span>
                      <time dateTime={reply.createdAt} className="text-[var(--ink-muted)]">
                        {formatShortDate(reply.createdAt, localeKey)}
                      </time>
                    </div>
                  </div>

                  <div className="flex items-center gap-2">
                    {reply.isSolution && (
                      <span className="inline-flex items-center gap-1 px-2.5 py-0.5 rounded-full bg-[rgba(52,211,153,0.12)] text-[var(--signal-verified)] text-[0.75rem] font-medium">
                        <CheckCircle2 size={12} strokeWidth={2} />
                        {t('topicSolutionBadge')}
                      </span>
                    )}

                    <button
                      type="button"
                      onClick={() => handleToggleSolution(reply.id)}
                      className="text-[0.76rem] px-2.5 py-1 rounded-full bg-[var(--bg-surface-2)] text-[var(--ink-muted)] hover:text-[var(--ink-primary)] border-0 cursor-pointer transition-colors"
                    >
                      {reply.isSolution ? t('topicUnmarkSolution') : t('topicMarkSolution')}
                    </button>
                  </div>
                </header>

                <FormattedBody text={reply.body} />
              </article>
            ))}
          </div>
        </section>
      )}

      {/* Reply & Propose Solution Composer */}
      <form
        onSubmit={handleReplySubmit}
        className="rounded-2xl bg-[var(--bg-surface-1)] border border-[var(--border-subtle)] p-6 flex flex-col gap-4"
      >
        <h3 className="text-[1rem] font-medium m-0 text-[var(--ink-primary)]">
          {t('topicReplyTitle')}
        </h3>

        <div className="grid gap-3 sm:grid-cols-2">
          <input
            type="text"
            required
            maxLength={48}
            value={authorName}
            onChange={e => setAuthorName(e.target.value)}
            placeholder={t('forumFormNameLabel')}
            className="h-10 px-3.5 rounded-lg bg-[var(--bg-canvas)] border border-[var(--border-subtle)] text-[var(--ink-primary)] text-[0.88rem] focus:outline-none"
          />
          <input
            type="text"
            maxLength={39}
            value={authorGithub}
            onChange={e => setAuthorGithub(e.target.value)}
            placeholder={t('forumFormGithubLabel')}
            className="h-10 px-3.5 rounded-lg bg-[var(--bg-canvas)] border border-[var(--border-subtle)] text-[var(--ink-primary)] text-[0.88rem] focus:outline-none"
          />
        </div>

        <textarea
          required
          minLength={6}
          rows={4}
          value={replyBody}
          onChange={e => setReplyBody(e.target.value)}
          placeholder={t('topicReplyPlaceholder')}
          className="p-3.5 rounded-lg bg-[var(--bg-canvas)] border border-[var(--border-subtle)] text-[var(--ink-primary)] text-[0.9rem] leading-relaxed focus:outline-none resize-y"
        />

        <label className="inline-flex items-center gap-2 text-[0.84rem] text-[var(--ink-secondary)] cursor-pointer select-none">
          <input
            type="checkbox"
            checked={proposeSolution}
            onChange={e => setProposeSolution(e.target.checked)}
            className="accent-[var(--signal-verified)]"
          />
          <span>{t('topicProposeAsSolution')}</span>
        </label>

        {errorMsg && <p className="m-0 text-[0.83rem] text-[#ef4444]">{errorMsg}</p>}

        <div className="flex justify-end">
          <button
            type="submit"
            disabled={submitting}
            className="btn-primary-pill disabled:opacity-50"
          >
            {submitting ? t('forumSubmitting') : t('topicReplySubmit')}
          </button>
        </div>
      </form>
    </div>
  )
}
