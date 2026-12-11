#pragma once

#include "core/Types.h"

namespace dscale {

class MonitorManager {
public:
    // Enriches raw snapshot outputs with persistentMonitorId, duplicate EDID ambiguity
    // flags, and mirroring / shared-CRTC relationships.
    static void enrichInventory(DisplaySnapshot &snapshot);

    // Matches a saved monitor identifier against connected outputs.
    // Returns nullptr if missing or ambiguous (sets isAmbiguous = true when ambiguous).
    static const OutputState *matchMonitor(const DisplaySnapshot &snapshot,
                                           const QString &persistentId,
                                           const QString &preferredConnector,
                                           bool *isAmbiguous = nullptr);
};

} // namespace dscale
