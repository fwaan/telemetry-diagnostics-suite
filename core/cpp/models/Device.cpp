#include"Device.hpp"

SensorDeviceCouplingOutcome Device::addSensor(const ISensor& sensor){
    if(sensor.getKey().device_id != this->device_id)
        return SensorDeviceCouplingOutcome::INVALID_DEVICE_ID;

    if(isPartOf(sensor.getKey()))
        return SensorDeviceCouplingOutcome::ALREADY_COUPLED;

    sensors.emplace_back(std::make_unique<ISensor>(sensor));
    return SensorDeviceCouplingOutcome::OK;
}

bool Device::removeSensor(const SensorKey& s_key){
    auto it = std::find_if(sensors.begin(), sensors.end(), [s_key](const auto& ptr){
        return *ptr == s_key;
    });
    if(it == sensors.end())
        return false;
    sensors.erase(it);
    return true;
}

std::optional<std::reference_wrapper<const ISensor>> Device::getSensor(const SensorKey& s_key){
    auto it = std::find_if(sensors.begin(), sensors.end(), [s_key](const auto& ptr){
        return *ptr == s_key;
    });
    if(it == sensors.end())
        return std::nullopt;
    return **it;
}