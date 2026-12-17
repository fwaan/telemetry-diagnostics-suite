#include"Device.hpp"
#include<algorithm>

SensorDeviceCouplingOutcome Device::addSensor(const ISensor& sensor){
    if(sensor.getKey().device_id != this->device_id)
        return SensorDeviceCouplingOutcome::INVALID_DEVICE_ID;

    if(isPartOf(sensor.getKey()))
        return SensorDeviceCouplingOutcome::ALREADY_COUPLED;

    sensors.emplace_back(std::make_unique(sensor));
    return SensorDeviceCouplingOutcome::OK;
}

bool Device::removeSensor(const SensorKey& s_key){
    auto it = std::find(sensors.begin(), sensors.end());
    if(it == sensors.end())
        return false;
    sensors.erase(it);
    return true;
}