#pragma once

#include <QFileSystemWatcher>
#include <QProcess>
#include <QTimer>

namespace dscale {

class InstalledUpdate final : public QObject {
    Q_OBJECT
public:
    explicit InstalledUpdate(const QString &databaseDirectory, QObject *parent = nullptr);
    bool watchVersion(const QString &version);

Q_SIGNALS:
    void installed();

private:
    QFileSystemWatcher watcher_;
    QProcess query_;
    QTimer debounce_;
    QString directory_;
    QString expectedVersion_;
    QString queriedVersion_;
};

} // namespace dscale
