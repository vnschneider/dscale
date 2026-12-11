import { useSyncExternalStore } from 'react'
import { createStore } from '@tanstack/store'

export const uiStore = createStore({
  theme: 'dark',
  searchOpen: false,
  workbenchProfile: 'work',
  dtkPreviewTheme: 'dark',
})

export function useUiStore(selector = state => state) {
  const getSnapshot = () => selector(uiStore.state)
  return useSyncExternalStore(
    callback => {
      const sub = uiStore.subscribe(callback)
      return () => sub.unsubscribe()
    },
    getSnapshot,
    getSnapshot,
  )
}

export function initThemeFromClient() {
  if (typeof document === 'undefined') return
  const currentAttr = document.documentElement.getAttribute('data-theme')
  const stored = window.localStorage?.getItem('dscale-theme')
  const resolved = stored === 'light' || stored === 'dark'
    ? stored
    : currentAttr === 'light'
      ? 'light'
      : 'dark'
  document.documentElement.setAttribute('data-theme', resolved)
  uiStore.setState(prev => ({ ...prev, theme: resolved, dtkPreviewTheme: resolved }))
}

export function toggleTheme() {
  const next = uiStore.state.theme === 'dark' ? 'light' : 'dark'
  uiStore.setState(prev => ({ ...prev, theme: next, dtkPreviewTheme: next }))
  if (typeof document !== 'undefined') {
    document.documentElement.setAttribute('data-theme', next)
    try {
      window.localStorage.setItem('dscale-theme', next)
    } catch {
      // Ignore storage errors in private mode
    }
  }
}

export function setSearchOpen(open) {
  uiStore.setState(prev => ({ ...prev, searchOpen: Boolean(open) }))
}
