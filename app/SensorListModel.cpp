#include "SensorListModel.hpp"
#include <algorithm>
#include <chrono>

SensorListModel::SensorListModel(analysis::Analysis& analysis, QObject* parent) : QAbstractListModel(parent), analysis_(analysis) {}

int SensorListModel::rowCount(const QModelIndex& parent) const {
    /// se è valido, cioè l'indice punta a una riga vera non avrà figli quindi restituisce 0, se è falso restituirà la radice, cioè tutti i sensori
    return parent.isValid() ? 0 : static_cast<int>(rows_.size());
}

QVariant SensorListModel::data(const QModelIndex& index, int role) const {
    /// tutti i controlli nel caso l'indice non punti a una riga
    if (!index.isValid() || index.row() < 0 || index.row() >= rowCount()){
        return {};
    }

    const auto& s = rows_[static_cast<std::size_t>(index.row())];
    switch (role) {
        case DeviceIdRole: return QString::fromStdString(s.key.device_id);
        case SensorIdRole: return QString::fromStdString(s.key.sensor_id);
        case ValueRole: return s.value;
        case MinLimitRole: return s.min;
        case MaxLimitRole: return s.max;
        case StatusRole: return statusText(s.state);
        case LastArrivalRole: {
            if(!s.last_arrival) return {};
            const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(s.last_arrival->time_since_epoch()).count();
            return QDateTime::fromMSecsSinceEpoch(ms);
        }
    }
    return {};
}

QHash<int,QByteArray> SensorListModel::roleNames() const {
    return {
        {DeviceIdRole, "deviceId"},
        {SensorIdRole, "sensorId"},
        {ValueRole, "value"},
        {MinLimitRole, "minLimit"},
        {MaxLimitRole, "maxLimit"},
        {StatusRole, "status"},
        {LastArrivalRole, "lastArrival"},
        };
}

void SensorListModel::refresh() {
    auto fresh = analysis_.snapshot();

    ///snapshot() comes from an unordered_map, the sorting will keep the rows in a stable order
    std::sort(fresh.begin(), fresh.end(), [](const auto& a, const auto& b) {
        ///device order check before sensor check
        if(a.key.device_id != b.key.device_id) {
            return a.key.device_id < b.key.device_id;
        }
        return a.key.sensor_id < b.key.sensor_id;
    });

    const bool sameSensors = fresh.size() == rows_.size() && std::equal(fresh.begin(), fresh.end(), rows_.begin(), [](const auto& a, const auto& b) {
                                 return a.key == b.key;
                             });

    if (sameSensors) {
        rows_ = std::move(fresh);
        if (!rows_.empty()) {
            emit dataChanged(index(0), index(rowCount() - 1), {ValueRole, MinLimitRole, MaxLimitRole, StatusRole, LastArrivalRole});
        }
        return;
    }

    // if sensors are added or removed, the whole list gets rebuilt
    beginResetModel();
    rows_ = std::move(fresh);
    endResetModel();
    emit countChanged();
}

int SensorListModel::indexOf(const QString& deviceId, const QString& sensorId) const {
    const auto d = deviceId.toStdString();
    const auto s = sensorId.toStdString();
    for (std::size_t i = 0; i < rows_.size(); ++i) {
        if (rows_[i].key.device_id == d && rows_[i].key.sensor_id == s) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

QString SensorListModel::statusText(analysis::SensorState s) {
    // lowercase like the strings in QML @see Theme.statusColor
    switch (s) {
        case  analysis::SensorState::Ok: return QStringLiteral("ok");
        case analysis::SensorState::Warning: return QStringLiteral("warning");
        case analysis::SensorState::Critical: return QStringLiteral("critical");
        case analysis::SensorState::Stale: return QStringLiteral("stale");
    }
    return QStringLiteral("?");
}