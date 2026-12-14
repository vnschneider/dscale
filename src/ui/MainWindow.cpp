#include "ui/MainWindow.h"
#include "ui/DdcBrightnessWidget.h"
#include "ui/GlobalShortcut.h"
#include "ui/UpdateNotice.h"

#include "core/LayoutManager.h"
#include "ui/ConfirmScaleDialog.h"
#include "ui/ProfilesDialog.h"
#include "ui/SettingsDialog.h"

#include <DApplication>
#include <DFloatingMessage>
#include <DFontSizeManager>
#include <DPaletteHelper>
#include <DTitlebar>

#include <QAction>
#include <QCloseEvent>
#include <QGridLayout>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QMenu>
#include <QScreen>
#include <QScrollArea>
#include <QShortcut>
#include <QTimer>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>
#include <tuple>

static void ensureMainQrcInitialized() {
    Q_INIT_RESOURCE(dscale);
}

DGUI_USE_NAMESPACE
DWIDGET_USE_NAMESPACE

namespace dscale {

MainWindow::MainWindow(DisplayBackend *backend,
                       ConfigManager *configManager,
                       ProfileManager *profileManager,
                       bool launchedAsAutostart,
                       QWidget *parent)
    : DMainWindow(parent),
      backend_(backend),
      configManager_(configManager),
      profileManager_(profileManager),
      eventWatcher_(new EventWatcher(backend_, 400, this)),
      rollbackManager_(new RollbackManager(backend_, eventWatcher_, this)),
      trayManager_(new TrayManager(this)) {
    ensureMainQrcInitialized();
    setWindowTitle(tr("DScale"));
    setWindowIcon(QIcon(QStringLiteral(":/icons/app.svg")));

    buildUi();
    buildTitlebarMenu();
    shortcut_ = new GlobalShortcut(this);
    connect(shortcut_, &GlobalShortcut::activated, this, &MainWindow::activateAndRaise);
    connect(shortcut_, &GlobalShortcut::registrationFailed, this, [this](const QString &error) {
        sendMessage(windowIcon(), error);
    });
    updateGlobalShortcut();

    connect(eventWatcher_,
            &EventWatcher::snapshotChanged,
            this,
            &MainWindow::onSnapshotChanged);

    connect(rollbackManager_,
            &RollbackManager::transactionConfirmed,
            this,
            &MainWindow::onTransactionConfirmed);
    connect(rollbackManager_,
            &RollbackManager::transactionReverted,
            this,
            &MainWindow::onTransactionReverted);

    // Tray connections
    connect(trayManager_, &TrayManager::toggleMainWindowRequested, this, [this]() {
        if (isVisible() && !isMinimized()) {
            if (trayManager_->isTrayAvailable()) {
                hide();
            }
        } else {
            activateAndRaise();
        }
    });
    connect(trayManager_, &TrayManager::customizeOutputRequested, this, [this](const QString &outName) {
        onOutputSelected(outName);
        activateAndRaise();
        scaleSpinBox_->setFocus();
    });
    connect(trayManager_, &TrayManager::quickScaleRequested, this, &MainWindow::onTrayQuickScale);
    connect(trayManager_, &TrayManager::applyProfileRequested, this, &MainWindow::onApplyProfileById);
    connect(trayManager_, &TrayManager::resetAllTo100Requested, this, [this]() {
        QMap<QString, int> all100;
        for (const auto &o : observedSnapshot_.activeOutputs()) {
            if (!o.isMirrored && !o.sharesCrtc) {
                all100[o.name] = 100;
            }
        }
        if (!all100.isEmpty()) {
            executeScaleTransactionWithModal(all100);
        }
    });
    connect(trayManager_,
            &TrayManager::pauseAutomationToggled,
            this,
            &MainWindow::onPauseAutomationToggled);
    connect(trayManager_, &TrayManager::refreshDetectionRequested, this, [this]() {
        onRefreshDetection(true);
    });
    connect(trayManager_, &TrayManager::openSettingsRequested, this, [this]() {
        activateAndRaise();
        onOpenSettingsDialog();
    });
    connect(trayManager_, &TrayManager::quitRequested, this, &MainWindow::requestExplicitQuit);

    // Keyboard shortcuts
    auto *refreshShortcut = new QShortcut(QKeySequence::Refresh, this);
    connect(refreshShortcut, &QShortcut::activated, this, [this]() { onRefreshDetection(true); });

    eventWatcher_->start();
    observedSnapshot_ = eventWatcher_->lastSnapshot();
    if (observedSnapshot_.outputs.empty()) {
        const auto rd = backend_->readSnapshot(false);
        if (rd.status.ok()) {
            observedSnapshot_ = rd.snapshot;
        }
    }

    // Select primary monitor initially
    for (const auto &o : observedSnapshot_.outputs) {
        if (o.connected && o.primary) {
            selectedOutputName_ = o.name;
            break;
        }
    }
    if (selectedOutputName_.isEmpty()) {
        for (const auto &o : observedSnapshot_.outputs) {
            if (o.connected) {
                selectedOutputName_ = o.name;
                break;
            }
        }
    }

    trayManager_->show();
    populateProfilesCombo();
    syncUiFromState();

    // Size window from actual DTK6 widget hints so all sections fit without clipping,
    // clamped gracefully to the active screen's available geometry.
    if (auto *sa = qobject_cast<QScrollArea *>(centralWidget())) {
        if (QWidget *content = sa->widget()) {
            content->adjustSize();
            const QSize hint = content->sizeHint();
            const int titleH = titlebar() ? std::max(46, titlebar()->sizeHint().height()) : 50;
            int targetW = std::max(915, hint.width() + 28);
            int targetH = std::max(910, hint.height() + titleH + 18);

            QRect avail(0, 0, 1920, 1080);
            if (QScreen *scr = QGuiApplication::primaryScreen()) {
                avail = scr->availableGeometry();
            }
            setMinimumSize(std::min(880, avail.width() - 40),
                           std::min(680, avail.height() - 60));
            targetW = std::min(targetW, avail.width() - 32);
            targetH = std::min(targetH, avail.height() - 36);
            resize(targetW, targetH);
            move(avail.center() - QPoint(targetW / 2, targetH / 2));
        }
    }

    if (configManager_->recoveredFromCorruption()) {
        sendMessage(QIcon(QStringLiteral(":/icons/app.svg")), configManager_->recoveryMessage());
    }

    if (launchedAsAutostart) {
        QTimer::singleShot(600, this, [this]() { maybeRunStartupOrHotplugAutomation(true); });
    }
}

MainWindow::~MainWindow() = default;

void MainWindow::buildTitlebarMenu() {
    if (!titlebar()) {
        return;
    }
    titlebar()->setIcon(QIcon(QStringLiteral(":/icons/app.svg")));
    titlebar()->setTitle(tr("DScale"));

    auto *menu = new QMenu(this);
    QAction *actProfiles = menu->addAction(tr("Gerenciar perfis…"));
    connect(actProfiles, &QAction::triggered, this, &MainWindow::onOpenProfilesDialog);

    QAction *actSettings = menu->addAction(tr("Preferências e inicialização…"));
    connect(actSettings, &QAction::triggered, this, &MainWindow::onOpenSettingsDialog);

    QAction *actRefresh = menu->addAction(tr("Atualizar detecção de monitores"));
    connect(actRefresh, &QAction::triggered, this, [this]() { onRefreshDetection(true); });

    menu->addSeparator();
    titlebar()->setMenu(menu);
}

void MainWindow::buildUi() {
    auto *scrollArea = new QScrollArea(this);
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);
    scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    auto *central = new QWidget(scrollArea);
    auto *rootLayout = new QVBoxLayout(central);
    rootLayout->setContentsMargins(24, 14, 24, 20);
    rootLayout->setSpacing(12);

