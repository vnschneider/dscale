#include "ui/SettingsDialog.h"
#include "ui/UpdateNotice.h"

#include <DFrame>
#include <DLabel>
#include <DPaletteHelper>
#include <DPushButton>
#include <DFontSizeManager>

#include <QHBoxLayout>
#include <QCoreApplication>
#include <QPushButton>
#include <QVBoxLayout>

DGUI_USE_NAMESPACE
DWIDGET_USE_NAMESPACE

namespace dscale {

namespace {

DFrame *makeSettingSwitchRow(const QString &title,
                             const QString &subtitle,
                             bool checked,
                             DSwitchButton **switchOut,
                             QWidget *parent) {
    auto *card = new DFrame(parent);
    card->setFrameRounded(true);
    card->setBackgroundRole(DPalette::ItemBackground);

    auto *row = new QHBoxLayout(card);
    row->setContentsMargins(14, 10, 14, 10);
    row->setSpacing(12);

    auto *textCol = new QVBoxLayout();
    textCol->setSpacing(2);

    auto *lblTitle = new DLabel(title, card);
    DFontSizeManager::instance()->bind(lblTitle, DFontSizeManager::T6, QFont::Medium);
    textCol->addWidget(lblTitle);

    if (!subtitle.isEmpty()) {
        auto *lblSub = new DLabel(subtitle, card);
        lblSub->setWordWrap(true);
        lblSub->setForegroundRole(DPalette::TextTips);
        DFontSizeManager::instance()->bind(lblSub, DFontSizeManager::T8);
        textCol->addWidget(lblSub);
    }

    auto *sw = new DSwitchButton(card);
    sw->setChecked(checked);
    sw->setAccessibleName(title);
    *switchOut = sw;

    row->addLayout(textCol, 1);
    row->addWidget(sw, 0, Qt::AlignVCenter);
    return card;
}

} // namespace

SettingsDialog::SettingsDialog(ConfigManager *configManager,
                               ProfileManager *profileManager,
                               const DisplaySnapshot &currentSnapshot,
                               bool trayAvailable,
                                QWidget *parent,
                                UpdateNotice *updates)
    : DDialog(parent),
      configManager_(configManager),
      profileManager_(profileManager),
      currentSnapshot_(currentSnapshot),
      trayAvailable_(trayAvailable),
      updates_(updates) {
    setIcon(QIcon(QStringLiteral(":/icons/app.svg")));
    setTitle(tr("Preferências e integração com a sessão"));
    setMinimumWidth(520);
    setOnButtonClickedClose(false);

    addContent(buildContentWidget());
    addSpacing(6);

    addButton(tr("Cancelar"), false, DDialog::ButtonNormal);
    addButton(tr("Salvar preferências"), true, DDialog::ButtonRecommend);

    connect(this, &DDialog::buttonClicked, this, [this](int index, const QString &) {
        if (index == 1) {
            onSaveClicked();
        } else {
            reject();
        }
    });
}

QWidget *SettingsDialog::buildContentWidget() {
    auto *container = new QWidget(this);
    auto *vbox = new QVBoxLayout(container);
    vbox->setContentsMargins(4, 6, 4, 4);
    vbox->setSpacing(8);

    const AppSettings &s = configManager_->settings();
    if (updates_) {
        auto *versionRow = new QHBoxLayout();
        auto *version = new DLabel(tr("Versão instalada: %1").arg(QCoreApplication::applicationVersion()), container);
        auto *check = new QPushButton(tr("Procurar atualizações agora"), container);
        versionRow->addWidget(version, 1);
        versionRow->addWidget(check);
        vbox->addLayout(versionRow);
        auto *status = new DLabel(container);
        status->setWordWrap(true);
        vbox->addWidget(status);
        const auto syncCheck = [check, status, updates = updates_] {
            check->setEnabled(!updates->isChecking());
            status->setText(updates->checkStatus());
            status->setVisible(!status->text().isEmpty());
        };
        connect(updates_, &UpdateNotice::checkStatusChanged, this, syncCheck);
        connect(check, &QPushButton::clicked, updates_, &UpdateNotice::checkNow);
        syncCheck();
        auto *automatic = makeSettingSwitchRow(
            tr("Verificar atualizações automaticamente"),
            tr("Consulta novas versões enquanto o DScale estiver aberto. A instalação sempre pede confirmação."),
            s.autoCheckUpdates, &swAutoCheckUpdates_, container);
        swAutoCheckUpdates_->setAccessibleName(tr("Verificar atualizações automaticamente"));
        vbox->addWidget(automatic);
    }
    vbox->addWidget(makeSettingSwitchRow(
        tr("Mostrar DScale com Ctrl+Shift+F12"),
        tr("Atalho global enquanto o DScale estiver aberto na sessão X11."),
        s.globalShortcutEnabled, &swShortcut_, container));

    vbox->addWidget(makeSettingSwitchRow(
        tr("Iniciar o DScale com a sessão do Deepin"),
        tr("Cria atalho XDG Autostart do usuário (sem daemon root). Iniciar o aplicativo é independente de aplicar escalas."),
        s.startWithSession,
        &swStartWithSession_,
        container));

    vbox->addWidget(makeSettingSwitchRow(
        tr("Iniciar minimizado na bandeja"),
        trayAvailable_
            ? tr("Mantém o ícone rápido na área de notificação ao entrar na sessão.")
            : tr("Bandeja do sistema não detectada no momento: a janela será mantida visível com segurança."),
        s.startMinimized,
        &swStartMinimized_,
        container));

    DFrame *closeRow = makeSettingSwitchRow(
        tr("Fechar janela principal para a bandeja"),
        tr("Permite continuar alternando escalas pelo ícone da bandeja ao fechar a janela."),
        s.closeToTray,
        &swCloseToTray_,
        container);
    if (!trayAvailable_) {
        swCloseToTray_->setEnabled(false);
    }
    vbox->addWidget(closeRow);

    vbox->addWidget(makeSettingSwitchRow(
        tr("Restaurar último estado confirmado ao iniciar"),
        tr("Padrão conservador desligado. Quando ativo, reaplica escalas confirmadas se os monitores conhecidos estiverem conectados."),
        s.restoreLastConfirmedOnStartup,
        &swRestoreOnStartup_,
        container));

    vbox->addWidget(makeSettingSwitchRow(
        tr("Reaplicar perfis automaticamente em hotplug"),
        tr("Padrão conservador desligado. Aplica perfis associados ao conectar ou desconectar monitores identificados por EDID."),
        s.autoApplyProfilesOnHotplug,
        &swAutoHotplug_,
        container));

    vbox->addWidget(makeSettingSwitchRow(
        tr("Solicitar confirmação para novas combinações de telas"),
        tr("Evita alterações inesperadas quando um monitor desconhecido ou ambíguo for conectado."),
        s.promptOnNewTopology,
        &swPromptNewTopology_,
        container));

    // Non-destructive opt-in legacy PoC import card (only shown when legacy PoC file is detected)
    const LegacyPocInspection poc = ProfileManager::inspectLegacyPoc();
    if (poc.found && poc.valid) {
        auto *pocCard = new DFrame(container);
        pocCard->setFrameRounded(true);
        pocCard->setBackgroundRole(DPalette::ItemBackground);

        auto *pocLayout = new QHBoxLayout(pocCard);
        pocLayout->setContentsMargins(14, 10, 14, 10);
        pocLayout->setSpacing(12);

        auto *pocTexts = new QVBoxLayout();
        auto *pocTitle = new DLabel(tr("Prova de conceito anterior detectada"), pocCard);
        DFontSizeManager::instance()->bind(pocTitle, DFontSizeManager::T6, QFont::Medium);
        auto *pocSub = new DLabel(
            tr("Encontrado ~/.config/deepin-display-scale.json (%1). A instalação anterior será preservada intacta.")
                .arg(poc.summary),
            pocCard);
        pocSub->setWordWrap(true);
        pocSub->setForegroundRole(DPalette::TextTips);
        DFontSizeManager::instance()->bind(pocSub, DFontSizeManager::T8);
        pocTexts->addWidget(pocTitle);
        pocTexts->addWidget(pocSub);

        auto *btnImportPoc = new DPushButton(tr("Importar como perfil"), pocCard);
        connect(btnImportPoc,
                &QPushButton::clicked,
                this,
                &SettingsDialog::onImportLegacyPocClicked);

        pocLayout->addLayout(pocTexts, 1);
        pocLayout->addWidget(btnImportPoc, 0, Qt::AlignVCenter);
        vbox->addWidget(pocCard);
    }

    return container;
}

void SettingsDialog::onImportLegacyPocClicked() {
    QString importedId;
    const ResultStatus res =
        profileManager_->importLegacyPocProfile(currentSnapshot_, QString(), &importedId);
    DDialog notice(this);
    notice.setIcon(QIcon(QStringLiteral(":/icons/app.svg")));
    if (res.ok()) {
        notice.setTitle(tr("Perfil importado com sucesso"));
        notice.setMessage(tr(
            "As escalas da versão anterior foram salvas como um novo perfil no DScale, sem alterar os arquivos antigos."));
        Q_EMIT profilesUpdated();
    } else {
        notice.setTitle(tr("Não foi possível importar"));
        notice.setMessage(res.message);
    }
    notice.addButton(tr("OK"), true, DDialog::ButtonRecommend);
    notice.exec();
}

void SettingsDialog::onSaveClicked() {
    AppSettings updated = configManager_->settings();
    updated.startWithSession = swStartWithSession_->isChecked();
    updated.startMinimized = swStartMinimized_->isChecked();
    updated.globalShortcutEnabled = swShortcut_->isChecked();
    if (swAutoCheckUpdates_) updated.autoCheckUpdates = swAutoCheckUpdates_->isChecked();
    updated.closeToTray = swCloseToTray_->isChecked();
    updated.restoreLastConfirmedOnStartup = swRestoreOnStartup_->isChecked();
    updated.autoApplyProfilesOnHotplug = swAutoHotplug_->isChecked();
    updated.promptOnNewTopology = swPromptNewTopology_->isChecked();

    const ResultStatus res = configManager_->save(updated);
    if (!res.ok()) {
        DDialog errDlg(tr("Erro ao salvar preferências"), res.message, this);
        errDlg.addButton(tr("OK"), true, DDialog::ButtonWarning);
        errDlg.exec();
        return;
    }

    Q_EMIT settingsSaved(updated);
    accept();
}

} // namespace dscale
