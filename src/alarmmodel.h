#pragma once

#include <QAbstractListModel>
#include <QJsonArray>
#include <QVector>

struct AlarmEntry {
    QString id;
    int hour = 7;
    int minute = 0;
    QString label;
    // Bitmask: bit 0 = Sun, 1 = Mon, ..., 6 = Sat. Zero means one-time alarm.
    int daysMask = 0;
    bool enabled = true;
};

class AlarmModel : public QAbstractListModel {
    Q_OBJECT
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)
    Q_PROPERTY(int activeCount READ activeCount NOTIFY activeCountChanged)

public:
    enum Roles {
        AlarmIdRole = Qt::UserRole + 1,
        HourRole,
        MinuteRole,
        TimeTextRole,
        LabelRole,
        DaysMaskRole,
        EnabledRole
    };

    explicit AlarmModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    int activeCount() const;
    const QVector<AlarmEntry> &entries() const { return m_alarms; }

    QString addAlarm(int hour, int minute, const QString &label, int daysMask);
    bool toggleAlarm(const QString &id);
    bool deleteAlarm(const QString &id);
    bool disableAlarmAt(int row);

    void loadFromJson(const QByteArray &raw);
    QByteArray toJson() const;

signals:
    void countChanged();
    void activeCountChanged();
    void alarmsMutated();

private:
    QVector<AlarmEntry> m_alarms;
};
