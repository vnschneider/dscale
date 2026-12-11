#include "tray/TrayManager.h"

#include <DGuiApplicationHelper>
#include <QAction>

static void ensureTrayQrcInitialized() {
    Q_INIT_RESOURCE(dscale);
}

DGUI_USE_NAMESPACE

namespace dscale {

TrayManager::TrayManager(QObject *parent)
    : QObject(parent),
      trayIcon_(new QSystemTrayIcon(this)),
      trayMenu_(std::make_unique<QMenu>()) {
    ensureTrayQrcInitialized();
    trayIcon_->setToolTip(tr("DScale — Suas telas. Sua escala."));
    trayIcon_->setContextMenu(trayMenu_.get());

    updateThemeIcon();

    connect(DGuiApplicationHelper::instance(),
            &DGuiApplicationHelper::themeTypeChanged,
            this,
            [this](DGuiApplicationHelper::ColorType) { updateThemeIcon(); });

    connect(trayIcon_,
            &QSystemTrayIcon::activated,
            this,
            &TrayManager::onTrayActivated);
}

TrayManager::~TrayManager() {
    if (trayIcon_) {
        trayIcon_->hide();
    }
}

bool TrayManager::isTrayAvailable() const {
    return QSystemTrayIcon::isSystemTrayAvailable();
}

void TrayManager::show() {
    if (isTrayAvailable()) {
        updateThemeIcon();
        trayIcon_->show();
    }
}

void TrayManager::hide() {
    trayIcon_->hide();
}

void TrayManager::updateThemeIcon() {
    const auto theme = DGuiApplicationHelper::instance()->themeType();
    const QString iconPath = (theme == DGuiApplicationHelper::LightType)
                                 ? QStringLiteral(":/icons/tray-light.svg")
                                 : QStringLiteral(":/icons/tray-dark.svg");
    QIcon ic(iconPath);
    if (ic.isNull()) {
        ic = QIcon(QStringLiteral(":/icons/app.svg"));
    }
    trayIcon_->setIcon(ic);
}

void TrayManager::onTrayActivated(QSystemTrayIcon::ActivationReason reason) {
    if (reason == QSystemTrayIcon::Trigger || reason == QSystemTrayIcon::DoubleClick) {
        Q_EMIT toggleMainWindowRequested();
    }
}

void TrayManager::updateState(const DisplaySnapshot &snapshot,
                              const std::vector<ScaleProfile> &profiles,
                              const AppSettings &settings) {
    trayMenu_->clear();

    QAction *headerAction = trayMenu_->addAction(
        QIcon(QStringLiteral(":/icons/app.svg")), tr("Abrir DScale"));
    connect(headerAction, &QAction::triggered, this, &TrayManager::toggleMainWindowRequested);
    trayMenu_->addSeparator();

    const QList<int> trayPresets = {80, 85, 90, 95, 100, 105, 110, 115, 120, 125, 150, 175, 200};
    const bool canModify = (snapshot.sessionKind == SessionKind::X11Native);

    for (const auto &out : snapshot.outputs) {
        if (!out.connected) continue;

        QString outTitle = out.name + QStringLiteral(" — ");
        if (!out.active) {
            outTitle += tr("Desativado");
        } else if (out.scaleInfo.kind == ScaleKind::UniformPercent) {
            outTitle += QStringLiteral("%1%").arg(out.scaleInfo.scalePercent);
        } else {
            outTitle += tr("Personalizada");
        }
        if (out.primary) {
            outTitle += QStringLiteral(" ★");
        }

        QMenu *outMenu = trayMenu_->addMenu(outTitle);
        if (!out.active || out.isMirrored || !canModify) {
            QAction *infoAct = outMenu->addAction(
                !out.active ? tr("Saída inativa")
                            : (out.isMirrored ? tr("Modo espelhado ativo") : tr("Somente leitura")));
            infoAct->setEnabled(false);
        } else {
            for (int pct : trayPresets) {
                QAction *pctAct = outMenu->addAction(QStringLiteral("%1%").arg(pct));
                pctAct->setCheckable(true);
                if (out.scaleInfo.kind == ScaleKind::UniformPercent &&
                    out.scaleInfo.scalePercent == pct) {
                    pctAct->setChecked(true);
                }
                const QString outName = out.name;
                connect(pctAct, &QAction::triggered, this, [this, outName, pct]() {
                    Q_EMIT quickScaleRequested(outName, pct);
                });
            }
            outMenu->addSeparator();
            const QString outName = out.name;
            QAction *customAct = outMenu->addAction(tr("Personalizar…"));
            connect(customAct, &QAction::triggered, this, [this, outName]() {
                Q_EMIT customizeOutputRequested(outName);
            });
        }
    }

    QMenu *profilesMenu = trayMenu_->addMenu(tr("Perfis"));
    profilesMenu->setEnabled(canModify && !profiles.empty());
    for (const auto &prof : profiles) {
        QAction *pAct = profilesMenu->addAction(prof.name);
        if (settings.lastConfirmedProfileId == prof.id) {
            pAct->setCheckable(true);
            pAct->setChecked(true);
        }
        const QString pid = prof.id;
        connect(pAct, &QAction::triggered, this, [this, pid]() {
            Q_EMIT applyProfileRequested(pid);
        });
    }

    trayMenu_->addSeparator();

    QAction *resetAct = trayMenu_->addAction(tr("Restaurar 100%"));
    resetAct->setEnabled(canModify);
    connect(resetAct, &QAction::triggered, this, &TrayManager::resetAllTo100Requested);

    QAction *pauseAct = trayMenu_->addAction(tr("Pausar automação"));
    pauseAct->setCheckable(true);
    pauseAct->setChecked(settings.automationPaused);
    connect(pauseAct, &QAction::toggled, this, &TrayManager::pauseAutomationToggled);

    QAction *refreshAct = trayMenu_->addAction(tr("Atualizar detecção"));
    connect(refreshAct, &QAction::triggered, this, &TrayManager::refreshDetectionRequested);

    QAction *settingsAct = trayMenu_->addAction(tr("Abrir configurações"));
    connect(settingsAct, &QAction::triggered, this, &TrayManager::openSettingsRequested);

    trayMenu_->addSeparator();

    QAction *quitAct = trayMenu_->addAction(tr("Sair"));
    connect(quitAct, &QAction::triggered, this, &TrayManager::quitRequested);
}

} // namespace dscale
