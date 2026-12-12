import React from 'react'
import { renderToString } from 'react-dom/server'
import { QueryClient, QueryClientProvider } from '@tanstack/react-query'
import { RouterProvider } from '@tanstack/react-router'
import { createAppRouter } from './router.jsx'
import { resolvePageSeo } from './lib/seo.js'

export async function renderPage(url = '/', origin = '', ssrData = {}) {
  const queryClient = new QueryClient()

  if (ssrData?.githubSummary) {
    queryClient.setQueryData(['github-summary'], ssrData.githubSummary)
  }
  if (Array.isArray(ssrData?.supportTopics)) {
    queryClient.setQueryData(['support-topics', '', 'all', 'all'], ssrData.supportTopics)
  }
  if (Array.isArray(ssrData?.hardwareMatrix)) {
    queryClient.setQueryData(['hardware-matrix'], ssrData.hardwareMatrix)
  }
  if (ssrData?.topicDetail?.topic?.slug) {
    queryClient.setQueryData(
      ['support-topic', ssrData.topicDetail.topic.slug],
      ssrData.topicDetail,
    )
  }

  const router = createAppRouter(url)
  await router.load()

  const appHtml = renderToString(
    <QueryClientProvider client={queryClient}>
      <RouterProvider router={router} />
    </QueryClientProvider>,
  )

  const seo = resolvePageSeo(url, origin, ssrData)
  return { appHtml, seo }
}
