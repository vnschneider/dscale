#pragma once

#include "core/ConfigManager.h"
#include "core/ProfileManager.h"
#include "core/Types.h"

#include <QMenu>
#include <QObject>
#include <QSystemTrayIcon>
#include <memory>

namespace dscale {

class TrayManager : public QObject {
    Q_OBJECT

public:
    explicit TrayManager(QObject *parent = nullptr);
    ~TrayManager() override;

    bool isTrayAvailable() const;
    void show();
    void hide();

    void updateState(const DisplaySnapshot &snapshot,
                     const std::vector<ScaleProfile> &profiles,
                     const AppSettings &settings);

Q_SIGNALS:
    void toggleMainWindowRequested();
    void customizeOutputRequested(const QString &outputName);
    void quickScaleRequested(const QString &outputName, int scalePercent);
    void applyProfileRequested(const QString &profileId);
    void resetAllTo100Requested();
    void pauseAutomationToggled(bool paused);
    void refreshDetectionRequested();
    void openSettingsRequested();
    void quitRequested();

private Q_SLOTS:
    void updateThemeIcon();
    void onTrayActivated(QSystemTrayIcon::ActivationReason reason);

private:
    QSystemTrayIcon *trayIcon_{nullptr};
    std::unique_ptr<QMenu> trayMenu_;
};

} // namespace dscale
