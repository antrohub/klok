#include "alarmmodel.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QUuid>
#include <algorithm>

namespace {

QString pad2(int value) {
    return QStringLiteral("%1").arg(value, 2, 10, QChar('0'));
}

bool earlierTime(const AlarmEntry &a, const AlarmEntry &b) {
    return a.hour != b.hour ? a.hour < b.hour : a.minute < b.minute;
}

} // namespace

AlarmModel::AlarmModel(QObject *parent)
    : QAbstractListModel(parent) {}

int AlarmModel::rowCount(const QModelIndex &parent) const {
    return parent.isValid() ? 0 : m_alarms.size();
}

QVariant AlarmModel::data(const QModelIndex &index, int role) const {
    if (!index.isValid() || index.row() < 0 || index.row() >= m_alarms.size())
        return {};

    const AlarmEntry &a = m_alarms.at(index.row());
    switch (role) {
    case AlarmIdRole:
        return a.id;
    case HourRole:
        return a.hour;
    case MinuteRole:
        return a.minute;
    case TimeTextRole:
        return pad2(a.hour) + QLatin1Char(':') + pad2(a.minute);
    case LabelRole:
        return a.label;
    case DaysMaskRole:
        return a.daysMask;
    case EnabledRole:
        return a.enabled;
    default:
        return {};
    }
}

QHash<int, QByteArray> AlarmModel::roleNames() const {
    return {
        {AlarmIdRole, "alarmId"},
        {HourRole, "hour"},
        {MinuteRole, "minute"},
        {TimeTextRole, "timeText"},
        {LabelRole, "label"},
        {DaysMaskRole, "daysMask"},
        {EnabledRole, "alarmEnabled"},
    };
}

int AlarmModel::activeCount() const {
    int count = 0;
    for (const auto &a : m_alarms) {
        if (a.enabled)
            ++count;
    }
    return count;
}

QString AlarmModel::addAlarm(int hour, int minute, const QString &label, int daysMask) {
    AlarmEntry entry;
    entry.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    entry.hour = std::clamp(hour, 0, 23);
    entry.minute = std::clamp(minute, 0, 59);
    entry.label = label.trimmed();
    entry.daysMask = daysMask & 0x7F;
    entry.enabled = true;

    // Insert after existing entries with the same HH:MM to preserve stable order.
    const auto pos = std::upper_bound(m_alarms.begin(), m_alarms.end(), entry, earlierTime);
    const int row = static_cast<int>(std::distance(m_alarms.begin(), pos));

    beginInsertRows(QModelIndex(), row, row);
    m_alarms.insert(row, entry);
    endInsertRows();

    emit countChanged();
    emit activeCountChanged();
    emit alarmsMutated();
    return entry.id;
}

bool AlarmModel::toggleAlarm(const QString &id) {
    for (int i = 0; i < m_alarms.size(); ++i) {
        if (m_alarms[i].id == id) {
            m_alarms[i].enabled = !m_alarms[i].enabled;
            const QModelIndex idx = index(i);
            emit dataChanged(idx, idx, {EnabledRole});
            emit activeCountChanged();
            emit alarmsMutated();
            return true;
        }
    }
    return false;
}

bool AlarmModel::deleteAlarm(const QString &id) {
    for (int i = 0; i < m_alarms.size(); ++i) {
        if (m_alarms[i].id == id) {
            const bool wasEnabled = m_alarms[i].enabled;
            beginRemoveRows(QModelIndex(), i, i);
            m_alarms.removeAt(i);
            endRemoveRows();
            emit countChanged();
            if (wasEnabled)
                emit activeCountChanged();
            emit alarmsMutated();
            return true;
        }
    }
    return false;
}

bool AlarmModel::disableAlarmAt(int row) {
    if (row < 0 || row >= m_alarms.size() || !m_alarms[row].enabled)
        return false;
    m_alarms[row].enabled = false;
    const QModelIndex idx = index(row);
    emit dataChanged(idx, idx, {EnabledRole});
    emit activeCountChanged();
    return true;
}

void AlarmModel::loadFromJson(const QByteArray &raw) {
    QVector<AlarmEntry> loaded;
    if (!raw.isEmpty()) {
        const QJsonDocument doc = QJsonDocument::fromJson(raw);
        if (doc.isArray()) {
            const QJsonArray arr = doc.array();
            loaded.reserve(arr.size());
            for (const auto &v : arr) {
                if (!v.isObject())
                    continue;
                const QJsonObject obj = v.toObject();
                AlarmEntry a;
                a.id = obj.value("id").toString();
                if (a.id.isEmpty())
                    a.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
                a.hour = std::clamp(obj.value("hour").toInt(7), 0, 23);
                a.minute = std::clamp(obj.value("minute").toInt(0), 0, 59);
                a.label = obj.value("label").toString();
                a.daysMask = obj.value("daysMask").toInt(0) & 0x7F;
                a.enabled = obj.value("enabled").toBool(true);
                loaded.append(a);
            }
            std::stable_sort(loaded.begin(), loaded.end(), earlierTime);
        }
    }

    beginResetModel();
    m_alarms = std::move(loaded);
    endResetModel();
    emit countChanged();
    emit activeCountChanged();
}

QByteArray AlarmModel::toJson() const {
    QJsonArray arr;
    for (const auto &a : m_alarms) {
        QJsonObject obj;
        obj.insert("id", a.id);
        obj.insert("hour", a.hour);
        obj.insert("minute", a.minute);
        obj.insert("label", a.label);
        obj.insert("daysMask", a.daysMask);
        obj.insert("enabled", a.enabled);
        arr.append(obj);
    }
    return QJsonDocument(arr).toJson(QJsonDocument::Compact);
}