    // 1. Page Header Row
    auto *headerRow = new QHBoxLayout();
    auto *headerLeft = new QVBoxLayout();
    headerLeft->setSpacing(2);

    auto *lblPageTitle = new DLabel(tr("Monitores"), central);
    DFontSizeManager::instance()->bind(lblPageTitle, DFontSizeManager::T3, QFont::DemiBold);
    headerLeft->addWidget(lblPageTitle);

    auto *lblSubtitle = new DLabel(
        tr("Ajuste a escala, a resolução e a frequência de cada monitor."), central);
    lblSubtitle->setWordWrap(true);
    lblSubtitle->setForegroundRole(DPalette::TextTips);
    DFontSizeManager::instance()->bind(lblSubtitle, DFontSizeManager::T8);
    headerLeft->addWidget(lblSubtitle);

    sessionBadgeLabel_ = new DLabel(central);
    sessionBadgeLabel_->setForegroundRole(DPalette::TextTips);
    DFontSizeManager::instance()->bind(sessionBadgeLabel_, DFontSizeManager::T8);

    headerRow->addLayout(headerLeft, 1);
    headerRow->addWidget(sessionBadgeLabel_, 0, Qt::AlignRight | Qt::AlignTop);
    rootLayout->addLayout(headerRow);

    // Optional session warning banner (e.g. Wayland/XWayland read-only warning)
    warningBannerFrame_ = new DFrame(central);
    warningBannerFrame_->setFrameRounded(true);
    warningBannerFrame_->setBackgroundRole(DPalette::ItemBackground);
    auto *warnLayout = new QHBoxLayout(warningBannerFrame_);
    warnLayout->setContentsMargins(14, 8, 14, 8);
    warningBannerLabel_ = new DLabel(warningBannerFrame_);
    warningBannerLabel_->setWordWrap(true);
    warningBannerLabel_->setForegroundRole(DPalette::TextWarning);
    warnLayout->addWidget(warningBannerLabel_);
    warningBannerFrame_->setVisible(false);
    rootLayout->addWidget(warningBannerFrame_);

    // 2. Proportional Monitor Map Card
    auto *canvasCard = new DFrame(central);
    canvasCard->setFrameRounded(true);
    canvasCard->setBackgroundRole(DPalette::ItemBackground);
    auto *canvasLayout = new QVBoxLayout(canvasCard);
    canvasLayout->setContentsMargins(12, 12, 12, 12);
    canvasWidget_ = new MonitorCanvasWidget(canvasCard);
    canvasLayout->addWidget(canvasWidget_);
    layoutHint_ = new DLabel(tr("Arraste uma tela até a borda de outra. Teclado: Espaço marca a tela; "
                                "setas selecionam a referência; Shift + seta escolhe o lado."), canvasCard);
    layoutHint_->setWordWrap(true);
    canvasWidget_->setAccessibleDescription(layoutHint_->text());
    canvasLayout->addWidget(layoutHint_);
    rootLayout->addWidget(canvasCard);

    connect(canvasWidget_,
            &MonitorCanvasWidget::outputSelected,
            this,
            &MainWindow::onOutputSelected);
    connect(canvasWidget_, &MonitorCanvasWidget::placementRequested, this,
            [this](const QString &output, const QString &anchor, Qt::Edge edge) {
        if (!backend_->canModifyDisplay() || rollbackManager_->isTransactionActive()) return;
        LayoutDraft draft = pendingLayout_;
        draft.topologySignature = observedSnapshot_.topologySignature();
        draft.placements.append({output, anchor, edge});
        const auto preview = LayoutManager::buildScalePlan(observedSnapshot_, pendingScales_, true, draft);
        if (!preview.status.ok()) {
            sendMessage(QIcon(QStringLiteral(":/icons/app.svg")), preview.status.message);
            return;
        }
        LayoutDraft baseDraft = draft;
        baseDraft.placements.clear();
        const auto base = LayoutManager::buildScalePlan(observedSnapshot_, pendingScales_, true, baseDraft);
        const bool originalLayout = base.status.ok() && std::equal(
            base.plan.crtcOps.begin(), base.plan.crtcOps.end(),
            preview.plan.crtcOps.begin(), preview.plan.crtcOps.end(),
            [](const CrtcOperation &a, const CrtcOperation &b) {
                return a.crtcId == b.crtcId && a.targetLogicalRect == b.targetLogicalRect;
            });
        pendingLayout_ = originalLayout ? baseDraft : draft;
        pendingProfileId_.clear();
        syncUiFromState();
    });

    // 3. Selected Monitor Control Card
    auto *controlCard = new DFrame(central);
    controlCard->setFrameRounded(true);
    controlCard->setBackgroundRole(DPalette::ItemBackground);
    auto *ctrlLayout = new QVBoxLayout(controlCard);
    ctrlLayout->setContentsMargins(16, 14, 16, 14);
    ctrlLayout->setSpacing(10);

    auto *monInfoRow = new QHBoxLayout();
    auto *monInfoCol = new QVBoxLayout();
    monInfoCol->setSpacing(2);
    monitorTitleLabel_ = new DLabel(controlCard);
    DFontSizeManager::instance()->bind(monitorTitleLabel_, DFontSizeManager::T5, QFont::DemiBold);
    monitorSpecsLabel_ = new DLabel(controlCard);
    monitorSpecsLabel_->setWordWrap(true);
    monitorSpecsLabel_->setForegroundRole(DPalette::TextTips);
    DFontSizeManager::instance()->bind(monitorSpecsLabel_, DFontSizeManager::T8);
    monInfoCol->addWidget(monitorTitleLabel_);
    monInfoCol->addWidget(monitorSpecsLabel_);
    monInfoRow->addLayout(monInfoCol, 1);
    ctrlLayout->addLayout(monInfoRow);

