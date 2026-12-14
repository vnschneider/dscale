#include "ui/DdcBrightnessWidget.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QHBoxLayout>
#include <QLabel>
#include <QProcess>
#include <QPushButton>
#include <QRegularExpression>
#include <QSpinBox>
#include <QStandardPaths>
#include <QTimer>
#include <QVBoxLayout>
#include <utility>

namespace dscale {
namespace {
QStringList matchingBuses(const QString &drm, const QString &hash) {
    QStringList matches;
    const QDir directory(drm);
    for (const auto &connector : directory.entryList({"card*-*"}, QDir::Dirs | QDir::NoDotAndDotDot)) {
        const QDir port(directory.filePath(connector));
        QFile status(port.filePath("status"));
        if (!status.open(QIODevice::ReadOnly) || status.readAll().trimmed() != "connected") continue;
        QFile edid(port.filePath("edid"));
        if (!edid.open(QIODevice::ReadOnly)) continue;
        const QByteArray bytes = edid.readAll();
        if (bytes.isEmpty() || QCryptographicHash::hash(bytes, QCryptographicHash::Sha256).toHex() != hash.toLatin1())
            continue;
        // Keep even an empty result: two matching EDIDs must never silently pick one bus.
        matches << QFileInfo(QFileInfo(port.filePath("ddc")).canonicalFilePath()).fileName();
    }
    return matches;
}
} // namespace

DdcBrightnessWidget::DdcBrightnessWidget(QWidget *parent, DdcPaths paths)
    : QWidget(parent), paths_(std::move(paths)) {
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    auto *row = new QHBoxLayout();
    auto *label = new QLabel(tr("Brilho do monitor (DDC/CI):"), this);
    read_ = new QPushButton(tr("Ler brilho"), this);
    read_->setObjectName(QStringLiteral("readBrightness"));
    value_ = new QSpinBox(this);
    label->setBuddy(value_);
    value_->setAccessibleName(label->text());
    write_ = new QPushButton(tr("Alterar brilho"), this);
    write_->setObjectName(QStringLiteral("writeBrightness"));
    status_ = new QLabel(this);
    status_->setWordWrap(true);
    row->addWidget(label);
    row->addWidget(read_);
    row->addWidget(value_);
    row->addWidget(write_);
    row->addStretch();
    layout->addLayout(row);
    layout->addWidget(status_);
    resetControls({});
    connect(read_, &QPushButton::clicked, this, [this] { run(Action::Read); });
    connect(write_, &QPushButton::clicked, this, [this] {
        requested_ = value_->value();
        run(Action::Write);
    });
}

void DdcBrightnessWidget::selectOutput(const OutputState *output, bool enabled) {
    const QString name = output ? output->name : QString();
    const QString hash = output ? output->edid.sha256Hash : QString();
    const bool external = output && output->connected && output->active &&
        !name.startsWith("eDP", Qt::CaseInsensitive) && !name.startsWith("LVDS", Qt::CaseInsensitive) &&
        !name.startsWith("DSI", Qt::CaseInsensitive);
    setVisible(external);
    const bool available = external && enabled && !hash.isEmpty() && !output->duplicateEdidAmbiguous;
    if (name == connector_ && hash == edidHash_ && available == available_) return;
    if (process_) {
        disconnect(process_, nullptr, this, nullptr);
        process_->kill();
        process_->deleteLater();
        process_ = nullptr;
    }
    connector_ = name;
    edidHash_ = hash;
    available_ = available;
    resetControls(available ? tr("Leia o brilho antes de alterar. A alteração é direta no monitor.")
                            : tr("Brilho indisponível para esta saída."));
}

void DdcBrightnessWidget::resetControls(const QString &message) {
    read_->setEnabled(available_);
    write_->setEnabled(false);
    value_->setEnabled(false);
    value_->setVisible(false);
    status_->setText(message);
}

void DdcBrightnessWidget::run(Action action) {
    if (!available_ || process_) return;
    const auto executable = QStandardPaths::findExecutable(paths_.executable);
    if (executable.isEmpty()) {
        resetControls(tr("ddcutil não instalado. O controle de brilho é opcional."));
        return;
    }
    const auto matches = matchingBuses(paths_.drm, edidHash_);
    static const QRegularExpression busPattern(QStringLiteral("^i2c-(\\d+)$"));
    const auto bus = busPattern.match(matches.value(0));
    if (matches.size() != 1 || !bus.hasMatch()) {
        resetControls(tr("Não foi possível identificar um barramento DDC/CI único para esta tela."));
        return;
    }
    const QFileInfo device(QDir(paths_.devices).filePath(matches.first()));
    if (!device.exists()) {
        resetControls(tr("Barramento DDC/CI indisponível."));
        return;
    }
    if (!device.isReadable() || !device.isWritable()) {
        resetControls(tr("Sem permissão de acesso ao barramento DDC/CI."));
        return;
    }
    resetControls(tr("Comunicando com o monitor…"));
    read_->setEnabled(false);
    QStringList args{"--terse", "--bus", bus.captured(1)};
    if (action == Action::Write) args << "setvcp" << "10" << QString::number(requested_);
    else args << "getvcp" << "10";

    auto *process = new QProcess(this);
    process_ = process;
    auto env = QProcessEnvironment::systemEnvironment();
    env.insert("LC_ALL", "C");
    process->setProcessEnvironment(env);
    process->setProcessChannelMode(QProcess::MergedChannels);
    connect(process, &QProcess::finished, this, [this, process, action](int code, QProcess::ExitStatus exit) {
        if (process != process_) return;
        process_ = nullptr;
        process->deleteLater();
        finish(action, process->readAll(), exit == QProcess::NormalExit && code == 0);
    });
    connect(process, &QProcess::errorOccurred, this, [this, process](QProcess::ProcessError error) {
        if (process != process_ || error != QProcess::FailedToStart) return;
        process_ = nullptr;
        process->deleteLater();
        resetControls(tr("Não foi possível iniciar ddcutil."));
    });
    QTimer::singleShot(10000, process, [process] {
        if (process->state() != QProcess::NotRunning) process->kill();
    });
    process->start(executable, args);
}

void DdcBrightnessWidget::finish(Action action, const QByteArray &output, bool success) {
    if (output.toLower().contains("permission denied")) {
        resetControls(tr("Sem permissão de acesso ao barramento DDC/CI."));
        return;
    }
    if (success && action == Action::Write) {
        run(Action::Verify);
        return;
    }
    static const QRegularExpression reading(QStringLiteral("^VCP\\s+10\\s+C\\s+(\\d+)\\s+(\\d+)\\s*$"),
                                            QRegularExpression::MultilineOption);
    const auto match = reading.match(QString::fromLatin1(output));
    const int current = match.captured(1).toInt();
    const int maximum = match.captured(2).toInt();
    if (!success || !match.hasMatch() || maximum <= 0 || maximum > 65535 || current > maximum) {
        resetControls(tr("Monitor sem resposta ou sem controle de brilho DDC/CI disponível."));
        return;
    }
    value_->setRange(0, maximum);
    value_->setValue(current);
    value_->setVisible(true);
    value_->setEnabled(true);
    read_->setEnabled(true);
    write_->setEnabled(true);
    status_->setText(action == Action::Verify && current != requested_
        ? tr("O monitor não confirmou o valor solicitado. Leitura: %1 de %2.").arg(current).arg(maximum)
        : tr("Brilho lido no monitor: %1 de %2.").arg(current).arg(maximum));
}
} // namespace dscale
