#pragma once

#include "core/ConfigManager.h"
#include "core/ProfileManager.h"

#include <DDialog>
#include <DSwitchButton>

namespace dscale {

class UpdateNotice;

class SettingsDialog : public Dtk::Widget::DDialog {
    Q_OBJECT

public:
    explicit SettingsDialog(ConfigManager *configManager,
                            ProfileManager *profileManager,
                            const DisplaySnapshot &currentSnapshot,
                            bool trayAvailable,
                            QWidget *parent = nullptr,
                            UpdateNotice *updates = nullptr);

Q_SIGNALS:
    void settingsSaved(const dscale::AppSettings &newSettings);
    void profilesUpdated();

private Q_SLOTS:
    void onSaveClicked();
    void onImportLegacyPocClicked();

private:
    QWidget *buildContentWidget();

    ConfigManager *configManager_{nullptr};
    ProfileManager *profileManager_{nullptr};
    DisplaySnapshot currentSnapshot_;
    bool trayAvailable_{false};
    UpdateNotice *updates_{nullptr};

    Dtk::Widget::DSwitchButton *swStartWithSession_{nullptr};
    Dtk::Widget::DSwitchButton *swStartMinimized_{nullptr};
    Dtk::Widget::DSwitchButton *swShortcut_{nullptr};
    Dtk::Widget::DSwitchButton *swAutoCheckUpdates_{nullptr};
    Dtk::Widget::DSwitchButton *swCloseToTray_{nullptr};
    Dtk::Widget::DSwitchButton *swRestoreOnStartup_{nullptr};
    Dtk::Widget::DSwitchButton *swAutoHotplug_{nullptr};
    Dtk::Widget::DSwitchButton *swPromptNewTopology_{nullptr};
};

} // namespace dscale
