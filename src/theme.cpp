// Theme watching follows Omacut (MIT, David Heinemeier Hansson).
#include "theme.h"

#include <QColor>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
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

QString defaultHyprSocketDir() {
    const QString signature = qEnvironmentVariable("HYPRLAND_INSTANCE_SIGNATURE");
    if (signature.isEmpty())
        return {};
    const QString xdgRuntime = qEnvironmentVariable("XDG_RUNTIME_DIR");
    if (!xdgRuntime.isEmpty()) {
        const QString xdgDir = xdgRuntime + QStringLiteral("/hypr/") + signature;
        if (QFileInfo::exists(xdgDir))
            return xdgDir;
    }
    const QString tmpDir = QStringLiteral("/tmp/hypr/") + signature;
    if (QFileInfo::exists(tmpDir))
        return tmpDir;
    return {};
}

} // namespace

Theme::Theme(const QString &directory, QObject *parent, const QString &hyprSocketDir)
    : QObject(parent),
      m_directory(directory.isEmpty() ? QDir::homePath() + QStringLiteral("/.local/state/omarchy/current") : directory) {
    m_debounce.setSingleShot(true);
    m_debounce.setInterval(80);
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, this, [this] { m_debounce.start(); });
    connect(&m_watcher, &QFileSystemWatcher::fileChanged, this, [this] { m_debounce.start(); });
    connect(&m_debounce, &QTimer::timeout, this, &Theme::reload);

    // Query Hyprland's effective rounding directly over its IPC sockets
    // (.socket.sock and .socket2.sock) instead of spawning hyprctl in a loop.
    // Without Hyprland the corners stay sharp, like Omarchy's default.
    m_hyprSocketDir = !hyprSocketDir.isEmpty() ? hyprSocketDir
                    : directory.isEmpty() ? defaultHyprSocketDir() : QString();

    m_queryTimeout.setSingleShot(true);
    m_queryTimeout.setInterval(500);
    connect(&m_queryTimeout, &QTimer::timeout, &m_querySocket, &QLocalSocket::abort);
    connect(&m_querySocket, &QLocalSocket::connected, this, [this] {
        m_queryBuffer.clear();
        m_querySocket.write("j/getoption decoration:rounding");
        m_querySocket.flush();
    });
    connect(&m_querySocket, &QLocalSocket::readyRead, this, [this] {
        m_queryBuffer.append(m_querySocket.readAll());
    });
    connect(&m_querySocket, &QLocalSocket::disconnected, this, &Theme::finishRoundingQuery);
    connect(&m_querySocket, &QLocalSocket::errorOccurred, this, [this](QLocalSocket::LocalSocketError err) {
        if (err == QLocalSocket::PeerClosedError)
            return;
        m_queryTimeout.stop();
        m_queryBuffer.clear();
    });

    m_reconnectTimer.setSingleShot(true);
    m_reconnectTimer.setInterval(5000);
    connect(&m_reconnectTimer, &QTimer::timeout, this, &Theme::connectEventSocket);
    connect(&m_eventSocket, &QLocalSocket::readyRead, this, &Theme::handleEventData);
    connect(&m_eventSocket, &QLocalSocket::disconnected, this, [this] {
        m_eventBuffer.clear();
        if (!m_hyprSocketDir.isEmpty())
            m_reconnectTimer.start();
    });
    connect(&m_eventSocket, &QLocalSocket::errorOccurred, this, [this](QLocalSocket::LocalSocketError) {
        if (!m_hyprSocketDir.isEmpty() && m_eventSocket.state() == QLocalSocket::UnconnectedState)
            m_reconnectTimer.start();
    });

    if (!m_hyprSocketDir.isEmpty())
        connectEventSocket();

    reload();
}

Theme::~Theme() {
    m_reconnectTimer.stop();
    m_queryTimeout.stop();
    m_eventSocket.disconnect(this);
    m_querySocket.disconnect(this);
    if (m_eventSocket.state() != QLocalSocket::UnconnectedState)
        m_eventSocket.abort();
    if (m_querySocket.state() != QLocalSocket::UnconnectedState)
        m_querySocket.abort();
}

void Theme::connectEventSocket() {
    if (m_hyprSocketDir.isEmpty() || m_eventSocket.state() != QLocalSocket::UnconnectedState)
        return;
    const QString eventPath = m_hyprSocketDir + QStringLiteral("/.socket2.sock");
    if (!QFileInfo::exists(eventPath))
        return;
    m_eventBuffer.clear();
    m_eventSocket.connectToServer(eventPath, QIODevice::ReadOnly);
}

void Theme::handleEventData() {
    m_eventBuffer.append(m_eventSocket.readAll());
    int newline = -1;
    bool needsRefresh = false;
    while ((newline = m_eventBuffer.indexOf('\n')) != -1) {
        const QByteArray line = m_eventBuffer.left(newline);
        m_eventBuffer.remove(0, newline + 1);
        if (line.startsWith("configreloaded>>"))
            needsRefresh = true;
    }
    if (needsRefresh)
        refreshRounding();
}

void Theme::refreshRounding() {
    if (m_hyprSocketDir.isEmpty() || m_querySocket.state() != QLocalSocket::UnconnectedState)
        return;
    const QString cmdPath = m_hyprSocketDir + QStringLiteral("/.socket.sock");
    if (!QFileInfo::exists(cmdPath))
        return;
    m_queryBuffer.clear();
    m_queryTimeout.start();
    m_querySocket.connectToServer(cmdPath, QIODevice::ReadWrite);
}

void Theme::finishRoundingQuery() {
    m_queryTimeout.stop();
    if (m_querySocket.isOpen() && m_querySocket.bytesAvailable() > 0)
        m_queryBuffer.append(m_querySocket.readAll());
    const auto value = QJsonDocument::fromJson(m_queryBuffer).object().value(QStringLiteral("int"));
    m_queryBuffer.clear();
    if (!value.isDouble() || value.toInt(-1) < 0)
        return;
    const int nextRadius = value.toInt();
    if (nextRadius != m_radius) {
        m_radius = nextRadius;
        emit changed();
    }
}

// Black or white, whichever reads on the accent (WCAG relative luminance).
QString Theme::accentForeground() const {
    return relativeLuminance(QColor(m_accent)) > .179 ? QStringLiteral("black") : QStringLiteral("white");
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
    while (!QFileInfo::exists(ancestor) && ancestor != QLatin1String("/"))
        ancestor = QFileInfo(ancestor).absolutePath();
    QStringList candidates{ancestor, QFileInfo(ancestor).absolutePath(), m_directory,
                           m_directory + QStringLiteral("/theme"),
                           m_directory + QStringLiteral("/theme/colors.toml")};
    candidates.removeDuplicates();
    for (const auto &path : candidates)
        if (QFileInfo::exists(path))
            m_watcher.addPath(path);

    QString accent = QStringLiteral("#FFD60A");
    QFile file(m_directory + QStringLiteral("/theme/colors.toml"));
    if (file.open(QIODevice::ReadOnly)) {
        const QString parsedAccent = readTomlColor(QString::fromUtf8(file.readAll()), QStringLiteral("accent"));
        if (!parsedAccent.isEmpty())
            accent = parsedAccent;
    }

    if (accent != m_accent) {
        m_accent = accent;
        emit changed();
    }
}
