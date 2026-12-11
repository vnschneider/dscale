#pragma once

#include <DDialog>

namespace dscale {

class RollbackManager;

class ConfirmScaleDialog : public Dtk::Widget::DDialog {
    Q_OBJECT

public:
    explicit ConfirmScaleDialog(RollbackManager *rollbackManager,
                                const QStringList &warnings = {},
                                QWidget *parent = nullptr);

public Q_SLOTS:
    void reject() override;

protected:
    void closeEvent(QCloseEvent *event) override;

private Q_SLOTS:
    void updateCountdownText(int remainingSeconds);
    void onDialogButtonClicked(int index, const QString &text);

private:
    RollbackManager *rollback_{nullptr};
    QString warningHeader_;
    bool decisionSent_{false};
};

} // namespace dscale
