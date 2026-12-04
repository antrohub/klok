#pragma once

#include <QFileSystemWatcher>
#include <QObject>
#include <QProcess>
#include <QTimer>

class Theme : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString accent READ accent NOTIFY changed)
    Q_PROPERTY(QString accentForeground READ accentForeground NOTIFY changed)
    Q_PROPERTY(QString background READ background NOTIFY changed)
    Q_PROPERTY(QString cardTop READ cardTop NOTIFY changed)
    Q_PROPERTY(QString cardBottom READ cardBottom NOTIFY changed)
    Q_PROPERTY(QString cardCrease READ cardCrease NOTIFY changed)
    Q_PROPERTY(QString cardBorder READ cardBorder NOTIFY changed)
    Q_PROPERTY(QString foreground READ foreground NOTIFY changed)
    Q_PROPERTY(QString muted READ muted NOTIFY changed)
    Q_PROPERTY(bool isLight READ isLight NOTIFY changed)
    Q_PROPERTY(int radius READ radius NOTIFY changed)

public:
    explicit Theme(const QString &currentDirectory = {}, QObject *parent = nullptr, const QString &hyprctl = {});
    ~Theme() override;

    QString accent() const { return m_accent; }
    QString accentForeground() const;
    QString background() const { return m_background; }
    QString cardTop() const { return m_cardTop; }
    QString cardBottom() const { return m_cardBottom; }
    QString cardCrease() const { return m_cardCrease; }
    QString cardBorder() const { return m_cardBorder; }
    QString foreground() const { return m_foreground; }
    QString muted() const { return m_muted; }
    bool isLight() const { return m_isLight; }
    int radius() const { return m_radius; }

    static QString readAccent(const QString &path);

signals:
    void changed();

private:
    void reload();
    void refreshRounding();

    QString m_directory;
    QString m_accent = "#FFD60A";
    QString m_background = "#0e0e10";
    QString m_cardTop = "#1b1b1f";
    QString m_cardBottom = "#16161a";
    QString m_cardCrease = "#09090b";
    QString m_cardBorder = "#28282e";
    QString m_foreground = "#e4e4e7";
    QString m_muted = "#71717a";
    bool m_isLight = false;

    QFileSystemWatcher m_watcher;
    QTimer m_debounce;
    QString m_hyprctl;
    int m_radius = 0;
    QProcess m_roundingProcess;
    QTimer m_roundingPoll, m_roundingTimeout;
};
