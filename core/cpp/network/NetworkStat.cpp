#include"NetworkStat.hpp"


SensorStatVector NetworkStat::AtomicSensorStatVector::toSensorStatVector() const noexcept{
    SensorStatVector v{};
    for(std::size_t i = 0; i < PACKET_CATEGORIES; i++)
        v[i] = counters[i].load(std::memory_order_relaxed);
    return v;
}

NetworkStat::NetworkStat(const IDeviceRegistryReader& registry){
    std::unique_lock<std::shared_mutex> lock(mux);
    auto devices = registry.findAll();
    if(devices.has_value())
        for(const auto& d: devices.value()){
            auto [created_it, created] = sensor_matrix.try_emplace(d->getId());
            for(const auto& s: d->getSensors())
                created_it->second.sensor_row.try_emplace(s->getKey().sensor_id);
        }
}

StatSnapshot NetworkStat::snapshot(std::chrono::system_clock::time_point* timestamp) const {
    std::shared_lock<std::shared_mutex> lock(mux);

    if(timestamp)
        *timestamp = std::chrono::system_clock::now();
    
    StatSnapshot ss;
    ss.uncategorized.reserve(sensor_matrix.size());
    for(const auto& d: sensor_matrix){
        const std::string& id = d.first;
        ss.uncategorized.emplace(id, d.second.uncategorized.load(std::memory_order_relaxed));
        for(const auto& s: d.second.sensor_row){
            SensorKey key{
                id,
                s.first
            };
            ss.sensors_matrix.emplace(key, s.second.toSensorStatVector());
        }
    }

    return ss;
}

std::optional<SensorStatVector> NetworkStat::snapshot(const SensorKey& s_key, std::chrono::system_clock::time_point* timestamp) const {
    std::shared_lock<std::shared_mutex> lock(mux);

    if(timestamp)
        *timestamp = std::chrono::system_clock::now();

    auto dev_it = sensor_matrix.find(s_key.device_id);
    if(dev_it == sensor_matrix.end())
        return std::nullopt;

    auto sensor_it = dev_it->second.sensor_row.find(s_key.sensor_id);
    if(sensor_it == dev_it->second.sensor_row.end())
        return std::nullopt;

    return sensor_it->second.toSensorStatVector();
}

std::optional<DeviceStatSnapshot> NetworkStat::snapshot(const std::string& device_id, std::chrono::system_clock::time_point* timestamp) const {
    std::shared_lock<std::shared_mutex> lock(mux);

    if(timestamp)
        *timestamp = std::chrono::system_clock::now();

    auto dev_it = sensor_matrix.find(device_id);
    if(dev_it == sensor_matrix.end())
        return std::nullopt;

    DeviceStatSnapshot dss{
        device_id,
        {},
        dev_it->second.uncategorized.load(std::memory_order_relaxed)
    };

    dss.sensor_matrix.reserve(dev_it->second.sensor_row.size());
    for(const auto& s: dev_it->second.sensor_row)
        dss.sensor_matrix.emplace(s.first, s.second.toSensorStatVector());
    return dss;
}

StatCounterCreationOutcome NetworkStat::add(const SensorKey& s_key, const PacketType type, const std::uint64_t count){
    const std::uint8_t idx = static_cast<std::uint8_t>(type);
    if(idx >= PACKET_CATEGORIES)
        return StatCounterCreationOutcome::INVALID_PACKET_TYPE;

    std::shared_lock<std::shared_mutex> lock(mux);

    auto dev_it = sensor_matrix.find(s_key.device_id);
    if(dev_it == sensor_matrix.end())
        return StatCounterCreationOutcome::DEVICE_NOT_FOUND;

    auto sensor_it = dev_it->second.sensor_row.find(s_key.sensor_id);
    if(sensor_it == dev_it->second.sensor_row.end())
        return StatCounterCreationOutcome::SENSOR_NOT_FOUND;

    sensor_it->second.add(idx, count);
    return StatCounterCreationOutcome::OK;   
}

bool NetworkStat::addUnroutable(const std::string& device_id, const std::uint64_t count){

    std::shared_lock<std::shared_mutex> lock(mux);
    auto dev_it = sensor_matrix.find(device_id);
    if(dev_it == sensor_matrix.end())
        return false;

    dev_it->second.uncategorized.fetch_add(count, std::memory_order_relaxed);
    return true;
}

bool NetworkStat::createTrack(const std::string& device_id){
    std::unique_lock<std::shared_mutex> lock(mux);
    auto [it, created] = sensor_matrix.try_emplace(device_id);
    return created;
}

SensorTrackCreationOutcome NetworkStat::createTrack(const SensorKey& s_key){
    std::unique_lock<std::shared_mutex> lock(mux);

    auto dev_it = sensor_matrix.find(s_key.device_id);
    if(dev_it == sensor_matrix.end())
        return SensorTrackCreationOutcome::DEVICE_NOT_FOUND;

    auto [sensor_it, created] = dev_it->second.sensor_row.try_emplace(s_key.sensor_id);
    return (created) ? SensorTrackCreationOutcome::OK : SensorTrackCreationOutcome::SENSOR_ALREADY_TRACKED;
}