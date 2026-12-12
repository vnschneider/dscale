import BrOverview from '../../content/docs/br/overview.mdx'
import BrGettingStarted from '../../content/docs/br/getting-started.mdx'
import BrDesktopGuide from '../../content/docs/br/desktop-guide.mdx'
import BrCliReference from '../../content/docs/br/cli-reference.mdx'
import BrSafetyRecovery from '../../content/docs/br/safety-and-recovery.mdx'
import BrInternals from '../../content/docs/br/internals.mdx'

import UsOverview from '../../content/docs/us/overview.mdx'
import UsGettingStarted from '../../content/docs/us/getting-started.mdx'
import UsDesktopGuide from '../../content/docs/us/desktop-guide.mdx'
import UsCliReference from '../../content/docs/us/cli-reference.mdx'
import UsSafetyRecovery from '../../content/docs/us/safety-and-recovery.mdx'
import UsInternals from '../../content/docs/us/internals.mdx'

import CnOverview from '../../content/docs/cn/overview.mdx'
import CnGettingStarted from '../../content/docs/cn/getting-started.mdx'
import CnDesktopGuide from '../../content/docs/cn/desktop-guide.mdx'
import CnCliReference from '../../content/docs/cn/cli-reference.mdx'
import CnSafetyRecovery from '../../content/docs/cn/safety-and-recovery.mdx'
import CnInternals from '../../content/docs/cn/internals.mdx'

export const MDX_COMPONENTS_BY_LOCALE = {
  br: {
    overview: BrOverview,
    'getting-started': BrGettingStarted,
    'desktop-guide': BrDesktopGuide,
    'cli-reference': BrCliReference,
    'safety-and-recovery': BrSafetyRecovery,
    internals: BrInternals,
  },
  us: {
    overview: UsOverview,
    'getting-started': UsGettingStarted,
    'desktop-guide': UsDesktopGuide,
    'cli-reference': UsCliReference,
    'safety-and-recovery': UsSafetyRecovery,
    internals: UsInternals,
  },
  cn: {
    overview: CnOverview,
    'getting-started': CnGettingStarted,
    'desktop-guide': CnDesktopGuide,
    'cli-reference': CnCliReference,
    'safety-and-recovery': CnSafetyRecovery,
    internals: CnInternals,
  },
}
