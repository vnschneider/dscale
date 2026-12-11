#include "ui/ProfilesDialog.h"

#include <DFontSizeManager>
#include <DFrame>
#include <DPaletteHelper>
#include <DSuggestButton>

#include <QFileDialog>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QVBoxLayout>

DGUI_USE_NAMESPACE
DWIDGET_USE_NAMESPACE

namespace dscale {

ProfilesDialog::ProfilesDialog(ProfileManager *profileManager,
                               const DisplaySnapshot &currentSnapshot,
                               QWidget *parent)
    : DDialog(parent), profileManager_(profileManager), currentSnapshot_(currentSnapshot) {
    setIcon(QIcon(QStringLiteral(":/icons/app.svg")));
    setTitle(tr("Gerenciar perfis de escala"));
    setMinimumSize(600, 440);

    auto *body = new QWidget(this);
    auto *mainLayout = new QVBoxLayout(body);
    mainLayout->setContentsMargins(4, 6, 4, 4);
    mainLayout->setSpacing(10);

    auto *splitRow = new QHBoxLayout();
    splitRow->setSpacing(12);

    listWidget_ = new QListWidget(body);
    listWidget_->setMinimumWidth(220);
    listWidget_->setAccessibleName(tr("Lista de perfis salvos"));
    splitRow->addWidget(listWidget_, 1);

    auto *rightCard = new DFrame(body);
    rightCard->setFrameRounded(true);
    rightCard->setBackgroundRole(DPalette::ItemBackground);
    auto *rightLayout = new QVBoxLayout(rightCard);
    rightLayout->setContentsMargins(14, 12, 14, 12);
    rightLayout->setSpacing(10);

    auto *lblHeader = new DLabel(tr("Detalhes do perfil selecionado"), rightCard);
    DFontSizeManager::instance()->bind(lblHeader, DFontSizeManager::T6, QFont::DemiBold);
    rightLayout->addWidget(lblHeader);

    detailsLabel_ = new DLabel(rightCard);
    detailsLabel_->setWordWrap(true);
    detailsLabel_->setForegroundRole(DPalette::TextTips);
    DFontSizeManager::instance()->bind(detailsLabel_, DFontSizeManager::T8);
    rightLayout->addWidget(detailsLabel_, 1);

    chkAutoApplyTopology_ =
        new QCheckBox(tr("Associar à combinação atual de telas (hotplug)"), rightCard);
    connect(chkAutoApplyTopology_,
            &QCheckBox::toggled,
            this,
            &ProfilesDialog::onAutoTopologyToggled);
    rightLayout->addWidget(chkAutoApplyTopology_);

    auto *actionGrid1 = new QHBoxLayout();
    btnRename_ = new DPushButton(tr("Renomear"), rightCard);
    btnDuplicate_ = new DPushButton(tr("Duplicar"), rightCard);
    btnDelete_ = new DPushButton(tr("Excluir"), rightCard);
    actionGrid1->addWidget(btnRename_);
    actionGrid1->addWidget(btnDuplicate_);
    actionGrid1->addWidget(btnDelete_);
    rightLayout->addLayout(actionGrid1);

    auto *actionGrid2 = new QHBoxLayout();
    btnExport_ = new DPushButton(tr("Exportar JSON…"), rightCard);
    btnApply_ = new DPushButton(tr("Aplicar perfil"), rightCard);
    actionGrid2->addWidget(btnExport_);
    actionGrid2->addWidget(btnApply_);
    rightLayout->addLayout(actionGrid2);

    splitRow->addWidget(rightCard, 1);
    mainLayout->addLayout(splitRow, 1);

    auto *bottomRow = new QHBoxLayout();
    auto *btnNewFromCurrent =
        new DSuggestButton(tr("+ Novo perfil da tela atual"), body);
    auto *btnImport = new DPushButton(tr("Importar JSON…"), body);
    bottomRow->addWidget(btnNewFromCurrent);
    bottomRow->addWidget(btnImport);
    bottomRow->addStretch(1);
    mainLayout->addLayout(bottomRow);

    addContent(body);
    addButton(tr("Fechar"), true, DDialog::ButtonNormal);

    connect(listWidget_,
            &QListWidget::currentRowChanged,
            this,
            [this](int) { onSelectionChanged(); });
    connect(btnNewFromCurrent, &QPushButton::clicked, this, &ProfilesDialog::onCreateFromCurrent);
    connect(btnImport, &QPushButton::clicked, this, &ProfilesDialog::onImportFromFile);
    connect(btnRename_, &QPushButton::clicked, this, &ProfilesDialog::onRenameSelected);
    connect(btnDuplicate_, &QPushButton::clicked, this, &ProfilesDialog::onDuplicateSelected);
    connect(btnDelete_, &QPushButton::clicked, this, &ProfilesDialog::onDeleteSelected);
    connect(btnExport_, &QPushButton::clicked, this, &ProfilesDialog::onExportSelected);
    connect(btnApply_, &QPushButton::clicked, this, &ProfilesDialog::onApplySelected);

    refreshList();
}

QString ProfilesDialog::selectedProfileId() const {
    if (auto *item = listWidget_->currentItem()) {
        return item->data(Qt::UserRole).toString();
    }
    return {};
}

void ProfilesDialog::refreshList(const QString &selectId) {
    updatingUi_ = true;
    listWidget_->clear();
    int rowToSelect = 0;
    int idx = 0;
    for (const auto &p : profileManager_->profiles()) {
        QString label = p.name;
        if (p.autoApplyOnMatchingTopology) {
            label += QStringLiteral("  ⚡");
        }
        auto *item = new QListWidgetItem(label, listWidget_);
        item->setData(Qt::UserRole, p.id);
        if (!selectId.isEmpty() && p.id == selectId) {
            rowToSelect = idx;
        }
        ++idx;
    }
    updatingUi_ = false;

    if (listWidget_->count() > 0) {
        listWidget_->setCurrentRow(rowToSelect);
    }
    onSelectionChanged();
}

void ProfilesDialog::onSelectionChanged() {
    const QString id = selectedProfileId();
    const ScaleProfile *p = profileManager_->findById(id);
    const bool hasSelection = (p != nullptr);

    btnRename_->setEnabled(hasSelection);
    btnDuplicate_->setEnabled(hasSelection);
    btnDelete_->setEnabled(hasSelection && !p->builtInSuggested);
    btnExport_->setEnabled(hasSelection);
    btnApply_->setEnabled(hasSelection);
    chkAutoApplyTopology_->setEnabled(hasSelection);

    if (!p) {
        detailsLabel_->setText(tr("Selecione um perfil à esquerda."));
        return;
    }

    QStringList lines;
    lines << (p->builtInSuggested ? tr("Tipo: Perfil sugerido (opt-in)")
                                  : tr("Tipo: Perfil personalizado do usuário"));
    lines << QString();
    lines << tr("Escalas definidas:");
    for (const auto &e : p->entries) {
        const QString target =
            !e.displayLabel.isEmpty()
                ? e.displayLabel
                : (!e.preferredConnector.isEmpty() ? e.preferredConnector : tr("Monitor"));
        lines << QStringLiteral("  • %1 → %2%").arg(target).arg(e.scalePercent);
    }

    const ProfileResolution res = profileManager_->resolveForSnapshot(*p, currentSnapshot_);
    if (!res.missingMonitors.isEmpty()) {
        lines << QString();
        lines << tr("Ausentes agora: %1").arg(res.missingMonitors.join(QStringLiteral(", ")));
    }
    if (!res.ambiguousMonitors.isEmpty()) {
        lines << QString();
        lines << tr("Ambíguos (EDID duplicado): %1")
                     .arg(res.ambiguousMonitors.join(QStringLiteral(", ")));
    }

    detailsLabel_->setText(lines.join(QLatin1Char('\n')));

    updatingUi_ = true;
    const bool matchesCurrentTopo =
        p->autoApplyOnMatchingTopology &&
        p->associatedTopologySignature == currentSnapshot_.topologySignature();
    chkAutoApplyTopology_->setChecked(matchesCurrentTopo);
    updatingUi_ = false;
}

void ProfilesDialog::onCreateFromCurrent() {
    bool ok = false;
    const QString name = QInputDialog::getText(this,
                                               tr("Novo perfil"),
                                               tr("Nome para o perfil da configuração atual:"),
                                               QLineEdit::Normal,
                                               tr("Meu perfil"),
                                               &ok)
                             .trimmed();
    if (!ok || name.isEmpty()) {
        return;
    }

    ScaleProfile p = profileManager_->buildProfileFromSnapshot(name, currentSnapshot_, true);
    QString newId;
    const ResultStatus res = profileManager_->upsertProfile(std::move(p), &newId);
    if (!res.ok()) {
        DDialog err(tr("Não foi possível criar perfil"), res.message, this);
        err.addButton(tr("OK"), true, DDialog::ButtonWarning);
        err.exec();
        return;
    }
    Q_EMIT profilesChanged();
    refreshList(newId);
}

void ProfilesDialog::onRenameSelected() {
    const ScaleProfile *p = profileManager_->findById(selectedProfileId());
    if (!p) return;

    bool ok = false;
    const QString newName = QInputDialog::getText(this,
                                                  tr("Renomear perfil"),
                                                  tr("Novo nome do perfil:"),
                                                  QLineEdit::Normal,
                                                  p->name,
                                                  &ok)
                                .trimmed();
    if (!ok || newName.isEmpty() || newName == p->name) {
        return;
    }

    const QString id = p->id;
    const ResultStatus res = profileManager_->renameProfile(id, newName);
    if (!res.ok()) {
        DDialog err(tr("Erro ao renomear"), res.message, this);
        err.addButton(tr("OK"), true, DDialog::ButtonWarning);
        err.exec();
        return;
    }
    Q_EMIT profilesChanged();
    refreshList(id);
}

void ProfilesDialog::onDuplicateSelected() {
    const QString id = selectedProfileId();
    if (id.isEmpty()) return;
    QString newId;
    const ResultStatus res = profileManager_->duplicateProfile(id, &newId);
    if (res.ok()) {
        Q_EMIT profilesChanged();
        refreshList(newId);
    }
}

void ProfilesDialog::onDeleteSelected() {
    const ScaleProfile *p = profileManager_->findById(selectedProfileId());
    if (!p || p->builtInSuggested) return;

    DDialog confirm(tr("Excluir perfil"),
                    tr("Tem certeza de que deseja excluir o perfil '%1'?").arg(p->name),
                    this);
    confirm.addButton(tr("Cancelar"), true, DDialog::ButtonNormal);
    confirm.addButton(tr("Excluir"), false, DDialog::ButtonWarning);
    if (confirm.exec() == 1) {
        const QString id = p->id;
        if (profileManager_->removeProfile(id).ok()) {
            Q_EMIT profilesChanged();
            refreshList();
        }
    }
}

void ProfilesDialog::onExportSelected() {
    const ScaleProfile *p = profileManager_->findById(selectedProfileId());
    if (!p) return;

    const QString suggestedFile = p->name.toLower().simplified().replace(QLatin1Char(' '), QLatin1Char('-')) +
                                  QStringLiteral(".dscale.json");
    const QString path = QFileDialog::getSaveFileName(
        this,
        tr("Exportar perfil DScale"),
        suggestedFile,
        tr("Perfis DScale (*.json)"));
    if (path.isEmpty()) return;

    const ResultStatus res = profileManager_->exportProfileToFile(p->id, path);
    if (!res.ok()) {
        DDialog err(tr("Erro ao exportar"), res.message, this);
        err.addButton(tr("OK"), true, DDialog::ButtonWarning);
        err.exec();
    }
}

void ProfilesDialog::onImportFromFile() {
    const QString path = QFileDialog::getOpenFileName(
        this,
        tr("Importar perfil DScale"),
        QString(),
        tr("Perfis DScale (*.json)"));
    if (path.isEmpty()) return;

    QString importedId;
    const ResultStatus res = profileManager_->importProfileFromFile(path, &importedId);
    if (!res.ok()) {
        DDialog err(tr("Perfil rejeitado na validação"), res.message, this);
        err.addButton(tr("OK"), true, DDialog::ButtonWarning);
        err.exec();
        return;
    }

    Q_EMIT profilesChanged();
    refreshList(importedId);
}

void ProfilesDialog::onAutoTopologyToggled(bool checked) {
    if (updatingUi_) return;
    const ScaleProfile *orig = profileManager_->findById(selectedProfileId());
    if (!orig) return;

    ScaleProfile updated = *orig;
    updated.autoApplyOnMatchingTopology = checked;
    if (checked) {
        updated.associatedTopologySignature = currentSnapshot_.topologySignature();
    }
    const QString id = updated.id;
    if (profileManager_->upsertProfile(std::move(updated)).ok()) {
        Q_EMIT profilesChanged();
        refreshList(id);
    }
}

void ProfilesDialog::onApplySelected() {
    const QString id = selectedProfileId();
    if (!id.isEmpty()) {
        Q_EMIT applyProfileRequested(id);
        accept();
    }
}

} // namespace dscale
