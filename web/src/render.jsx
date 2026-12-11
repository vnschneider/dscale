import React from 'react'
import { renderToString } from 'react-dom/server'
import { defaultThemeSlug, themes } from './astryx-themes.js'
import { Showcase } from './Showcase.jsx'

export function render(lang, origin) {
  return renderToString(<Showcase lang={lang} origin={origin} pageTheme={themes[defaultThemeSlug]} />)
}
