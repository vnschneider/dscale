#include "ui/InstalledUpdate.h"

#include <QDir>

namespace dscale {

InstalledUpdate::InstalledUpdate(const QString &databaseDirectory, QObject *parent)
    : QObject(parent), directory_(databaseDirectory) {
    debounce_.setSingleShot(true);
    debounce_.setInterval(250);
    connect(&watcher_, &QFileSystemWatcher::directoryChanged, this, [this] { debounce_.start(); });
    connect(&watcher_, &QFileSystemWatcher::fileChanged, this, [this] { debounce_.start(); });
    connect(&debounce_, &QTimer::timeout, this, [this] {
        if (query_.state() != QProcess::NotRunning) {
            debounce_.start();
            return;
        }
        // dpkg replaces the status file; its parent directory remains watched.
        const QString statusPath = QDir(directory_).filePath(QStringLiteral("status"));
        if (!watcher_.files().contains(statusPath)) watcher_.addPath(statusPath);
        queriedVersion_ = expectedVersion_;
        query_.start(QStringLiteral("/usr/bin/dpkg-query"), {
            QStringLiteral("--admindir=") + directory_, QStringLiteral("-W"),
            QStringLiteral("-f=${db:Status-Status}\\t${Version}"), QStringLiteral("dscale")});
    });
    connect(&query_, &QProcess::finished, this, [this](int code, QProcess::ExitStatus status) {
        const auto result = query_.readAllStandardOutput().trimmed();
        if (code != 0 || status != QProcess::NormalExit || queriedVersion_ != expectedVersion_ ||
            result != "installed\t" + expectedVersion_.toUtf8()) return;
        debounce_.stop();
        watcher_.removePaths(watcher_.directories() + watcher_.files());
        Q_EMIT installed();
    });
}

bool InstalledUpdate::watchVersion(const QString &version) {
    if (version.isEmpty() || (!watcher_.directories().contains(directory_) && !watcher_.addPath(directory_)))
        return false;
    expectedVersion_ = version;
    debounce_.start();
    return true;
}

} // namespace dscale
