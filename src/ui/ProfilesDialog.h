#pragma once

#include "core/ProfileManager.h"

#include <DDialog>
#include <DLabel>
#include <DPushButton>
#include <QCheckBox>
#include <QListWidget>

namespace dscale {

class ProfilesDialog : public Dtk::Widget::DDialog {
    Q_OBJECT

public:
    explicit ProfilesDialog(ProfileManager *profileManager,
                            const DisplaySnapshot &currentSnapshot,
                            QWidget *parent = nullptr);

Q_SIGNALS:
    void profilesChanged();
    void applyProfileRequested(const QString &profileId);

private Q_SLOTS:
    void refreshList(const QString &selectId = QString());
    void onSelectionChanged();
    void onCreateFromCurrent();
    void onRenameSelected();
    void onDuplicateSelected();
    void onDeleteSelected();
    void onExportSelected();
    void onImportFromFile();
    void onAutoTopologyToggled(bool checked);
    void onApplySelected();

private:
    QString selectedProfileId() const;

    ProfileManager *profileManager_{nullptr};
    DisplaySnapshot currentSnapshot_;

    QListWidget *listWidget_{nullptr};
    Dtk::Widget::DLabel *detailsLabel_{nullptr};
    QCheckBox *chkAutoApplyTopology_{nullptr};
    Dtk::Widget::DPushButton *btnApply_{nullptr};
    Dtk::Widget::DPushButton *btnRename_{nullptr};
    Dtk::Widget::DPushButton *btnDuplicate_{nullptr};
    Dtk::Widget::DPushButton *btnDelete_{nullptr};
    Dtk::Widget::DPushButton *btnExport_{nullptr};
    bool updatingUi_{false};
};

} // namespace dscale