    auto *modeGrid = new QGridLayout();
    const auto addModeField = [controlCard, modeGrid](int column, const QString &title, const QString &name) {
        auto *label = new DLabel(title, controlCard);
        auto *combo = new QComboBox(controlCard);
        combo->setObjectName(name);
        combo->setAccessibleName(title);
        label->setBuddy(combo);
        modeGrid->addWidget(label, 0, column);
        modeGrid->addWidget(combo, 1, column);
        modeGrid->setColumnStretch(column, 1);
        return combo;
    };
    resolutionCombo_ = addModeField(0, tr("Resolução"), QStringLiteral("resolutionCombo"));
    refreshRateCombo_ = addModeField(1, tr("Frequência de atualização"), QStringLiteral("refreshRateCombo"));
    const QString rateHint = tr("Mostra as frequências disponíveis para a resolução escolhida.");
    refreshRateCombo_->setToolTip(rateHint);
    refreshRateCombo_->setAccessibleDescription(rateHint);
    ctrlLayout->addLayout(modeGrid);
    brightness_ = new DdcBrightnessWidget(controlCard);
    ctrlLayout->addWidget(brightness_);
    connect(resolutionCombo_, &QComboBox::currentIndexChanged, this, [this](int index) {
        if (updatingControls_ || index < 0 || !resolutionCombo_->isEnabled()) return;
        const auto *out = observedSnapshot_.findOutputByName(selectedOutputName_);
        if (!out) return;
        const QSize resolution = resolutionCombo_->itemData(index).toSize();
        const auto *previous = out->findMode(pendingLayout_.modes.value(out->name, out->currentModeId));
        const double wantedHz = previous ? previous->refreshHz : out->refreshHz;
        const auto rank = [wantedHz, out](const ModeInfo &mode) {
            return std::tuple(std::abs(mode.refreshHz - wantedHz), mode.id != out->currentModeId, !mode.preferred);
        };
        const ModeInfo *best = nullptr;
        for (const auto &mode : out->modes) {
            if (QSize(mode.width, mode.height) == resolution && (!best || rank(mode) < rank(*best))) {
                best = &mode;
            }
        }
        if (best) proposeVideoMode(best->id);
    });
    connect(refreshRateCombo_, &QComboBox::currentIndexChanged, this, [this](int index) {
        if (!updatingControls_ && index >= 0 && refreshRateCombo_->isEnabled()) {
            proposeVideoMode(refreshRateCombo_->itemData(index).toULongLong());
        }
    });

    monitorAlertLabel_ = new DLabel(controlCard);
    monitorAlertLabel_->setWordWrap(true);
    monitorAlertLabel_->setForegroundRole(DPalette::TextWarning);
    DFontSizeManager::instance()->bind(monitorAlertLabel_, DFontSizeManager::T8);
    monitorAlertLabel_->setVisible(false);
    ctrlLayout->addWidget(monitorAlertLabel_);

    // Current scale vs Proposed spinbox row
    auto *scaleHeaderRow = new QHBoxLayout();
    scaleHeaderRow->setSpacing(12);

    currentScaleValueLabel_ = new DLabel(controlCard);
    DFontSizeManager::instance()->bind(currentScaleValueLabel_, DFontSizeManager::T6);
    scaleHeaderRow->addWidget(currentScaleValueLabel_);

    projectedAreaLabel_ = new DLabel(controlCard);
    projectedAreaLabel_->setForegroundRole(DPalette::TextTips);
    DFontSizeManager::instance()->bind(projectedAreaLabel_, DFontSizeManager::T8);
    scaleHeaderRow->addWidget(projectedAreaLabel_, 1);

    auto *lblProposed = new DLabel(tr("Escala proposta:"), controlCard);
    DFontSizeManager::instance()->bind(lblProposed, DFontSizeManager::T6, QFont::Medium);
    scaleHeaderRow->addWidget(lblProposed);

    scaleSpinBox_ = new DSpinBox(controlCard);
    scaleSpinBox_->setRange(kMinScalePercent, kMaxScalePercent);
    scaleSpinBox_->setSingleStep(1);
    scaleSpinBox_->setSuffix(QStringLiteral("%"));
    scaleSpinBox_->setMinimumWidth(92);
    scaleSpinBox_->setAccessibleName(tr("Escala proposta em porcentagem"));
    scaleHeaderRow->addWidget(scaleSpinBox_);
    ctrlLayout->addLayout(scaleHeaderRow);

    // Slider row: 80% ─────●───── 200%
    auto *sliderRow = new QHBoxLayout();
    sliderRow->setSpacing(10);
    auto *lblMin = new DLabel(QStringLiteral("80%"), controlCard);
    lblMin->setForegroundRole(DPalette::TextTips);
    scaleSlider_ = new DSlider(Qt::Horizontal, controlCard);
    scaleSlider_->setMinimum(kMinScalePercent);
    scaleSlider_->setMaximum(kMaxScalePercent);
    scaleSlider_->setPageStep(5);
    scaleSlider_->setMouseWheelEnabled(true);
    scaleSlider_->setMarkPositions({80, 100, 115, 125, 150, 200});
    scaleSlider_->setAccessibleName(tr("Controle deslizante de escala do monitor"));
    auto *lblMax = new DLabel(QStringLiteral("200%"), controlCard);
    lblMax->setForegroundRole(DPalette::TextTips);
    sliderRow->addWidget(lblMin);
    sliderRow->addWidget(scaleSlider_, 1);
    sliderRow->addWidget(lblMax);
    ctrlLayout->addLayout(sliderRow);

    connect(scaleSpinBox_,
            qOverload<int>(&QSpinBox::valueChanged),
            this,
            &MainWindow::onProposedScaleEdited);
    connect(scaleSlider_,
            &DSlider::valueChanged,
            this,
            &MainWindow::onProposedScaleEdited);

    // Quick preset grid (all 15 presets from 04-DESIGN.md in 2 clean rows)
    const QList<int> allPresets = ScaleMath::standardPresets();
    auto *presetsGrid = new QGridLayout();
    presetsGrid->setHorizontalSpacing(6);
    presetsGrid->setVerticalSpacing(6);
    const int cols = 8;
    for (int i = 0; i < allPresets.size(); ++i) {
        const int pct = allPresets[i];
        auto *btn = new DPushButton(QStringLiteral("%1%").arg(pct), controlCard);
        btn->setCheckable(true);
        btn->setMinimumWidth(56);
        btn->setProperty("presetPercent", pct);
        btn->setAccessibleName(tr("Predefinição %1 por cento").arg(pct));
        connect(btn, &QPushButton::clicked, this, [this, pct]() {
            onProposedScaleEdited(pct);
        });
        presetButtons_.push_back(btn);
        presetsGrid->addWidget(btn, i / cols, i % cols);
    }
    ctrlLayout->addLayout(presetsGrid);

    // Honest X11 transformation disclosure (mandatory rule in AGENTS.md & 04-DESIGN.md)
    auto *x11Notice = new DLabel(
        tr("Nota X11: A escala por saída utiliza transformação de framebuffer XRandR (preservando o modo de vídeo escolhido), "
           "não DPI independente por monitor. Escalas < 100% ampliam a área útil; > 100% ampliam elementos por reamostragem."),
        controlCard);
    x11Notice->setWordWrap(true);
    x11Notice->setForegroundRole(DPalette::TextTips);
    DFontSizeManager::instance()->bind(x11Notice, DFontSizeManager::T9);
    ctrlLayout->addWidget(x11Notice);

    rootLayout->addWidget(controlCard);

    // 4. Profiles & Hotplug Opt-In Card
    auto *profileCard = new DFrame(central);
    profileCard->setFrameRounded(true);
    profileCard->setBackgroundRole(DPalette::ItemBackground);
    auto *profCardLayout = new QVBoxLayout(profileCard);
    profCardLayout->setContentsMargins(16, 12, 16, 12);
    profCardLayout->setSpacing(8);

