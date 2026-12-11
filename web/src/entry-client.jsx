import React from 'react'
import { createRoot, hydrateRoot } from 'react-dom/client'
import { QueryClient, QueryClientProvider } from '@tanstack/react-query'
import { RouterProvider } from '@tanstack/react-router'
import { createAppRouter } from './router.jsx'
import './styles/app.css'

const queryClient = new QueryClient()
const router = createAppRouter()

function ClientApp() {
  return (
    <QueryClientProvider client={queryClient}>
      <RouterProvider router={router} />
    </QueryClientProvider>
  )
}

async function mount() {
  await router.load()
  const container = document.getElementById('app')
  if (container.hasChildNodes()) {
    hydrateRoot(container, <ClientApp />)
  } else {
    createRoot(container).render(<ClientApp />)
  }
}

mount()
