#pragma once

#include "core/Types.h"
#include <QMap>

namespace dscale {

struct PlanOutcome {
    ResultStatus status;
    ApplyPlan plan;
};

class LayoutManager {
public:
    // Builds a validated ApplyPlan for the requested per-output scale percentages.
    // Unmentioned active outputs preserve their current scale/matrix untouched.
    // Disconnected or inactive outputs are never activated or modified.
    // If allowOverwriteCustomMatrix is false, modifying an output currently using a
    // non-uniform/custom matrix fails unless explicitly requested in requestedScales
    // with allowOverwriteCustomMatrix == true.
    static PlanOutcome buildScalePlan(const DisplaySnapshot &current,
                                      const QMap<QString, int> &requestedScalesByOutputName,
                                      bool allowOverwriteCustomMatrix = true);

    // Builds a safe rollback plan from a captured snapshot reconciled against the
    // currently observed live display snapshot (handling hotplug mid-confirmation safely:
    // never writing to disconnected outputs, never disabling all screens, and rebuilding
    // non-overlapping layout if topology changed).
    static PlanOutcome buildSafeRollbackPlan(const DisplaySnapshot &savedSnapshot,
                                             const DisplaySnapshot &liveSnapshot);
};

} // namespace dscale
