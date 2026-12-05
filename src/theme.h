#pragma once

#include <QFileSystemWatcher>
#include <QLocalSocket>
#include <QObject>
#include <QTimer>

class Theme : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString accent READ accent NOTIFY changed)
    Q_PROPERTY(QString accentForeground READ accentForeground NOTIFY changed)
    Q_PROPERTY(int radius READ radius NOTIFY changed)

public:
    explicit Theme(const QString &currentDirectory = {}, QObject *parent = nullptr,
                   const QString &hyprSocketDir = {});
    ~Theme() override;

    QString accent() const { return m_accent; }
    QString accentForeground() const;
    int radius() const { return m_radius; }

signals:
    void changed();

private:
    void reload();
    void refreshRounding();
    void connectEventSocket();
    void handleEventData();
    void finishRoundingQuery();

    QString m_directory;
    QString m_accent = QStringLiteral("#FFD60A");
    int m_radius = 0;

    QFileSystemWatcher m_watcher;
    QTimer m_debounce;

    QString m_hyprSocketDir;
    QLocalSocket m_eventSocket;
    QByteArray m_eventBuffer;
    QTimer m_reconnectTimer;

    QLocalSocket m_querySocket;
    QByteArray m_queryBuffer;
    QTimer m_queryTimeout;
};