    auto *profRow = new QHBoxLayout();
    profRow->setSpacing(8);
    auto *lblProf = new DLabel(tr("Perfil:"), profileCard);
    DFontSizeManager::instance()->bind(lblProf, DFontSizeManager::T6, QFont::Medium);
    profilesCombo_ = new QComboBox(profileCard);
    profilesCombo_->setAccessibleName(tr("Selecionar perfil de escala"));
    btnLoadProfile_ = new DPushButton(tr("Carregar"), profileCard);
    auto *btnSaveQuick = new DPushButton(tr("Salvar atual…"), profileCard);
    auto *btnManageProf = new DPushButton(tr("Perfis…"), profileCard);

    profRow->addWidget(lblProf);
    profRow->addWidget(profilesCombo_, 1);
    profRow->addWidget(btnLoadProfile_);
    profRow->addWidget(btnSaveQuick);
    profRow->addWidget(btnManageProf);
    profCardLayout->addLayout(profRow);

    auto *autoRow = new QHBoxLayout();
    auto *lblAuto =
        new DLabel(tr("Restaurar perfis associados ao conectar monitores conhecidos"), profileCard);
    DFontSizeManager::instance()->bind(lblAuto, DFontSizeManager::T7);
    swAutoHotplug_ = new DSwitchButton(profileCard);
    swAutoHotplug_->setAccessibleName(
        tr("Restaurar perfis associados ao conectar monitores conhecidos"));
    autoRow->addWidget(lblAuto, 1);
    autoRow->addWidget(swAutoHotplug_);
    profCardLayout->addLayout(autoRow);

    connect(btnLoadProfile_,
            &QPushButton::clicked,
            this,
            &MainWindow::onLoadProfileIntoPlanClicked);
    connect(btnSaveQuick,
            &QPushButton::clicked,
            this,
            &MainWindow::onQuickSaveProfileClicked);
    connect(btnManageProf, &QPushButton::clicked, this, &MainWindow::onOpenProfilesDialog);
    connect(swAutoHotplug_,
            &DSwitchButton::checkedChanged,
            this,
            &MainWindow::onHotplugAutoToggleChanged);

    rootLayout->addWidget(profileCard);

    // 5. Bottom Action Bar
    pendingSummaryLabel_ = new DLabel(central);
    pendingSummaryLabel_->setObjectName(QStringLiteral("pendingDisplaySummary"));
    pendingSummaryLabel_->setWordWrap(true);
    pendingSummaryLabel_->setTextFormat(Qt::PlainText);
    pendingSummaryLabel_->hide();
    rootLayout->addWidget(pendingSummaryLabel_);

    auto *footerRow = new QHBoxLayout();
    footerRow->setSpacing(10);

    btnReset100_ = new DPushButton(tr("Restaurar padrão (100%)"), central);
    auto *btnPrefs = new DPushButton(tr("Preferências…"), central);
    btnDiscard_ = new DPushButton(tr("Cancelar"), central);
    btnApply_ = new DSuggestButton(tr("Aplicar"), central);
    btnApply_->setMinimumWidth(118);
    btnApply_->setDefault(true);

    footerRow->addWidget(btnReset100_);
    footerRow->addWidget(btnPrefs);
    footerRow->addStretch(1);
    footerRow->addWidget(btnDiscard_);
    footerRow->addWidget(btnApply_);
    rootLayout->addLayout(footerRow);

    connect(btnReset100_, &QPushButton::clicked, this, &MainWindow::onReset100Clicked);
    connect(btnPrefs, &QPushButton::clicked, this, &MainWindow::onOpenSettingsDialog);
    connect(btnDiscard_, &QPushButton::clicked, this, &MainWindow::onDiscardPendingClicked);
    connect(btnApply_, &QPushButton::clicked, this, &MainWindow::onApplyPendingClicked);

    scrollArea->setWidget(central);
    setCentralWidget(scrollArea);
}

bool MainWindow::hasPendingChanges() const {
    if (!pendingLayout_.isEmpty()) return true;
    for (auto it = pendingScales_.cbegin(); it != pendingScales_.cend(); ++it) {
        const OutputState *o = observedSnapshot_.findOutputByName(it.key());
        if (!o || !o->active) continue;
        if (o->scaleInfo.kind != ScaleKind::UniformPercent ||
            o->scaleInfo.scalePercent != it.value()) {
            return true;
        }
    }
    return false;
}

void MainWindow::populateProfilesCombo() {
    const QString prevId = profilesCombo_->currentData().toString();
    profilesCombo_->clear();
    int selectIdx = 0;
    int i = 0;
    for (const auto &p : profileManager_->profiles()) {
        profilesCombo_->addItem(p.name, p.id);
        if (!prevId.isEmpty() && p.id == prevId) {
            selectIdx = i;
        } else if (prevId.isEmpty() && p.id == configManager_->settings().lastConfirmedProfileId) {
            selectIdx = i;
        }
        ++i;
    }
    if (profilesCombo_->count() > 0) {
        profilesCombo_->setCurrentIndex(selectIdx);
    }
}

QString MainWindow::summarizeDisplayChange(const OutputState &current, const CrtcOperation &proposed) const {
    QStringList changes;
    if (current.currentModeId != proposed.modeId) {
        if (const auto *mode = current.findMode(proposed.modeId)) {
            const auto formatMode = [this](int width, int height, double rate) {
                return QStringLiteral("%1 × %2 · %3 Hz")
                    .arg(width).arg(height).arg(locale().toString(rate, 'f', 2));
            };
            changes << tr("Modo: %1 → %2").arg(
                formatMode(current.physicalSize.width(), current.physicalSize.height(), current.refreshHz),
                formatMode(mode->width, mode->height, mode->refreshHz));
        }
    }
    if (pendingScales_.contains(current.name)) {
        const QString currentScale = current.scaleInfo.kind == ScaleKind::CustomMatrix
            ? tr("Personalizada") : QStringLiteral("%1%").arg(current.scaleInfo.scalePercent);
        changes << tr("Escala: %1 → %2%").arg(currentScale).arg(proposed.targetScalePercent);
    }
    const QPoint before = current.logicalRect.topLeft();
    const QPoint after = proposed.targetLogicalRect.topLeft();
    if (before != after) {
        changes << tr("Posição: (%1, %2) → (%3, %4)").arg(before.x()).arg(before.y()).arg(after.x()).arg(after.y());
    }
    return changes.isEmpty() ? QString() : tr("%1: %2").arg(current.name, changes.join(QStringLiteral(" · ")));
}

