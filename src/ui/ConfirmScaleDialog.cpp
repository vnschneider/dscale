#include "ui/ConfirmScaleDialog.h"

#include "core/RollbackManager.h"

#include <QCloseEvent>
#include <QIcon>
#include <QTimer>

DWIDGET_USE_NAMESPACE

namespace dscale {

ConfirmScaleDialog::ConfirmScaleDialog(RollbackManager *rollbackManager,
                                       const QStringList &warnings,
                                       QWidget *parent)
    : DDialog(parent), rollback_(rollbackManager) {
    setWindowModality(Qt::ApplicationModal);
    setWindowFlag(Qt::WindowStaysOnTopHint, true);
    setMinimumWidth(440);
    setIcon(QIcon(QStringLiteral(":/icons/app.svg")));
    setTitle(tr("Confirmar nova escala de exibição"));
    setWordWrapMessage(true);
    setOnButtonClickedClose(false);

    if (!warnings.isEmpty()) {
        warningHeader_ = warnings.join(QLatin1Char('\n')) + QStringLiteral("\n\n");
    }

    addButton(tr("Reverter agora"), true, DDialog::ButtonNormal);
    addButton(tr("Manter configuração"), false, DDialog::ButtonRecommend);

    updateCountdownText(rollback_ ? rollback_->remainingSeconds() : kConfirmationTimeoutSeconds);

    connect(this, &DDialog::buttonClicked, this, &ConfirmScaleDialog::onDialogButtonClicked);

    if (rollback_) {
        connect(rollback_,
                &RollbackManager::countdownTick,
                this,
                &ConfirmScaleDialog::updateCountdownText);
        connect(rollback_, &RollbackManager::transactionConfirmed, this, [this]() {
            decisionSent_ = true;
            if (isVisible()) {
                accept();
            }
        });
        connect(rollback_, &RollbackManager::transactionReverted, this, [this]() {
            decisionSent_ = true;
            if (isVisible()) {
                DDialog::reject();
            }
        });
    }

    // Re-center and focus after KWin/X11 processes the new framebuffer geometry
    QTimer::singleShot(60, this, [this]() {
        moveToCenter();
        raise();
        activateWindow();
    });
}

void ConfirmScaleDialog::updateCountdownText(int remainingSeconds) {
    setMessage(warningHeader_ +
               tr("Deseja manter esta configuração de escala?\n"
                  "A configuração anterior será restaurada automaticamente em %1 s.")
                   .arg(std::max(0, remainingSeconds)));
}

void ConfirmScaleDialog::onDialogButtonClicked(int index, const QString & /*text*/) {
    if (decisionSent_ || !rollback_) {
        close();
        return;
    }
    decisionSent_ = true;
    if (index == 1) {
        rollback_->confirmTransaction();
        accept();
    } else {
        rollback_->revertTransaction(tr("Revertido manualmente pelo usuário."));
        DDialog::reject();
    }
}

void ConfirmScaleDialog::closeEvent(QCloseEvent *event) {
    if (!decisionSent_ && rollback_ && rollback_->isTransactionActive()) {
        decisionSent_ = true;
        rollback_->revertTransaction(tr("Janela de confirmação fechada; configuração revertida."));
    }
    DDialog::closeEvent(event);
}

void ConfirmScaleDialog::reject() {
    if (!decisionSent_ && rollback_ && rollback_->isTransactionActive()) {
        decisionSent_ = true;
        rollback_->revertTransaction(tr("Cancelado via teclado (Esc); configuração revertida."));
    }
    DDialog::reject();
}

} // namespace dscale
