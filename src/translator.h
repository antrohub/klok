#pragma once

#include <QFileSystemWatcher>
#include <QHash>
#include <QJsonValue>
#include <QLocale>
#include <QSettings>
#include <QTimer>
#include <QTranslator>

// Follows the language picked under Omarchy's Setup > Language, with an
// optional in-app override stored in QSettings that can always return to the
// desktop language.
class Translator : public QTranslator {
    Q_OBJECT
    Q_PROPERTY(QString language READ language NOTIFY changed)
    Q_PROPERTY(QString shortCode READ shortCode NOTIFY changed)
    Q_PROPERTY(bool isPortuguese READ isPortuguese NOTIFY changed)
    Q_PROPERTY(bool hasOverride READ hasOverride NOTIFY changed)

public:
    explicit Translator(const QString &languageFile = {}, const QString &catalogDirectory = ":/i18n",
                        const QString &settingsFile = {}, QObject *parent = nullptr);

    QString language() const { return m_language; }
    QString shortCode() const;
    bool isPortuguese() const { return m_language.startsWith(QLatin1String("pt")); }
    bool hasOverride() const { return !m_overrideLanguage.isEmpty(); }
    bool isEmpty() const override { return m_strings.isEmpty(); }
    QString translate(const char *context, const char *sourceText, const char *disambiguation = nullptr,
                      int n = -1) const override;

    Q_INVOKABLE void toggleLanguage();
    Q_INVOKABLE void setLanguageOverride(const QString &code);
    Q_INVOKABLE void resetLanguageOverride();

    static QString readLanguage(const QString &path);
    static QString pluralCategory(const QString &language, long long count);
    static QLocale formatLocale(const QString &language);

signals:
    void changed();

private:
    QSettings makeSettings() const;
    void reload();
    void loadOverride();
    void saveOverride() const;

    QString m_languageFile;
    QString m_catalogDirectory;
    QString m_settingsFile;
    bool m_persistOverride = true;
    QString m_overrideLanguage;
    QString m_language;
    QHash<QString, QJsonValue> m_strings;
    QFileSystemWatcher m_watcher;
    QTimer m_debounce;
};