void MainWindow::syncUiFromState() {
    sessionBadgeLabel_->setText(
        tr("Sessão: %1 · Framebuffer: %2 × %3 · Escala global Deepin: %4%")
            .arg(sessionKindToString(observedSnapshot_.sessionKind).toUpper())
            .arg(observedSnapshot_.screenSize.width())
            .arg(observedSnapshot_.screenSize.height())
            .arg(qRound(observedSnapshot_.deepinGlobalScale * 100.0)));

    QString modifyDenyReason;
    const bool canModify = backend_->canModifyDisplay(&modifyDenyReason);
    warningBannerFrame_->setVisible(!canModify);
    if (!canModify) {
        warningBannerLabel_->setText(modifyDenyReason);
    }

    // Ensure selectedOutputName_ still points to a connected monitor
    const OutputState *sel = observedSnapshot_.findOutputByName(selectedOutputName_);
    if (!sel || !sel->connected) {
        selectedOutputName_.clear();
        for (const auto &o : observedSnapshot_.outputs) {
            if (o.connected && o.primary) {
                selectedOutputName_ = o.name;
                break;
            }
        }
        if (selectedOutputName_.isEmpty()) {
            for (const auto &o : observedSnapshot_.outputs) {
                if (o.connected) {
                    selectedOutputName_ = o.name;
                    break;
                }
            }
        }
    }

    // Prune pending edits for outputs that are no longer active
    for (auto it = pendingScales_.begin(); it != pendingScales_.end();) {
        const OutputState *o = observedSnapshot_.findOutputByName(it.key());
        if (!o || !o->connected || !o->active) {
            it = pendingScales_.erase(it);
        } else {
            ++it;
        }
    }

    if (!pendingLayout_.isEmpty() &&
        pendingLayout_.topologySignature != observedSnapshot_.topologySignature())
        pendingLayout_ = {};
    DisplaySnapshot preview = observedSnapshot_;
    const auto active = preview.activeOutputs();
    layoutHint_->setVisible(canModify && active.size() > 1);
    layoutHint_->setText(pendingLayout_.placements.isEmpty()
        ? canvasWidget_->accessibleDescription()
        : tr("Prévia da disposição. Use Aplicar para testar ou Cancelar para descartar."));
    bool validPreview = true;
    QStringList pendingSummary;
    if (canModify && hasPendingChanges() && !rollbackManager_->isTransactionActive()) {
        const auto planned = LayoutManager::buildScalePlan(observedSnapshot_, pendingScales_, true, pendingLayout_);
        if (planned.status.ok()) {
            for (const auto &op : planned.plan.crtcOps) {
                for (auto &output : preview.outputs) {
                    if (!op.outputNames.contains(output.name)) continue;
                    const QString change = summarizeDisplayChange(output, op);
                    if (!change.isEmpty()) pendingSummary.append(change);
                    output.logicalRect = op.targetLogicalRect;
                    if (const auto *mode = output.findMode(op.modeId)) {
                        output.physicalSize = {mode->width, mode->height};
                    }
                }
            }
        } else {
            validPreview = false;
            warningBannerLabel_->setText(planned.status.message);
            warningBannerFrame_->setVisible(true);
        }
    }
    canvasWidget_->setSnapshotAndPending(preview, pendingScales_, selectedOutputName_);
    syncSelectedMonitorControls();

    updatingControls_ = true;
    swAutoHotplug_->setChecked(configManager_->settings().autoApplyProfilesOnHotplug);
    updatingControls_ = false;

    const bool pending = hasPendingChanges();
    pendingSummaryLabel_->setVisible(!pendingSummary.isEmpty());
    pendingSummaryLabel_->setText(pendingSummary.isEmpty()
        ? QString() : tr("Atual → proposto") + QLatin1Char('\n') + pendingSummary.join(QLatin1Char('\n')));
    btnDiscard_->setEnabled(pending);
    btnApply_->setEnabled(canModify && validPreview && pending && !rollbackManager_->isTransactionActive());
    btnReset100_->setEnabled(canModify && !observedSnapshot_.activeOutputs().empty() &&
                             !rollbackManager_->isTransactionActive());

    trayManager_->updateState(
        observedSnapshot_, profileManager_->profiles(), configManager_->settings());
}

void MainWindow::proposeVideoMode(uint64_t modeId) {
    const auto *out = observedSnapshot_.findOutputByName(selectedOutputName_);
    if (!out || !out->findMode(modeId)) return;
    pendingLayout_.topologySignature = observedSnapshot_.topologySignature();
    if (modeId == out->currentModeId) pendingLayout_.modes.remove(out->name);
    else pendingLayout_.modes.insert(out->name, modeId);
    pendingProfileId_.clear();
    syncUiFromState();
}

