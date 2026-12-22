#pragma once
#include <QAbstractListModel>
#include <QDateTime>
#include <QHash>
#include <QString>
#include <vector>
#include "Analysis.hpp"

/**
 * @class SensorListModel
 * @brief Adapter between the analysis (pure C++) and the QML interface
 *
 * @details QML can't read analysis::Analysis directly, so we need to adapt Analysis::snapshot() to a QAbstractListModel, one row per sensor
 *  with named roles that the delegates can use as properties (mode.sensorId, mode.value...)
 *  refresh() must be called from the GUI thread(most likely by a Qtimer, to rectify later)
 */

class SensorListModel : public QAbstractListModel {
    Q_OBJECT
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)

public:
    enum Role {
        DeviceIdRole = Qt::UserRole + 1, //qua è UserRole +1 per conformità all'utilizzo di Qt, andrebbe bene anche Qt::UserRole ma per convenzione si usa il posto subito dopo
        SensorIdRole,
        ValueRole,
        MinLimitRole,
        MaxLimitRole,
        StatusRole,
        LastArrivalRole
    };
    Q_ENUM(Role)

    explicit SensorListModel(analysis::Analysis& analysis, QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    /// reads a new snapshot from the analysis and notifies QML of what changed
    void refresh();

    /// row of a sensor, -1 if not present (usable from QML)
    Q_INVOKABLE int indexOf(const QString& deviceId, const QString& sensorId) const;

signals:
    void countChanged();

private:
    static QString statusText(analysis::SensorState s);

    analysis::Analysis& analysis_;
    std::vector<analysis::Analysis::SensorSnapshot> rows_;
};