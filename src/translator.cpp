// Translation infrastructure follows Omarchy app templates (MIT, David Heinemeier Hansson).
#include "translator.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocale>
#include <QRegularExpression>

Translator::Translator(const QString &languageFile, const QString &catalogDirectory,
                       const QString &settingsFile, QObject *parent)
    : QTranslator(parent),
      m_languageFile(languageFile.isEmpty() ? QDir::homePath() + QStringLiteral("/.config/omarchy/language") : languageFile),
      m_catalogDirectory(catalogDirectory),
      m_settingsFile(settingsFile),
      m_persistOverride(languageFile.isEmpty() || !settingsFile.isEmpty()) {
    loadOverride();
    m_debounce.setSingleShot(true);
    m_debounce.setInterval(80);
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, this, [this] { m_debounce.start(); });
    connect(&m_watcher, &QFileSystemWatcher::fileChanged, this, [this] { m_debounce.start(); });
    connect(&m_debounce, &QTimer::timeout, this, &Translator::reload);
    reload();
}

QString Translator::shortCode() const {
    const QString base = m_language.section(QLatin1Char('-'), 0, 0);
    return base.isEmpty() ? QStringLiteral("EN") : base.toUpper();
}

void Translator::toggleLanguage() {
    const QString systemLang = readLanguage(m_languageFile);
    const bool systemIsPt = systemLang.startsWith(QLatin1String("pt"));
    const bool systemIsEn = systemLang == QLatin1String("en");

    if (systemIsEn) {
        setLanguageOverride(isPortuguese() ? QString() : QStringLiteral("pt-BR"));
        return;
    }
    if (systemIsPt) {
        setLanguageOverride(isPortuguese() ? QStringLiteral("en") : QString());
        return;
    }

    // For non-PT/EN desktop languages (da, de, ja, ar, ...), cycle
    // system -> pt-BR -> en -> system so the user can always return to Omarchy's language.
    if (m_overrideLanguage.isEmpty())
        setLanguageOverride(QStringLiteral("pt-BR"));
    else if (m_overrideLanguage.startsWith(QLatin1String("pt")))
        setLanguageOverride(QStringLiteral("en"));
    else
        resetLanguageOverride();
}

void Translator::setLanguageOverride(const QString &code) {
    const QString cleaned = code.trimmed();
    if (cleaned == m_overrideLanguage)
        return;
    m_overrideLanguage = cleaned;
    saveOverride();
    reload();
}

void Translator::resetLanguageOverride() {
    setLanguageOverride(QString());
}

QSettings Translator::makeSettings() const {
    return m_settingsFile.isEmpty()
        ? QSettings(QStringLiteral("omarchy"), QStringLiteral("klok"))
        : QSettings(m_settingsFile, QSettings::IniFormat);
}

void Translator::loadOverride() {
    if (!m_persistOverride)
        return;
    QSettings settings = makeSettings();
    m_overrideLanguage = settings.value(QStringLiteral("languageOverride"), QString()).toString().trimmed();
}

void Translator::saveOverride() const {
    if (!m_persistOverride)
        return;
    QSettings settings = makeSettings();
    if (m_overrideLanguage.isEmpty())
        settings.remove(QStringLiteral("languageOverride"));
    else
        settings.setValue(QStringLiteral("languageOverride"), m_overrideLanguage);
    settings.sync();
}

// One registry code on the first line; anything else, or no file, is English.
QString Translator::readLanguage(const QString &path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return QStringLiteral("en");
    const QString code = QString::fromUtf8(file.readLine()).trimmed();
    static const QRegularExpression valid(QStringLiteral("^[a-z]{2,3}(-[A-Za-z]{2})?$"));
    return valid.match(code).hasMatch() ? code : QStringLiteral("en");
}