void MainWindow::syncSelectedMonitorControls() {
    updatingControls_ = true;
    const OutputState *sel = observedSnapshot_.findOutputByName(selectedOutputName_);

    QString denyReason;
    const bool canModifySession = backend_->canModifyDisplay(&denyReason);
    brightness_->selectOutput(backend_->backendName() == QStringLiteral("XRandR") ? sel : nullptr,
                              canModifySession && !rollbackManager_->isTransactionActive());
    resolutionCombo_->clear();
    refreshRateCombo_->clear();
    resolutionCombo_->setEnabled(false);
    refreshRateCombo_->setEnabled(false);

    if (!sel) {
        monitorTitleLabel_->setText(tr("Nenhum monitor selecionado"));
        monitorSpecsLabel_->clear();
        monitorAlertLabel_->setVisible(false);
        currentScaleValueLabel_->setText(tr("Escala atual: —"));
        projectedAreaLabel_->clear();
        scaleSpinBox_->setEnabled(false);
        scaleSlider_->setEnabled(false);
        for (auto *b : presetButtons_) {
            b->setEnabled(false);
            b->setChecked(false);
        }
        updatingControls_ = false;
        return;
    }

    monitorTitleLabel_->setText(
        QStringLiteral("%1 · %2%3")
            .arg(sel->friendlyName(),
                 sel->name,
                 sel->primary ? tr(" · Primária ★") : QString()));

    if (sel->active) {
        monitorSpecsLabel_->setText(
            tr("Modo atual: %1 × %2 a %3 Hz · %4 × %5 mm (%6 PPI) · Rotação: %7")
                .arg(sel->physicalSize.width())
                .arg(sel->physicalSize.height())
                .arg(locale().toString(sel->refreshHz, 'f', 2))
                .arg(sel->mmWidth)
                .arg(sel->mmHeight)
                .arg(sel->physicalPpi, 0, 'f', 0)
                .arg(sel->rotationString()));
    } else {
        monitorSpecsLabel_->setText(tr("Saída conectada, porém desativada nas configurações do sistema."));
    }

    QStringList alerts;
    if (!sel->active) {
        alerts << tr("Esta saída está desligada e não será reativada automaticamente pelo DScale.");
    }
    if (sel->isMirrored) {
        alerts << (sel->sharesCrtc
                       ? tr("Espelhamento com CRTC compartilhado (%1): escala independente indisponível.")
                             .arg(sel->mirrorPeers.join(QStringLiteral(", ")))
                       : tr("Modo espelhado detectado com (%1): desative o espelhamento para escalar individualmente.")
                             .arg(sel->mirrorPeers.join(QStringLiteral(", "))));
    }
    if (sel->duplicateEdidAmbiguous) {
        alerts << tr("EDID idêntico detectado em múltiplas portas; identificação diferenciada por conector (%1).")
                      .arg(sel->name);
    }
    if (sel->scaleInfo.kind == ScaleKind::CustomMatrix && !pendingScales_.contains(sel->name)) {
        alerts << tr("Matriz XRandR personalizada detectada (%1% × %2%). Ela será preservada até você aplicar um novo valor.")
                      .arg(sel->scaleInfo.effectivePercentX, 0, 'f', 1)
                      .arg(sel->scaleInfo.effectivePercentY, 0, 'f', 1);
    }

    monitorAlertLabel_->setVisible(!alerts.isEmpty());
    monitorAlertLabel_->setText(alerts.join(QLatin1Char('\n')));

    const bool editable = canModifySession && sel->active && !sel->isMirrored && !sel->sharesCrtc;
    const auto *observedMode = sel->findMode(sel->currentModeId);
    const auto *selectedMode = sel->findMode(pendingLayout_.modes.value(sel->name, sel->currentModeId));
    if (!selectedMode) selectedMode = observedMode;
    const QSize selectedResolution = selectedMode ? QSize(selectedMode->width, selectedMode->height) : QSize();
    for (const auto &mode : sel->modes) {
        const QSize resolution(mode.width, mode.height);
        const QString sizeText = QStringLiteral("%1 × %2").arg(mode.width).arg(mode.height);
        const int existingResolution = resolutionCombo_->findData(resolution);
        const QString resolutionText = mode.preferred ? tr("%1 (recomendada)").arg(sizeText) : sizeText;
        if (existingResolution < 0) {
            resolutionCombo_->addItem(resolutionText, resolution);
        } else if (mode.preferred) {
            resolutionCombo_->setItemText(existingResolution, resolutionText);
        }
        if (resolution != selectedResolution) continue;
        const auto rate = QStringLiteral("%1 Hz").arg(locale().toString(mode.refreshHz, 'f', 2));
        const auto id = QVariant::fromValue<qulonglong>(mode.id);
        const int existingRate = refreshRateCombo_->findText(rate);
        if (existingRate < 0) {
            refreshRateCombo_->addItem(rate, id);
        } else if (selectedMode && mode.id == selectedMode->id) {
            refreshRateCombo_->setItemData(existingRate, id);
        }
    }
    resolutionCombo_->setCurrentIndex(resolutionCombo_->findData(selectedResolution));
    refreshRateCombo_->setCurrentIndex(selectedMode
        ? refreshRateCombo_->findData(QVariant::fromValue<qulonglong>(selectedMode->id)) : -1);
    const bool modeEditable = editable && observedMode && !rollbackManager_->isTransactionActive();
    resolutionCombo_->setEnabled(modeEditable && resolutionCombo_->count() > 1);
    refreshRateCombo_->setEnabled(modeEditable && refreshRateCombo_->count() > 1);
    scaleSpinBox_->setEnabled(editable);
    scaleSlider_->setEnabled(editable);

    int observedPct = 100;
    if (sel->active) {
        observedPct = (sel->scaleInfo.kind == ScaleKind::UniformPercent)
                          ? sel->scaleInfo.scalePercent
                          : std::clamp(qRound(sel->scaleInfo.effectivePercentX),
                                       kMinScalePercent,
                                       kMaxScalePercent);
    }
    const int proposedPct = pendingScales_.value(sel->name, observedPct);

    if (!sel->active) {
        currentScaleValueLabel_->setText(tr("Escala atual: Inativa"));
        projectedAreaLabel_->clear();
    } else if (sel->scaleInfo.kind == ScaleKind::CustomMatrix) {
        currentScaleValueLabel_->setText(tr("Escala atual: Personalizada"));
    } else {
        currentScaleValueLabel_->setText(tr("Escala atual: %1%").arg(observedPct));
    }

    if (sel->active) {
        const Matrix3x3 projMat = pendingScales_.contains(sel->name)
                                      ? Matrix3x3::fromScalePercent(proposedPct) : sel->currentTransform;
        const QSize projSize =
            ScaleMath::computeLogicalSize(selectedMode ? selectedResolution : sel->physicalSize,
                                          sel->rotation, projMat);
        projectedAreaLabel_->setText(
            tr("(fator RandR %1 · área lógica %2 × %3)")
                .arg(projMat.m[0][0], 0, 'f', 4)
                .arg(projSize.width())
                .arg(projSize.height()));
    }

    scaleSpinBox_->setValue(proposedPct);
    scaleSlider_->setValue(proposedPct);

    for (auto *b : presetButtons_) {
        b->setEnabled(editable);
        const int btnPct = b->property("presetPercent").toInt();
        b->setChecked(editable && btnPct == proposedPct);
    }

    updatingControls_ = false;
}

void MainWindow::onOutputSelected(const QString &outputName) {
    selectedOutputName_ = outputName;
    syncUiFromState();
}

void MainWindow::onProposedScaleEdited(int newPercent) {
    if (updatingControls_ || selectedOutputName_.isEmpty()) {
        return;
    }
    const OutputState *sel = observedSnapshot_.findOutputByName(selectedOutputName_);
    if (!sel || !sel->active) {
        return;
    }

    const int clamped = std::clamp(newPercent, kMinScalePercent, kMaxScalePercent);
    if (sel->scaleInfo.kind == ScaleKind::UniformPercent &&
        sel->scaleInfo.scalePercent == clamped) {
        pendingScales_.remove(sel->name);
    } else {
        pendingScales_[sel->name] = clamped;
    }
    pendingProfileId_.clear();
    syncUiFromState();
}

void MainWindow::onDiscardPendingClicked() {
    pendingScales_.clear();
    pendingLayout_ = {};
    pendingProfileId_.clear();
    syncUiFromState();
}

void MainWindow::onReset100Clicked() {
    pendingScales_.clear();
    pendingLayout_ = {};
    pendingProfileId_.clear();
    for (const auto &o : observedSnapshot_.activeOutputs()) {
        if (!o.isMirrored && !o.sharesCrtc) {
            if (o.scaleInfo.kind != ScaleKind::UniformPercent || o.scaleInfo.scalePercent != 100) {
                pendingScales_[o.name] = 100;
            }
        }
    }
    syncUiFromState();
}

void MainWindow::onApplyPendingClicked() {
    if (!hasPendingChanges()) {
        return;
    }

    // Warn explicitly if overwriting a custom non-uniform transform matrix
    for (auto it = pendingScales_.cbegin(); it != pendingScales_.cend(); ++it) {
        const OutputState *o = observedSnapshot_.findOutputByName(it.key());
        if (o && o->scaleInfo.kind == ScaleKind::CustomMatrix) {
            DDialog ask(
                tr("Substituir transformação personalizada?"),
                tr("O monitor '%1' utiliza atualmente uma matriz XRandR personalizada. Deseja substituí-la por %2%?")
                    .arg(o->name)
                    .arg(it.value()),
                this);
            ask.addButton(tr("Cancelar"), true, DDialog::ButtonNormal);
            ask.addButton(tr("Substituir"), false, DDialog::ButtonRecommend);
            if (ask.exec() != 1) {
                return;
            }
        }
    }

    executeScaleTransactionWithModal(pendingScales_, pendingProfileId_, pendingLayout_);
}

void MainWindow::executeScaleTransactionWithModal(const QMap<QString, int> &targetScales,
                                                  const QString &profileId,
                                                  const LayoutDraft &layout) {
    if (targetScales.isEmpty() && layout.isEmpty()) {
        return;
    }
    pendingProfileId_ = profileId;

    const ResultStatus res =
        rollbackManager_->beginScaleTransaction(targetScales, kConfirmationTimeoutSeconds, true, layout);
    if (!res.ok()) {
        DDialog err(tr("Não foi possível aplicar a configuração de telas"), res.message, this);
        err.setIcon(QIcon(QStringLiteral(":/icons/app.svg")));
        err.addButton(tr("OK"), true, DDialog::ButtonWarning);
        err.exec();
        syncUiFromState();
        return;
    }

    // Refresh observed snapshot while previewing during confirmation window
    const auto previewSnap = backend_->readSnapshot(false);
    if (previewSnap.status.ok()) {
        observedSnapshot_ = previewSnap.snapshot;
        syncUiFromState();
    }

    ConfirmScaleDialog dlg(rollbackManager_, {}, isVisible() ? this : nullptr);
    dlg.exec();
}

