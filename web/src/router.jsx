import React, { useEffect } from 'react'
import {
  createBrowserHistory,
  createMemoryHistory,
  createRootRoute,
  createRoute,
  createRouter,
  Outlet,
  useRouterState,
} from '@tanstack/react-router'
import { Masthead } from './components/Masthead.jsx'
import { SiteFooter } from './components/SiteFooter.jsx'
import { CommandSearchModal } from './components/CommandSearchModal.jsx'
import { LandingPage } from './pages/LandingPage.jsx'
import { WikiPage } from './pages/WikiPage.jsx'
import { SupportPage } from './pages/SupportPage.jsx'
import { SupportTopicPage } from './pages/SupportTopicPage.jsx'
import { resolvePageSeo } from './lib/seo.js'
import { initThemeFromClient } from './lib/ui-store.js'

function RootShell() {
  const pathname = useRouterState({ select: s => s.location.pathname })

  useEffect(() => {
    initThemeFromClient()
  }, [])

  useEffect(() => {
    if (typeof document === 'undefined') return
    const ssrData = window.__DSCALE_SSR__ || undefined
    const seo = resolvePageSeo(pathname, '', ssrData)
    document.documentElement.lang = seo.langAttr
    document.title = seo.title
  }, [pathname])

  return (
    <div className="min-h-screen flex flex-col bg-[var(--bg-canvas)] text-[var(--ink-primary)]">
      <Masthead />
      <main id="main-content" className="flex-1">
        <Outlet />
      </main>
      <SiteFooter />
      <CommandSearchModal />
    </div>
  )
}

const rootRoute = createRootRoute({
  component: RootShell,
})

// BR (Default Root) Routes
const brHomeRoute = createRoute({
  getParentRoute: () => rootRoute,
  path: '/',
  component: () => <LandingPage localeKey="br" />,
})
const indexHtmlAliasRoute = createRoute({
  getParentRoute: () => rootRoute,
  path: '/index.html',
  component: () => <LandingPage localeKey="br" />,
})
const brDocsIndexRoute = createRoute({
  getParentRoute: () => rootRoute,
  path: '/docs',
  component: () => <WikiPage localeKey="br" slug="overview" />,
})
const brDocsSlugRoute = createRoute({
  getParentRoute: () => rootRoute,
  path: '/docs/$slug',
  component: function BrDocSlug() {
    const { slug } = brDocsSlugRoute.useParams()
    return <WikiPage localeKey="br" slug={slug} />
  },
})
const brSupportRoute = createRoute({
  getParentRoute: () => rootRoute,
  path: '/support',
  component: () => <SupportPage localeKey="br" />,
})
const brSupportTopicRoute = createRoute({
  getParentRoute: () => rootRoute,
  path: '/support/t/$slug',
  component: function BrTopic() {
    const { slug } = brSupportTopicRoute.useParams()
    return <SupportTopicPage localeKey="br" slug={slug} />
  },
})

// US (/en) Routes
const usHomeRoute = createRoute({
  getParentRoute: () => rootRoute,
  path: '/en',
  component: () => <LandingPage localeKey="us" />,
})
const usDocsIndexRoute = createRoute({
  getParentRoute: () => rootRoute,
  path: '/en/docs',
  component: () => <WikiPage localeKey="us" slug="overview" />,
})
const usDocsSlugRoute = createRoute({
  getParentRoute: () => rootRoute,
  path: '/en/docs/$slug',
  component: function UsDocSlug() {
    const { slug } = usDocsSlugRoute.useParams()
    return <WikiPage localeKey="us" slug={slug} />
  },
})
const usSupportRoute = createRoute({
  getParentRoute: () => rootRoute,
  path: '/en/support',
  component: () => <SupportPage localeKey="us" />,
})
const usSupportTopicRoute = createRoute({
  getParentRoute: () => rootRoute,
  path: '/en/support/t/$slug',
  component: function UsTopic() {
    const { slug } = usSupportTopicRoute.useParams()
    return <SupportTopicPage localeKey="us" slug={slug} />
  },
})

// CN (/zh-cn) Routes
const cnHomeRoute = createRoute({
  getParentRoute: () => rootRoute,
  path: '/zh-cn',
  component: () => <LandingPage localeKey="cn" />,
})
const cnDocsIndexRoute = createRoute({
  getParentRoute: () => rootRoute,
  path: '/zh-cn/docs',
  component: () => <WikiPage localeKey="cn" slug="overview" />,
})
const cnDocsSlugRoute = createRoute({
  getParentRoute: () => rootRoute,
  path: '/zh-cn/docs/$slug',
  component: function CnDocSlug() {
    const { slug } = cnDocsSlugRoute.useParams()
    return <WikiPage localeKey="cn" slug={slug} />
  },
})
const cnSupportRoute = createRoute({
  getParentRoute: () => rootRoute,
  path: '/zh-cn/support',
  component: () => <SupportPage localeKey="cn" />,
})
const cnSupportTopicRoute = createRoute({
  getParentRoute: () => rootRoute,
  path: '/zh-cn/support/t/$slug',
  component: function CnTopic() {
    const { slug } = cnSupportTopicRoute.useParams()
    return <SupportTopicPage localeKey="cn" slug={slug} />
  },
})

const routeTree = rootRoute.addChildren([
  brHomeRoute,
  indexHtmlAliasRoute,
  brDocsIndexRoute,
  brDocsSlugRoute,
  brSupportRoute,
  brSupportTopicRoute,
  usHomeRoute,
  usDocsIndexRoute,
  usDocsSlugRoute,
  usSupportRoute,
  usSupportTopicRoute,
  cnHomeRoute,
  cnDocsIndexRoute,
  cnDocsSlugRoute,
  cnSupportRoute,
  cnSupportTopicRoute,
])

export function createAppRouter(initialUrl) {
  const cleanInitial =
    initialUrl && initialUrl !== '/'
      ? initialUrl.replace(/\/index\.html$/, '') || '/'
      : '/'
  const history =
    typeof window === 'undefined'
      ? createMemoryHistory({ initialEntries: [cleanInitial] })
      : createBrowserHistory()

  return createRouter({
    routeTree,
    history,
    trailingSlash: 'never',
    defaultPreload: 'intent',
    defaultNotFoundComponent: () => <LandingPage localeKey="br" />,
  })
}
