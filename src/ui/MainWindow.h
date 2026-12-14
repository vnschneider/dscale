#pragma once

#include "backend/DisplayBackend.h"
#include "core/ConfigManager.h"
#include "core/EventWatcher.h"
#include "core/ProfileManager.h"
#include "core/RollbackManager.h"
#include "tray/TrayManager.h"
#include "ui/MonitorCanvasWidget.h"

#include <DFrame>
#include <DLabel>
#include <DMainWindow>
#include <DPushButton>
#include <DSlider>
#include <DSpinBox>
#include <DSuggestButton>
#include <DSwitchButton>

#include <QComboBox>
#include <QJsonObject>
#include <QMap>
#include <vector>

namespace dscale {

class DdcBrightnessWidget;
class GlobalShortcut;
class UpdateNotice;

class MainWindow : public Dtk::Widget::DMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(DisplayBackend *backend,
                        ConfigManager *configManager,
                        ProfileManager *profileManager,
                        bool launchedAsAutostart = false,
                        QWidget *parent = nullptr);
    ~MainWindow() override;

    EventWatcher *eventWatcher() const { return eventWatcher_; }
    RollbackManager *rollbackManager() const { return rollbackManager_; }
    TrayManager *trayManager() const { return trayManager_; }
    MonitorCanvasWidget *monitorCanvas() const { return canvasWidget_; }

    const DisplaySnapshot &observedSnapshot() const { return observedSnapshot_; }
    QMap<QString, int> pendingScales() const { return pendingScales_; }
    bool hasPendingChanges() const;

    void requestExplicitQuit();
    void activateAndRaise();
    void enableUpdateChecks();
    QJsonObject handleIpcCommand(const QJsonObject &req);

Q_SIGNALS:
    void restartAfterUpdate(bool startInTray);

protected:
    void closeEvent(QCloseEvent *event) override;

private Q_SLOTS:
    void onSnapshotChanged(const dscale::DisplaySnapshot &snapshot,
                           dscale::DisplayChangeFlags changes,
                           bool externalChange);
    void onOutputSelected(const QString &outputName);
    void onProposedScaleEdited(int newPercent);
    void onDiscardPendingClicked();
    void onReset100Clicked();
    void onApplyPendingClicked();
    void onLoadProfileIntoPlanClicked();
    void onQuickSaveProfileClicked();
    void onOpenProfilesDialog();
    void onOpenSettingsDialog();
    void onRefreshDetection(bool hardwareProbe = true);

    void onTrayQuickScale(const QString &outputName, int scalePercent);
    void onApplyProfileById(const QString &profileId);
    void onHotplugAutoToggleChanged(bool enabled);
    void onPauseAutomationToggled(bool paused);

    void onTransactionConfirmed(const dscale::DisplaySnapshot &confirmedSnapshot);
    void onTransactionReverted(const QString &reason,
                               const dscale::DisplaySnapshot &restoredSnapshot);

private:
    void buildUi();
    void updateGlobalShortcut();
    void buildTitlebarMenu();
    void syncUiFromState();
    QString summarizeDisplayChange(const OutputState &current, const CrtcOperation &proposed) const;
    void syncSelectedMonitorControls();
    void proposeVideoMode(uint64_t modeId);
    void populateProfilesCombo();
    void executeScaleTransactionWithModal(const QMap<QString, int> &targetScales,
                                          const QString &profileId = QString(),
                                          const LayoutDraft &layout = {});
    void maybeRunStartupOrHotplugAutomation(bool isInitialStartup);

    DisplayBackend *backend_{nullptr};
    ConfigManager *configManager_{nullptr};
    ProfileManager *profileManager_{nullptr};
    EventWatcher *eventWatcher_{nullptr};
    RollbackManager *rollbackManager_{nullptr};
    TrayManager *trayManager_{nullptr};

    DisplaySnapshot observedSnapshot_;
    QMap<QString, int> pendingScales_;
    LayoutDraft pendingLayout_;
    Dtk::Widget::DLabel *layoutHint_{nullptr};
    QString selectedOutputName_;
    QString pendingProfileId_;
    QString lastAutoHandledTopologySig_;
    bool quittingExplicitly_{false};
    bool updatingControls_{false};

    // UI widgets
    Dtk::Widget::DLabel *sessionBadgeLabel_{nullptr};
    Dtk::Widget::DFrame *warningBannerFrame_{nullptr};
    Dtk::Widget::DLabel *warningBannerLabel_{nullptr};
    MonitorCanvasWidget *canvasWidget_{nullptr};

    Dtk::Widget::DLabel *monitorTitleLabel_{nullptr};
    Dtk::Widget::DLabel *monitorSpecsLabel_{nullptr};
    Dtk::Widget::DLabel *monitorAlertLabel_{nullptr};
    Dtk::Widget::DLabel *currentScaleValueLabel_{nullptr};
    Dtk::Widget::DLabel *projectedAreaLabel_{nullptr};
    Dtk::Widget::DLabel *pendingSummaryLabel_{nullptr};
    Dtk::Widget::DSpinBox *scaleSpinBox_{nullptr};
    Dtk::Widget::DSlider *scaleSlider_{nullptr};
    std::vector<Dtk::Widget::DPushButton *> presetButtons_;

    QComboBox *profilesCombo_{nullptr};
    QComboBox *resolutionCombo_{nullptr};
    QComboBox *refreshRateCombo_{nullptr};
    DdcBrightnessWidget *brightness_{nullptr};
    GlobalShortcut *shortcut_{nullptr};
    UpdateNotice *updates_{nullptr};
    Dtk::Widget::DPushButton *btnLoadProfile_{nullptr};
    Dtk::Widget::DSwitchButton *swAutoHotplug_{nullptr};

    Dtk::Widget::DPushButton *btnReset100_{nullptr};
    Dtk::Widget::DPushButton *btnDiscard_{nullptr};
    Dtk::Widget::DSuggestButton *btnApply_{nullptr};
};

} // namespace dscale
