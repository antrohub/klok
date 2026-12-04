// Theme watching follows Omacut (MIT, David Heinemeier Hansson).
#include "theme.h"

#include <QColor>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QStandardPaths>
#include <cmath>

namespace {

double relativeLuminance(const QColor &c) {
    auto linear = [](double v) { return v <= .04045 ? v / 12.92 : std::pow((v + .055) / 1.055, 2.4); };
    return .2126 * linear(c.redF()) + .7152 * linear(c.greenF()) + .0722 * linear(c.blueF());
}

QString readTomlColor(const QString &contents, const QString &key) {
    const QRegularExpression expression(
        QStringLiteral(R"re(^\s*%1\s*=\s*["'](#[0-9a-fA-F]{6})["'])re").arg(QRegularExpression::escape(key)),
        QRegularExpression::MultilineOption);
    const auto match = expression.match(contents);
    return match.hasMatch() ? match.captured(1) : QString();
}

QString readTomlString(const QString &contents, const QString &key) {
    const QRegularExpression expression(
        QStringLiteral(R"re(^\s*%1\s*=\s*["']([^"']+)["'])re").arg(QRegularExpression::escape(key)),
        QRegularExpression::MultilineOption);
    const auto match = expression.match(contents);
    return match.hasMatch() ? match.captured(1).trimmed() : QString();
}

QColor blend(const QColor &a, const QColor &b, double t) {
    return QColor::fromRgbF(
        a.redF() * (1.0 - t) + b.redF() * t,
        a.greenF() * (1.0 - t) + b.greenF() * t,
        a.blueF() * (1.0 - t) + b.blueF() * t);
}

} // namespace

Theme::Theme(const QString &directory, QObject *parent, const QString &hyprctl)
    : QObject(parent),
      m_directory(directory.isEmpty() ? QDir::homePath() + "/.local/state/omarchy/current" : directory) {
    m_debounce.setSingleShot(true);
    m_debounce.setInterval(80);
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, this, [this] { m_debounce.start(); });
    connect(&m_watcher, &QFileSystemWatcher::fileChanged, this, [this] { m_debounce.start(); });
    connect(&m_debounce, &QTimer::timeout, this, &Theme::reload);

    // Corners follow Hyprland's effective rounding, which themes and personal
    // overrides can both set, so ask hyprctl rather than reading its config.
    // Without Hyprland the corners stay sharp, like Omarchy's default.
    m_hyprctl = !hyprctl.isEmpty() ? hyprctl
              : directory.isEmpty() && !qEnvironmentVariableIsEmpty("HYPRLAND_INSTANCE_SIGNATURE")
                  ? QStandardPaths::findExecutable("hyprctl") : QString();
    m_roundingTimeout.setSingleShot(true);
    m_roundingTimeout.setInterval(500);
    connect(&m_roundingTimeout, &QTimer::timeout, &m_roundingProcess, &QProcess::kill);
    connect(&m_roundingProcess, &QProcess::errorOccurred, this, [this] { m_roundingTimeout.stop(); });
    connect(&m_roundingProcess, &QProcess::finished, this, [this](int code, QProcess::ExitStatus status) {
        m_roundingTimeout.stop();
        const auto value = QJsonDocument::fromJson(m_roundingProcess.readAllStandardOutput()).object().value("int");
        if (code != 0 || status != QProcess::NormalExit || !value.isDouble() || value.toInt(-1) < 0)
            return;
        if (value.toInt() != m_radius) {
            m_radius = value.toInt();
            emit changed();
        }
    });
    m_roundingPoll.setInterval(1000);
    connect(&m_roundingPoll, &QTimer::timeout, this, &Theme::refreshRounding);
    if (!m_hyprctl.isEmpty())
        m_roundingPoll.start();
    reload();
}

Theme::~Theme() {
    if (m_roundingProcess.state() != QProcess::NotRunning) {
        m_roundingProcess.kill();
        m_roundingProcess.waitForFinished(1000);
    }
}

void Theme::refreshRounding() {
    if (m_hyprctl.isEmpty() || m_roundingProcess.state() != QProcess::NotRunning)
        return;
    m_roundingProcess.start(m_hyprctl, {"-j", "getoption", "decoration:rounding"});
    m_roundingTimeout.start();
}

QString Theme::readAccent(const QString &path) {
    QFile file(path);
    if (file.open(QIODevice::ReadOnly)) {
        const auto accent = readTomlColor(QString::fromUtf8(file.readAll()), "accent");
        if (!accent.isEmpty())
            return accent;
    }
    return "#FFD60A";
}

