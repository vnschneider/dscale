import { defineConfig } from 'vite'
import react from '@vitejs/plugin-react'
import tailwindcss from '@tailwindcss/vite'
import mdx from '@mdx-js/rollup'
import remarkGfm from 'remark-gfm'
import remarkFrontmatter from 'remark-frontmatter'
import remarkMdxFrontmatter from 'remark-mdx-frontmatter'
import rehypeSlug from 'rehype-slug'
import rehypeShiki from '@shikijs/rehype'

export default defineConfig({
  plugins: [
    tailwindcss(),
    {
      enforce: 'pre',
      ...mdx({
        include: /\.mdx$/,
        remarkPlugins: [
          remarkGfm,
          remarkFrontmatter,
          [remarkMdxFrontmatter, { name: 'frontmatter' }],
        ],
        rehypePlugins: [
          rehypeSlug,
          [
            rehypeShiki,
            {
              themes: {
                dark: 'github-dark-default',
                light: 'github-light-default',
              },
              defaultColor: false,
            },
          ],
        ],
      }),
    },
    react({ include: /\.(jsx|js|mdx|tsx|ts)$/ }),
  ],
  build: {
    rolldownOptions: {
      output: {
        manualChunks(id) {
          if (id.includes('/content/docs/br/')) return 'wiki-br'
          if (id.includes('/content/docs/us/')) return 'wiki-us'
          if (id.includes('/content/docs/cn/')) return 'wiki-cn'
          if (id.includes('node_modules/@tanstack/')) return 'vendor-tanstack'
          if (id.includes('node_modules/react')) return 'vendor-react'
        },
      },
    },
  },
})
