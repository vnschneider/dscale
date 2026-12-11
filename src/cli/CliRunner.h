#pragma once

#include "backend/DisplayBackend.h"
#include <QStringList>

namespace dscale {

enum class CliDispatchMode {
    HandledExit, // CLI command completed; exit with exitCode
    LaunchGui    // Launch desktop DTK GUI (normal, --tray, or --autostart)
};

struct CliOutcome {
    CliDispatchMode mode{CliDispatchMode::LaunchGui};
    int exitCode{0};
    bool startMinimizedInTray{false};
    bool isAutostartLaunch{false};
};

class CliRunner {
public:
    // Inspects argv quickly before creating DApplication so read-only / headless CLI invocations
    // work even over SSH (DISPLAY=:0 or headless) without creating any GUI window.
    static bool isHeadlessCliInvocation(const QStringList &args);

    static CliOutcome execute(const QStringList &args,
                              DisplayBackend *backendOverride = nullptr,
                              const QString &configDirOverride = QString(),
                              const QString &stateDirOverride = QString());

    static QString helpText();
};

} // namespace dscale