// Black or white, whichever reads on the accent (WCAG relative luminance).
QString Theme::accentForeground() const {
    return relativeLuminance(QColor(m_accent)) > .179 ? "black" : "white";
}

void Theme::reload() {
    refreshRounding();
    const auto paths = m_watcher.files() + m_watcher.directories();
    if (!paths.isEmpty())
        m_watcher.removePaths(paths);

    // A theme switch replaces symlinks and files, so watch the parents too and
    // re-arm after every change. Watching the nearest existing ancestor means
    // installing Omarchy later works without restarting the app.
    QString ancestor = m_directory;
    while (!QFileInfo::exists(ancestor) && ancestor != "/")
        ancestor = QFileInfo(ancestor).absolutePath();
    QStringList candidates{ancestor, QFileInfo(ancestor).absolutePath(), m_directory,
                           m_directory + "/theme", m_directory + "/theme/colors.toml"};
    candidates.removeDuplicates();
    for (const auto &path : candidates)
        if (QFileInfo::exists(path))
            m_watcher.addPath(path);

    QString accent = "#FFD60A";
    QString background = "#0e0e10";
    QString cardTop = "#1b1b1f";
    QString cardBottom = "#16161a";
    QString cardCrease = "#09090b";
    QString cardBorder = "#28282e";
    QString foreground = "#e4e4e7";
    QString muted = "#71717a";
    bool isLight = false;

    QFile file(m_directory + "/theme/colors.toml");
    if (file.open(QIODevice::ReadOnly)) {
        const QString contents = QString::fromUtf8(file.readAll());
        const QString parsedAccent = readTomlColor(contents, "accent");
        if (!parsedAccent.isEmpty())
            accent = parsedAccent;

        const QString darkerBg = readTomlColor(contents, "darker_background");
        const QString darkBg = readTomlColor(contents, "dark_background");
        const QString baseBg = readTomlColor(contents, "background");
        const QString lighterBg = readTomlColor(contents, "lighter_background");
        const QString brightFg = readTomlColor(contents, "bright_foreground");
        const QString baseFg = readTomlColor(contents, "foreground");
        const QString parsedMuted = readTomlColor(contents, "dark_foreground");
        const QString fallbackMuted = readTomlColor(contents, "muted");
        const QString mode = readTomlString(contents, "mode");

        const QString chosenBg = !darkerBg.isEmpty() ? darkerBg
                               : !darkBg.isEmpty() ? darkBg
                               : !baseBg.isEmpty() ? baseBg
                               : background;
        background = chosenBg;

        isLight = (mode == "light") || (mode.isEmpty() && relativeLuminance(QColor(background)) > 0.45);

        if (!brightFg.isEmpty())
            foreground = brightFg;
        else if (!baseFg.isEmpty())
            foreground = baseFg;
        else
            foreground = isLight ? "#18181b" : "#e4e4e7";

        if (!parsedMuted.isEmpty())
            muted = parsedMuted;
        else if (!fallbackMuted.isEmpty())
            muted = fallbackMuted;
        else
            muted = blend(QColor(foreground), QColor(background), 0.45).name();

        QColor topColor;
        if (!lighterBg.isEmpty() && lighterBg.compare(background, Qt::CaseInsensitive) != 0) {
            topColor = QColor(lighterBg);
        } else if (!baseBg.isEmpty() && baseBg.compare(background, Qt::CaseInsensitive) != 0) {
            topColor = QColor(baseBg);
        } else {
            topColor = blend(QColor(background), QColor(foreground), isLight ? 0.06 : 0.09);
        }

        // Split-flap cards read best when the lower half sits a touch darker
        // than the upper half, mimicking overhead light across the hinge.
        const QColor bottomColor = isLight ? topColor.darker(104) : topColor.darker(110);
        const QColor creaseColor = isLight ? blend(topColor, QColor(foreground), 0.22)
                                           : QColor(background).darker(135);
        const QColor borderColor = blend(topColor, QColor(foreground), isLight ? 0.14 : 0.12);

        cardTop = topColor.name();
        cardBottom = bottomColor.name();
        cardCrease = creaseColor.name();
        cardBorder = borderColor.name();
    }

    if (accent != m_accent || background != m_background || cardTop != m_cardTop ||
        cardBottom != m_cardBottom || cardCrease != m_cardCrease || cardBorder != m_cardBorder ||
        foreground != m_foreground || muted != m_muted || isLight != m_isLight) {
        m_accent = accent;
        m_background = background;
        m_cardTop = cardTop;
        m_cardBottom = cardBottom;
        m_cardCrease = cardCrease;
        m_cardBorder = cardBorder;
        m_foreground = foreground;
        m_muted = muted;
        m_isLight = isLight;
        emit changed();
    }
}
