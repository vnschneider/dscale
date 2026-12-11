import React from 'react'
import { hydrateRoot } from 'react-dom/client'
import { themes, defaultThemeSlug } from './astryx-themes.js'
import { Showcase } from './Showcase.jsx'

const root = document.getElementById('showcase')
hydrateRoot(root, <Showcase lang={document.documentElement.lang} origin={root.dataset.origin} pageTheme={themes[defaultThemeSlug]} />)