void MainWindow::onTransactionConfirmed(const DisplaySnapshot &confirmedSnapshot) {
    observedSnapshot_ = confirmedSnapshot;
    pendingScales_.clear();
    pendingLayout_ = {};
    configManager_->recordConfirmedState(confirmedSnapshot, pendingProfileId_);
    lastAutoHandledTopologySig_ = confirmedSnapshot.topologySignature();
    pendingProfileId_.clear();

    syncUiFromState();
    if (isVisible()) {
        sendMessage(QIcon(QStringLiteral(":/icons/app.svg")),
                     tr("Configuração de telas confirmada."));
    }
}

void MainWindow::onTransactionReverted(const QString &reason,
                                       const DisplaySnapshot &restoredSnapshot) {
    observedSnapshot_ = restoredSnapshot;
    pendingScales_.clear();
    pendingLayout_ = {};
    pendingProfileId_.clear();
    syncUiFromState();

    if (isVisible()) {
        sendMessage(QIcon(QStringLiteral(":/icons/app.svg")), reason);
    }
}

void MainWindow::onTrayQuickScale(const QString &outputName, int scalePercent) {
    const OutputState *o = observedSnapshot_.findOutputByName(outputName);
    if (!o || !o->active) return;
    if (o->scaleInfo.kind == ScaleKind::UniformPercent &&
        o->scaleInfo.scalePercent == scalePercent) {
        return;
    }
    QMap<QString, int> req;
    req[outputName] = scalePercent;
    executeScaleTransactionWithModal(req);
}

void MainWindow::onLoadProfileIntoPlanClicked() {
    const QString id = profilesCombo_->currentData().toString();
    const ScaleProfile *p = profileManager_->findById(id);
    if (!p) return;

    const ProfileResolution res = profileManager_->resolveForSnapshot(*p, observedSnapshot_);
    if (!res.status.ok()) {
        DDialog err(tr("Perfil incompatível com as telas atuais"), res.status.message, this);
        err.addButton(tr("OK"), true, DDialog::ButtonWarning);
        err.exec();
        return;
    }

    if (!res.missingMonitors.isEmpty() || !res.ambiguousMonitors.isEmpty()) {
        QStringList msgs = res.notes;
        if (!res.missingMonitors.isEmpty()) {
            msgs << tr("Monitores ausentes preservados sem alteração: %1")
                        .arg(res.missingMonitors.join(QStringLiteral(", ")));
        }
        if (!res.ambiguousMonitors.isEmpty()) {
            msgs << tr("Monitores com EDID ambíguo ignorados: %1")
                        .arg(res.ambiguousMonitors.join(QStringLiteral(", ")));
        }
        sendMessage(QIcon(QStringLiteral(":/icons/app.svg")), msgs.join(QLatin1Char(' ')));
    }

    pendingScales_.clear();
    pendingLayout_ = {};
    for (auto it = res.targetScalesByOutputName.cbegin();
         it != res.targetScalesByOutputName.cend();
         ++it) {
        const OutputState *o = observedSnapshot_.findOutputByName(it.key());
        if (o && o->active &&
            (o->scaleInfo.kind != ScaleKind::UniformPercent ||
             o->scaleInfo.scalePercent != it.value())) {
            pendingScales_[it.key()] = it.value();
        }
    }
    pendingProfileId_ = p->id;
    syncUiFromState();

    if (!hasPendingChanges() && isVisible()) {
        sendMessage(QIcon(QStringLiteral(":/icons/app.svg")),
                    tr("As telas atuais já estão nas escalas do perfil '%1'.").arg(p->name));
    }
}

void MainWindow::onApplyProfileById(const QString &profileId) {
    const ScaleProfile *p = profileManager_->findById(profileId);
    if (!p) return;

    const ProfileResolution res = profileManager_->resolveForSnapshot(*p, observedSnapshot_);
    if (!res.status.ok()) {
        activateAndRaise();
        DDialog err(tr("Não foi possível aplicar perfil"), res.status.message, this);
        err.addButton(tr("OK"), true, DDialog::ButtonWarning);
        err.exec();
        return;
    }

    if (res.requiresConfirmationPrompt &&
        (!res.missingMonitors.isEmpty() || !res.ambiguousMonitors.isEmpty())) {
        activateAndRaise();
        DDialog ask(
            tr("Aplicar perfil parcialmente?"),
            tr("Alguns monitores do perfil '%1' estão ausentes ou ambíguos (%2).\n"
               "Deseja aplicar a escala apenas aos monitores identificados?")
                .arg(p->name,
                     (res.missingMonitors + res.ambiguousMonitors).join(QStringLiteral(", "))),
            this);
        ask.addButton(tr("Cancelar"), true, DDialog::ButtonNormal);
        ask.addButton(tr("Continuar"), false, DDialog::ButtonRecommend);
        if (ask.exec() != 1) {
            return;
        }
    }

    QMap<QString, int> diff;
    for (auto it = res.targetScalesByOutputName.cbegin();
         it != res.targetScalesByOutputName.cend();
         ++it) {
        const OutputState *o = observedSnapshot_.findOutputByName(it.key());
        if (o && o->active &&
            (o->scaleInfo.kind != ScaleKind::UniformPercent ||
             o->scaleInfo.scalePercent != it.value())) {
            diff[it.key()] = it.value();
        }
    }
    if (diff.isEmpty()) {
        if (isVisible()) {
            sendMessage(QIcon(QStringLiteral(":/icons/app.svg")),
                        tr("O perfil '%1' já está ativo.").arg(p->name));
        }
        return;
    }

    executeScaleTransactionWithModal(diff, p->id);
}

void MainWindow::onQuickSaveProfileClicked() {
    bool ok = false;
    const QString name = QInputDialog::getText(
                             this,
                             tr("Salvar perfil da escala confirmada"),
                             tr("Nome do perfil (salva o estado atualmente confirmado no X11):"),
                             QLineEdit::Normal,
                             tr("Meu perfil"),
                             &ok)
                             .trimmed();
    if (!ok || name.isEmpty()) return;

    ScaleProfile p = profileManager_->buildProfileFromSnapshot(name, observedSnapshot_, true);
    QString id;
    const ResultStatus res = profileManager_->upsertProfile(std::move(p), &id);
    if (!res.ok()) {
        DDialog err(tr("Erro ao salvar perfil"), res.message, this);
        err.addButton(tr("OK"), true, DDialog::ButtonWarning);
        err.exec();
        return;
    }
    populateProfilesCombo();
    syncUiFromState();
    sendMessage(QIcon(QStringLiteral(":/icons/app.svg")),
                tr("Perfil '%1' salvo.").arg(name));
}

void MainWindow::onOpenProfilesDialog() {
    ProfilesDialog dlg(profileManager_, observedSnapshot_, this);
    connect(&dlg, &ProfilesDialog::profilesChanged, this, [this]() {
        populateProfilesCombo();
        syncUiFromState();
    });
    connect(&dlg, &ProfilesDialog::applyProfileRequested, this, &MainWindow::onApplyProfileById);
    dlg.exec();
}