// CLDR cardinal plural categories for whole counts, for Omarchy's languages
// (the same rules as Omarchy's shell/Commons/Plural.js).
QString Translator::pluralCategory(const QString &language, long long count) {
    const long long n = count < 0 ? -count : count, n10 = n % 10, n100 = n % 100;
    const bool millions = n != 0 && n % 1000000 == 0;
    const bool teens = n100 >= 12 && n100 <= 14;
    const QString code = language;
    auto in = [&](std::initializer_list<const char *> codes) {
        for (const char *c : codes) if (code == QLatin1String(c)) return true;
        return false;
    };
    if (in({"ja", "ko", "zh-CN", "zh-TW", "th", "vi", "id", "ms"})) return "other";
    if (in({"hi", "bn", "fa", "si"})) return n <= 1 ? "one" : "other";
    if (in({"fr", "pt-BR"})) return n <= 1 ? "one" : millions ? "many" : "other";
    if (in({"ca", "es-MX", "it", "pt"})) return n == 1 ? "one" : millions ? "many" : "other";
    if (code == "fil") return (n10 == 4 || n10 == 6 || n10 == 9) ? "other" : "one";
    if (code == "is") return n10 == 1 && n100 != 11 ? "one" : "other";
    if (in({"cs", "sk"})) return n == 1 ? "one" : n >= 2 && n <= 4 ? "few" : "other";
    if (code == "pl") return n == 1 ? "one" : n10 >= 2 && n10 <= 4 && !teens ? "few" : "many";
    if (in({"ru", "uk"})) return n10 == 1 && n100 != 11 ? "one" : n10 >= 2 && n10 <= 4 && !teens ? "few" : "many";
    if (in({"hr", "sr"})) return n10 == 1 && n100 != 11 ? "one" : n10 >= 2 && n10 <= 4 && !teens ? "few" : "other";
    if (code == "sl") return n100 == 1 ? "one" : n100 == 2 ? "two" : n100 >= 3 && n100 <= 4 ? "few" : "other";
    if (code == "lt") return n100 >= 11 && n100 <= 19 ? "other" : n10 == 1 ? "one" : n10 >= 2 ? "few" : "other";
    if (code == "lv") return n10 == 0 || (n100 >= 11 && n100 <= 19) ? "zero" : n10 == 1 ? "one" : "other";
    if (code == "ro") return n == 1 ? "one" : n == 0 || (n100 >= 1 && n100 <= 19) ? "few" : "other";
    if (code == "ar") {
        if (n <= 2) return n == 0 ? "zero" : n == 1 ? "one" : "two";
        return n100 >= 3 && n100 <= 10 ? "few" : n100 >= 11 ? "many" : "other";
    }
    if (code == "he") return n == 1 ? "one" : n == 2 ? "two" : "other";
    if (code == "ga") return n == 1 ? "one" : n == 2 ? "two" : n >= 3 && n <= 6 ? "few" : n >= 7 && n <= 10 ? "many" : "other";
    return n == 1 ? "one" : "other";
}

// The locale Omarchy formats this language with, from its registry, so the
// app's numbers and dates match the desktop's (Arabic there uses Western
// digits); without Omarchy, Qt's own locale for the code.
QLocale Translator::formatLocale(const QString &language) {
    QFile registry(qEnvironmentVariable("OMARCHY_PATH") + QStringLiteral("/default/i18n/locales.json"));
    if (registry.open(QIODevice::ReadOnly)) {
        const QString name = QJsonDocument::fromJson(registry.readAll()).object()
                                 .value(language).toObject().value(QStringLiteral("formatLocale")).toString();
        if (!name.isEmpty())
            return QLocale(name);
    }
    if (language == QLatin1String("en"))
        return QLocale(QLocale::English, QLocale::UnitedStates);
    return QLocale(language);
}

QString Translator::translate(const char *, const char *sourceText, const char *, int n) const {
    // A null string tells Qt there is no translation, so it shows the English.
    const QJsonValue value = m_strings.value(QString::fromUtf8(sourceText));
    if (value.isString())
        return value.toString();
    if (value.isObject()) {
        const QJsonObject forms = value.toObject();
        const QString form = forms.value(n < 0 ? QStringLiteral("other") : pluralCategory(m_language, n)).toString();
        return form.isEmpty() ? forms.value(QStringLiteral("other")).toString() : form;
    }
    return {};
}

void Translator::reload() {
    const auto paths = m_watcher.files() + m_watcher.directories();
    if (!paths.isEmpty())
        m_watcher.removePaths(paths);

    // omarchy-language replaces the file, which drops it from the watch, and a
    // first pick creates it; watch its directory too and re-arm every time.
    const QString directory = QFileInfo(m_languageFile).absolutePath();
    if (QFileInfo::exists(directory))
        m_watcher.addPath(directory);
    if (QFileInfo::exists(m_languageFile))
        m_watcher.addPath(m_languageFile);

    const QString language = !m_overrideLanguage.isEmpty()
        ? m_overrideLanguage
        : readLanguage(m_languageFile);
    if (language == m_language)
        return;

    // Layer optional en.json (when counted plural forms exist), then the base
    // language and regional catalog (pt, then pt-BR) so missing keys fall back
    // one step at a time toward the English source text.
    QHash<QString, QJsonValue> strings;
    QStringList codes{QStringLiteral("en"), language.section(QLatin1Char('-'), 0, 0), language};
    codes.removeDuplicates();
    for (const auto &code : codes) {
        QFile catalog(m_catalogDirectory + QLatin1Char('/') + code + QStringLiteral(".json"));
        if (!catalog.open(QIODevice::ReadOnly))
            continue;
        const QJsonObject object = QJsonDocument::fromJson(catalog.readAll()).object();
        for (auto it = object.begin(); it != object.end(); ++it)
            if ((it.value().isString() && !it.value().toString().isEmpty()) || it.value().isObject())
                strings.insert(it.key(), it.value());
    }

    m_language = language;
    m_strings = strings;
    const QLocale locale = formatLocale(language);
    QLocale::setDefault(locale);
    QGuiApplication::setLayoutDirection(locale.textDirection());
    emit changed();
}
