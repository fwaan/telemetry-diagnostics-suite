#include"UnitOfMeasurementRegistry.hpp"


unit_of_measurement_id_t UnitOfMeasurementRegistry::getCount() const{
    std::shared_lock<std::shared_mutex> lock(mux);
    return count;
}

unit_of_measurement_id_t UnitOfMeasurementRegistry::getOrCreateId(const std::string& unit_of_measurement){
    std::unique_lock<std::shared_mutex> lock(mux);

    auto it = toId.find(unit_of_measurement);
    if(it != toId.end())
        return it->second;

    const unit_of_measurement_id_t new_id = count++;
    toId[unit_of_measurement] = new_id;
    toString[new_id] = unit_of_measurement;

    return new_id;
    
}

std::optional<unit_of_measurement_id_t> UnitOfMeasurementRegistry::getId(const std::string& unit_of_measurement) const{
    std::shared_lock<std::shared_mutex> lock(mux);
    auto it = toId.find(unit_of_measurement);
    if(it == toId.end())
        return std::nullopt;
    return it->second;
}

std::optional<std::string> UnitOfMeasurementRegistry::getUnit(unit_of_measurement_id_t id) const{
    std::shared_lock<std::shared_mutex> lock(mux);
    auto it = toString.find(id);
    if(it == toString.end())
        return std::nullopt;
    return it->second;
}