#include "cli/CliRunner.h"

#include "backend/XRandRBackend.h"
#include "core/ConfigManager.h"
#include "core/ProfileManager.h"
#include "core/RollbackManager.h"
#include "core/SingleInstanceIpc.h"

#include <QCoreApplication>
#include <QElapsedTimer>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTextStream>

#include <poll.h>
#include <unistd.h>
#include <memory>

namespace dscale {

namespace {

bool waitInteractiveConfirmation(int timeoutSeconds) {
    QTextStream out(stdout);
    QElapsedTimer timer;
    timer.start();
    const qint64 deadlineMs = static_cast<qint64>(timeoutSeconds) * 1000;

    out << QCoreApplication::translate(
               "CliRunner",
               "Manter esta configuração de escala? Digite 's' + Enter em até %1 s para confirmar (qualquer outra resposta reverte): ")
               .arg(timeoutSeconds);
    out.flush();

    while (timer.elapsed() < deadlineMs) {
        const int remainMs = static_cast<int>(deadlineMs - timer.elapsed());
        struct pollfd pfd {};
        pfd.fd = STDIN_FILENO;
        pfd.events = POLLIN;
        const int rc = ::poll(&pfd, 1, std::min(remainMs, 500));
        if (rc > 0 && (pfd.revents & POLLIN)) {
            char buf[64]{};
            const ssize_t n = ::read(STDIN_FILENO, buf, sizeof(buf) - 1);
            if (n <= 0) {
                return false;
            }
            const QString ans = QString::fromUtf8(buf, static_cast<int>(n)).trimmed().toLower();
            return (ans == QStringLiteral("s") || ans == QStringLiteral("sim") ||
                    ans == QStringLiteral("y") || ans == QStringLiteral("yes"));
        }
        QCoreApplication::processEvents();
    }
    out << "\n";
    out.flush();
    return false;
}

QString formatScaleText(const OutputState &o) {
    if (!o.active) {
        return QCoreApplication::translate("CliRunner", "desativado");
    }
    if (o.scaleInfo.kind == ScaleKind::UniformPercent) {
        return QStringLiteral("%1%").arg(o.scaleInfo.scalePercent);
    }
    return QCoreApplication::translate("CliRunner", "personalizada (%1% × %2%)")
        .arg(o.scaleInfo.effectivePercentX, 0, 'f', 1)
        .arg(o.scaleInfo.effectivePercentY, 0, 'f', 1);
}

} // namespace

bool CliRunner::isHeadlessCliInvocation(const QStringList &args) {
    static const QStringList kCliFlags = {
        QStringLiteral("-h"),        QStringLiteral("--help"),
        QStringLiteral("-v"),        QStringLiteral("--version"),
        QStringLiteral("--list"),    QStringLiteral("--status"),
        QStringLiteral("--json"),    QStringLiteral("--set"),
        QStringLiteral("--profile"), QStringLiteral("--reset"),
        QStringLiteral("--diagnose"),
    };
    for (int i = 1; i < args.size(); ++i) {
        if (kCliFlags.contains(args[i])) {
            return true;
        }
    }
    return false;
}

QString CliRunner::helpText() {
    return QStringLiteral(
        "DScale — Suas telas. Sua escala.\n"
        "Gerenciador nativo de escalas de monitores por transformação XRandR (X11).\n\n"
        "Uso:\n"
        "  dscale                         Abre a interface gráfica nativa (DTK)\n"
        "  dscale --tray                  Inicia minimizado na bandeja do sistema\n"
        "  dscale --list                  Lista monitores conectados e perfis disponíveis\n"
        "  dscale --status [--json]       Exibe estado real observado do servidor X11\n"
        "  dscale --set <SAÍDA> <ESCALA> [--set <SAÍDA2> <ESCALA2>] [--confirm]\n"
        "                                 Aplica escala percentual (80–200) com rollback de 15 s\n"
        "  dscale --profile \"<NOME>\" [--confirm]\n"
        "                                 Aplica um perfil salvo com proteção de rollback\n"
        "  dscale --reset                 Restaura todos os monitores ativos para 100%\n"
        "  dscale --diagnose              Exibe relatório técnico sanitizado (sem seriais/EDID bruto)\n"
        "  dscale --version               Exibe versão do aplicativo\n"
        "  dscale --help                  Exibe esta ajuda\n\n"
        "Nota técnica: No X11, a escala por monitor utiliza matriz de transformação XRandR\n"
        "sobre o framebuffer, e não DPI nativo independente por saída como no Wayland.\n");
}

CliOutcome CliRunner::execute(const QStringList &args,
                              DisplayBackend *backendOverride,
                              const QString &configDirOverride,
                              const QString &stateDirOverride) {
    CliOutcome outcome;
    QTextStream out(stdout);
    QTextStream err(stderr);

    bool wantHelp = false;
    bool wantVersion = false;
    bool wantList = false;
    bool wantStatus = false;
    bool wantJson = false;
    bool wantDiagnose = false;
    bool wantReset = false;
    bool autoConfirmFlag = false;
    QString profileName;
    QMap<QString, int> setRequests;

    for (int i = 1; i < args.size(); ++i) {
        const QString &a = args[i];
        if (a == QStringLiteral("-h") || a == QStringLiteral("--help")) {
            wantHelp = true;
        } else if (a == QStringLiteral("-v") || a == QStringLiteral("--version")) {
            wantVersion = true;
        } else if (a == QStringLiteral("--tray") || a == QStringLiteral("--minimized")) {
            outcome.startMinimizedInTray = true;
        } else if (a == QStringLiteral("--autostart")) {
            outcome.isAutostartLaunch = true;
        } else if (a == QStringLiteral("--list")) {
            wantList = true;
        } else if (a == QStringLiteral("--status")) {
            wantStatus = true;
        } else if (a == QStringLiteral("--json")) {
            wantJson = true;
        } else if (a == QStringLiteral("--diagnose")) {
            wantDiagnose = true;
        } else if (a == QStringLiteral("--reset")) {
            wantReset = true;
        } else if (a == QStringLiteral("--confirm")) {
            autoConfirmFlag = true;
        } else if (a == QStringLiteral("--profile")) {
            if (i + 1 >= args.size()) {
                err << "Erro: --profile exige o nome do perfil.\n";
                return {CliDispatchMode::HandledExit, 1, false, false};
            }
            profileName = args[++i];
        } else if (a == QStringLiteral("--set")) {
            if (i + 2 >= args.size()) {
                err << "Erro: --set exige <SAÍDA> <ESCALA_PERCENTUAL>.\n";
                return {CliDispatchMode::HandledExit, 1, false, false};
            }
            const QString outName = args[++i];
            bool intOk = false;
            const int pct = args[++i].toInt(&intOk);
            if (!intOk) {
                err << QStringLiteral("Erro: escala '%1' não é um número inteiro válido.\n")
                           .arg(args[i]);
                return {CliDispatchMode::HandledExit, 1, false, false};
            }
            setRequests[outName] = pct;
        } else {
            err << QStringLiteral("Opção desconhecida: %1\nUse 'dscale --help' para ajuda.\n").arg(a);
            return {CliDispatchMode::HandledExit, 1, false, false};
        }
    }

    if (wantHelp) {
        out << helpText();
        out.flush();
        return {CliDispatchMode::HandledExit, 0, false, false};
    }

    if (wantVersion) {
        out << "dscale " << QCoreApplication::applicationVersion() << '\n';
        out.flush();
        return {CliDispatchMode::HandledExit, 0, false, false};
    }

    if (!wantList && !wantStatus && !wantJson && !wantDiagnose && !wantReset &&
        profileName.isEmpty() && setRequests.isEmpty()) {
        outcome.mode = CliDispatchMode::LaunchGui;
        return outcome;
    }

    outcome.mode = CliDispatchMode::HandledExit;

    std::unique_ptr<DisplayBackend> ownedBackend;
    DisplayBackend *backend = backendOverride;
    if (!backend) {
        ownedBackend = std::make_unique<XRandRBackend>();
        backend = ownedBackend.get();
    }

    ConfigManager cfgMgr(configDirOverride);
    cfgMgr.load();
    ProfileManager profMgr(configDirOverride);
    profMgr.load();

    const SnapshotReadResult readRes = backend->readSnapshot(false);
    if (!readRes.status.ok() && !wantDiagnose) {
        err << QStringLiteral("Erro ao consultar servidor gráfico: %1\n").arg(readRes.status.message);
        return {CliDispatchMode::HandledExit, 2, false, false};
    }
    const DisplaySnapshot &snap = readRes.snapshot;

    if (wantList) {
        out << "Monitores conectados:\n";
        for (const auto &o : snap.outputs) {
            if (!o.connected) continue;
            out << QStringLiteral("  • %1 (%2)%3 — %4×%5 @ %6 Hz — escala: %7\n")
                       .arg(o.name,
                            o.friendlyName(),
                            o.primary ? QStringLiteral(" [primário]") : QString(),
                            QString::number(o.physicalSize.width()),
                            QString::number(o.physicalSize.height()),
                            QString::number(o.refreshHz, 'f', 2),
                            formatScaleText(o));
        }
        out << "\nPerfis disponíveis:\n";
        for (const auto &p : profMgr.profiles()) {
            out << QStringLiteral("  • %1%2\n")
                       .arg(p.name,
                            p.builtInSuggested ? QStringLiteral(" (sugerido)") : QString());
        }
        out.flush();
        return {CliDispatchMode::HandledExit, 0, false, false};
    }

    if (wantStatus || (wantJson && !wantDiagnose)) {
        if (wantJson) {
            QJsonObject root = snap.toJson(false);
            root[QStringLiteral("activeGuiInstance")] = SingleInstanceIpc::isPrimaryInstanceRunning();
            out << QString::fromUtf8(QJsonDocument(root).toJson(QJsonDocument::Indented));
            out.flush();
            return {CliDispatchMode::HandledExit, 0, false, false};
        }

        out << QStringLiteral("Sessão: %1 | DISPLAY: %2 | RandR: %3.%4\n")
                   .arg(sessionKindToString(snap.sessionKind),
                        snap.displayName.isEmpty() ? QStringLiteral("(nenhum)") : snap.displayName)
                   .arg(snap.randrMajor)
                   .arg(snap.randrMinor);
        out << QStringLiteral("Framebuffer X11: %1 × %2 (mín %3×%4, máx %5×%6)\n")
                   .arg(snap.screenSize.width())
                   .arg(snap.screenSize.height())
                   .arg(snap.minScreenSize.width())
                   .arg(snap.minScreenSize.height())
                   .arg(snap.maxScreenSize.width())
                   .arg(snap.maxScreenSize.height());
        out << QStringLiteral("Escala global Deepin (DDE): %1%\n\n")
                   .arg(qRound(snap.deepinGlobalScale * 100.0));

        for (const auto &o : snap.outputs) {
            if (!o.connected) continue;
            out << QStringLiteral("%1%2 — %3\n")
                       .arg(o.name,
                            o.primary ? QStringLiteral(" ★ (primário)") : QString(),
                            o.friendlyName());
            if (o.active) {
                out << QStringLiteral("  Modo físico : %1 × %2 @ %3 Hz | %4 × %5 mm (%6 PPI) | rotação: %7\n")
                           .arg(o.physicalSize.width())
                           .arg(o.physicalSize.height())
                           .arg(o.refreshHz, 0, 'f', 2)
                           .arg(o.mmWidth)
                           .arg(o.mmHeight)
                           .arg(o.physicalPpi, 0, 'f', 1)
                           .arg(o.rotationString());
                out << QStringLiteral("  Área lógica : %1 × %2 em +%3+%4 | filtro: %5\n")
                           .arg(o.logicalRect.width())
                           .arg(o.logicalRect.height())
                           .arg(o.logicalRect.x())
                           .arg(o.logicalRect.y())
                           .arg(o.currentFilter);
                out << QStringLiteral("  Escala X11  : %1 (fator matriz: %2 × %3)\n")
                           .arg(formatScaleText(o))
                           .arg(o.currentTransform.m[0][0], 0, 'f', 6)
                           .arg(o.currentTransform.m[1][1], 0, 'f', 6);
                if (o.isMirrored) {
                    out << QStringLiteral("  Espelhamento: ativo com (%1)%2\n")
                               .arg(o.mirrorPeers.join(QStringLiteral(", ")),
                                    o.sharesCrtc ? QStringLiteral(" [CRTC compartilhado]") : QString());
                }
            } else {
                out << "  Estado      : conectado, porém desativado\n";
            }
        }
        out.flush();
        return {CliDispatchMode::HandledExit, 0, false, false};
    }

    if (wantDiagnose) {
        QJsonObject diag;
        diag[QStringLiteral("application")] = QStringLiteral("dscale %1").arg(QCoreApplication::applicationVersion());
        diag[QStringLiteral("backend")] = backend->backendName();
        diag[QStringLiteral("canModifyDisplay")] = backend->canModifyDisplay();
        diag[QStringLiteral("xdgSessionType")] = qEnvironmentVariable("XDG_SESSION_TYPE");
        diag[QStringLiteral("xdgCurrentDesktop")] = qEnvironmentVariable("XDG_CURRENT_DESKTOP");
        diag[QStringLiteral("watchdogBinary")] = RollbackManager::resolveWatchdogBinaryPath();
        diag[QStringLiteral("watchdogExecutable")] =
            QFileInfo(RollbackManager::resolveWatchdogBinaryPath()).isExecutable();
        diag[QStringLiteral("activeGuiInstance")] = SingleInstanceIpc::isPrimaryInstanceRunning();
        diag[QStringLiteral("configFileExists")] = QFileInfo::exists(cfgMgr.settingsFilePath());
        diag[QStringLiteral("autostartEnabled")] = cfgMgr.isAutostartDesktopFilePresent();
        diag[QStringLiteral("legacyPocDetected")] = ProfileManager::inspectLegacyPoc().found;
        // Sanitized snapshot: includeSensitive = false omits raw EDID SHA-256 and monitor serials!
        diag[QStringLiteral("displaySnapshotSanitized")] = snap.toJson(false);

        out << QString::fromUtf8(QJsonDocument(diag).toJson(QJsonDocument::Indented));
        out.flush();
        return {CliDispatchMode::HandledExit, 0, false, false};
    }

    // Modifying operations: --reset, --set, --profile
    RollbackManager rollback(backend, nullptr);
    if (!stateDirOverride.isEmpty()) {
        rollback.setStateDir(stateDirOverride);
    }

    if (wantReset) {
        const ResultStatus res = rollback.emergencyResetTo100(false, kConfirmationTimeoutSeconds);
        if (!res.ok()) {
            err << QStringLiteral("Erro ao restaurar 100%: %1\n").arg(res.message);
            return {CliDispatchMode::HandledExit, 3, false, false};
        }
        const SnapshotReadResult post = backend->readSnapshot(false);
        if (post.status.ok()) {
            cfgMgr.recordConfirmedState(post.snapshot);
        }
        out << "Todos os monitores ativos foram restaurados para 100%.\n";
        out.flush();
        return {CliDispatchMode::HandledExit, 0, false, false};
    }

    QString appliedProfileId;
    if (!profileName.isEmpty()) {
        const ScaleProfile *prof = profMgr.findByName(profileName);
        if (!prof) {
            err << QStringLiteral("Erro: perfil '%1' não encontrado.\n").arg(profileName);
            return {CliDispatchMode::HandledExit, 1, false, false};
        }
        const ProfileResolution resolved = profMgr.resolveForSnapshot(*prof, snap);
        if (!resolved.status.ok()) {
            err << QStringLiteral("Erro ao resolver perfil '%1': %2\n")
                       .arg(prof->name, resolved.status.message);
            return {CliDispatchMode::HandledExit, 2, false, false};
        }
        for (const QString &note : resolved.notes) {
            err << QStringLiteral("Aviso: %1\n").arg(note);
        }
        if (!resolved.missingMonitors.isEmpty()) {
            err << QStringLiteral("Aviso: monitores ausentes ignorados: %1\n")
                       .arg(resolved.missingMonitors.join(QStringLiteral(", ")));
        }
        if (!resolved.ambiguousMonitors.isEmpty()) {
            err << QStringLiteral("Aviso: monitores com EDID ambíguo ignorados: %1\n")
                       .arg(resolved.ambiguousMonitors.join(QStringLiteral(", ")));
        }
        setRequests = resolved.targetScalesByOutputName;
        appliedProfileId = prof->id;
    }

    if (!setRequests.isEmpty()) {
        const bool isTty = (::isatty(STDIN_FILENO) == 1);
        if (!isTty && !autoConfirmFlag) {
            err << "Erro: em modo não-interativo (sem TTY), informe --confirm explicitamente para "
                   "evitar bypass silencioso do rollback de 15 s.\n";
            return {CliDispatchMode::HandledExit, 1, false, false};
        }

        const ResultStatus txRes =
            rollback.beginScaleTransaction(setRequests, kConfirmationTimeoutSeconds, true);
        if (!txRes.ok()) {
            err << QStringLiteral("Falha ao aplicar escala: %1\n").arg(txRes.message);
            return {CliDispatchMode::HandledExit, 3, false, false};
        }

        bool keep = autoConfirmFlag;
        if (!keep) {
            keep = waitInteractiveConfirmation(kConfirmationTimeoutSeconds);
        }

        if (keep) {
            rollback.confirmTransaction();
            const SnapshotReadResult post = backend->readSnapshot(false);
            if (post.status.ok()) {
                cfgMgr.recordConfirmedState(post.snapshot, appliedProfileId);
            }
            out << "Configuração confirmada e salva com sucesso.\n";
            out.flush();
            return {CliDispatchMode::HandledExit, 0, false, false};
        } else {
            rollback.revertTransaction(
                QStringLiteral("Não confirmado pelo usuário na CLI; configuração revertida."));
            err << "Alteração revertida para a configuração anterior.\n";
            return {CliDispatchMode::HandledExit, 4, false, false};
        }
    }

    return {CliDispatchMode::HandledExit, 0, false, false};
}

} // namespace dscale
