import i18next from 'i18next'
import pt from './locales/pt-BR.json' with { type: 'json' }
import en from './locales/en.json' with { type: 'json' }
import zh from './locales/zh-CN.json' with { type: 'json' }

const i18n = i18next.createInstance()
await i18n.init({
  lng: 'pt-BR', fallbackLng: 'en', initAsync: false,
  resources: { 'pt-BR': { translation: pt }, en: { translation: en }, 'zh-CN': { translation: zh } },
})

export const translation = lang => i18n.getFixedT(lang)
