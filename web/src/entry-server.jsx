import React from 'react'
import { renderToString } from 'react-dom/server'
import { QueryClient, QueryClientProvider } from '@tanstack/react-query'
import { RouterProvider } from '@tanstack/react-router'
import { createAppRouter } from './router.jsx'
import { resolvePageSeo } from './lib/seo.js'

export async function renderPage(url = '/', origin = '') {
  const queryClient = new QueryClient()
  const router = createAppRouter(url)
  await router.load()

  const appHtml = renderToString(
    <QueryClientProvider client={queryClient}>
      <RouterProvider router={router} />
    </QueryClientProvider>,
  )

  const seo = resolvePageSeo(url, origin)
  return { appHtml, seo }
}
