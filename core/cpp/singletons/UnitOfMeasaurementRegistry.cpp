#include"UnitOfMeasaurementRegistry.hpp"


unit_of_measaurement_id_t UnitOfMeasaurementRegistry::getCount() const{
    std::shared_lock<std::shared_mutex> lock(mux);
    return count;
}

unit_of_measaurement_id_t UnitOfMeasaurementRegistry::getOrCreateId(const std::string& unit_of_measaurement){
    std::unique_lock<std::shared_mutex> lock(mux);

    auto it = toId.find(unit_of_measaurement);
    if(it != toId.end())
        return it->second;

    const unit_of_measaurement_id_t new_id = count++;
    toId[unit_of_measaurement] = new_id;
    toString[new_id] = unit_of_measaurement;

    return new_id;
    
}

std::optional<unit_of_measaurement_id_t> UnitOfMeasaurementRegistry::getId(const std::string& unit_of_measaurement) const{
    std::shared_lock<std::shared_mutex> lock(mux);
    auto it = toId.find(unit_of_measaurement);
    if(it == toId.end())
        return std::nullopt;
    return it->second;
}

std::optional<std::string> UnitOfMeasaurementRegistry::getUnit(unit_of_measaurement_id_t id) const{
    std::shared_lock<std::shared_mutex> lock(mux);
    auto it = toString.find(id);
    if(it == toString.end())
        return std::nullopt;
    return it->second;
}