void MainWindow::onOpenSettingsDialog() {
    SettingsDialog dlg(configManager_,
                       profileManager_,
                       observedSnapshot_,
                       trayManager_->isTrayAvailable(),
                       this, updates_);
    connect(&dlg, &SettingsDialog::settingsSaved, this, [this](const AppSettings &settings) {
        syncUiFromState();
        updateGlobalShortcut();
        if (updates_) updates_->setAutomaticChecks(settings.autoCheckUpdates);
    });
    connect(&dlg, &SettingsDialog::profilesUpdated, this, [this]() {
        populateProfilesCombo();
        syncUiFromState();
    });
    dlg.exec();
}

void MainWindow::onRefreshDetection(bool hardwareProbe) {
    const SnapshotReadResult rd = eventWatcher_->forceRefresh(hardwareProbe);
    if (rd.status.ok()) {
        observedSnapshot_ = rd.snapshot;
        syncUiFromState();
        if (isVisible()) {
            sendMessage(QIcon(QStringLiteral(":/icons/app.svg")),
                        tr("Inventário de monitores atualizado."));
        }
    }
}

void MainWindow::onHotplugAutoToggleChanged(bool enabled) {
    if (updatingControls_) return;
    AppSettings s = configManager_->settings();
    s.autoApplyProfilesOnHotplug = enabled;
    configManager_->save(s);
    syncUiFromState();
}

void MainWindow::onPauseAutomationToggled(bool paused) {
    AppSettings s = configManager_->settings();
    s.automationPaused = paused;
    configManager_->save(s);
    syncUiFromState();
}

void MainWindow::onSnapshotChanged(const DisplaySnapshot &snapshot,
                                   DisplayChangeFlags changes,
                                   bool externalChange) {
    observedSnapshot_ = snapshot;
    syncUiFromState();

    if (externalChange && isVisible() && !rollbackManager_->isTransactionActive()) {
        if (changes.testFlag(DisplayChangeFlag::TopologyChanged)) {
            sendMessage(QIcon(QStringLiteral(":/icons/app.svg")),
                        tr("Alteração na conexão de monitores detectada."));
        } else if (changes.testFlag(DisplayChangeFlag::ScaleChanged)) {
            sendMessage(QIcon(QStringLiteral(":/icons/app.svg")),
                        tr("Escala XRandR alterada externamente; leitura sincronizada."));
        }
    }

    if (externalChange && changes.testFlag(DisplayChangeFlag::TopologyChanged) &&
        !rollbackManager_->isTransactionActive()) {
        maybeRunStartupOrHotplugAutomation(false);
    }
}

void MainWindow::maybeRunStartupOrHotplugAutomation(bool isInitialStartup) {
    const AppSettings &s = configManager_->settings();
    if (s.automationPaused || rollbackManager_->isTransactionActive() ||
        !backend_->canModifyDisplay()) {
        return;
    }

    const QString curSig = observedSnapshot_.topologySignature();
    if (curSig.isEmpty()) {
        return;
    }

    // Loop guard: do not repeatedly re-trigger on the exact same topology signature
    if (!isInitialStartup && curSig == lastAutoHandledTopologySig_) {
        return;
    }

    if (!isInitialStartup && s.autoApplyProfilesOnHotplug) {
        if (const ScaleProfile *autoProf =
                profileManager_->findAutoProfileForTopology(observedSnapshot_)) {
            lastAutoHandledTopologySig_ = curSig;
            onApplyProfileById(autoProf->id);
            return;
        }
    }

    if (isInitialStartup && s.restoreLastConfirmedOnStartup) {
        if (!s.lastConfirmedProfileId.isEmpty()) {
            if (const ScaleProfile *lastProf =
                    profileManager_->findById(s.lastConfirmedProfileId)) {
                lastAutoHandledTopologySig_ = curSig;
                onApplyProfileById(lastProf->id);
                return;
            }
        }

        QMap<QString, int> target;
        for (const auto &o : observedSnapshot_.activeOutputs()) {
            if (!o.duplicateEdidAmbiguous && !o.isMirrored &&
                s.lastConfirmedMonitorScales.contains(o.persistentMonitorId)) {
                const int pct = s.lastConfirmedMonitorScales.value(o.persistentMonitorId);
                if (o.scaleInfo.kind != ScaleKind::UniformPercent ||
                    o.scaleInfo.scalePercent != pct) {
                    target[o.name] = pct;
                }
            }
        }
        if (!target.isEmpty()) {
            lastAutoHandledTopologySig_ = curSig;
            executeScaleTransactionWithModal(target);
        }
    }
}

void MainWindow::requestExplicitQuit() {
    quittingExplicitly_ = true;
    if (rollbackManager_->isTransactionActive()) {
        rollbackManager_->revertTransaction(
            tr("Aplicativo encerrado durante confirmação; escala anterior restaurada."));
    }
    trayManager_->hide();
    close();
    QCoreApplication::quit();
}

void MainWindow::activateAndRaise() {
    showNormal();
    raise();
    activateWindow();
}

void MainWindow::enableUpdateChecks() {
    updates_ = new UpdateNotice(this);
    connect(updates_, &UpdateNotice::restartRequested, this, [this] {
        if (rollbackManager_->isTransactionActive() || hasPendingChanges() || QApplication::activeModalWidget()) {
            updates_->deferRestart();
            return;
        }
        emit restartAfterUpdate(!isVisible() || isMinimized());
    });
    updates_->setAutomaticChecks(configManager_->settings().autoCheckUpdates);
}

void MainWindow::updateGlobalShortcut() {
    const bool enabled = configManager_->settings().globalShortcutEnabled;
    if (enabled && (backend_->detectSessionKind() != SessionKind::X11Native ||
                    QGuiApplication::platformName() != QStringLiteral("xcb"))) {
        shortcut_->setEnabled(false);
        sendMessage(windowIcon(), tr("Atalho global disponível somente em X11 nativo."));
        return;
    }
    const QString error = shortcut_->setEnabled(enabled);
    if (!error.isEmpty()) sendMessage(windowIcon(), error);
}

void MainWindow::closeEvent(QCloseEvent *event) {
    if (!quittingExplicitly_ && configManager_->settings().closeToTray &&
        trayManager_->isTrayAvailable()) {
        hide();
        event->ignore();
        return;
    }
    if (rollbackManager_->isTransactionActive()) {
        rollbackManager_->revertTransaction(
            tr("Janela fechada sem confirmação; escala anterior restaurada."));
    }
    DMainWindow::closeEvent(event);
}

QJsonObject MainWindow::handleIpcCommand(const QJsonObject &req) {
    QJsonObject resp;
    const QString cmd = req[QStringLiteral("cmd")].toString();
    if (cmd == QStringLiteral("status")) {
        resp[QStringLiteral("ok")] = true;
        resp[QStringLiteral("snapshot")] = observedSnapshot_.toJson(false);
        return resp;
    }
    if (cmd == QStringLiteral("activate")) {
        activateAndRaise();
        resp[QStringLiteral("ok")] = true;
        return resp;
    }
    resp[QStringLiteral("ok")] = false;
    resp[QStringLiteral("error")] = QStringLiteral("Unknown IPC command");
    return resp;
}

} // namespace dscale
