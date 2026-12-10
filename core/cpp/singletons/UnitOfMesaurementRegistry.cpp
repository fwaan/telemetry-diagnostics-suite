#include"UnitOfMesaurementRegistry.hpp"


unit_of_mesaurement_id_t UnitOfMesaurementRegistry::getCount() const{
    std::shared_lock<std::shared_mutex> lock(mux);
    return count;
}

unit_of_mesaurement_id_t UnitOfMesaurementRegistry::getOrCreateId(const std::string& unit_of_mesaurement){
    std::unique_lock<std::shared_mutex> lock(mux);

    auto it = toId.find(unit_of_mesaurement);
    if(it != toId.end())
        return it->second;

    const unit_of_mesaurement_id_t new_id = count++;
    toId[unit_of_mesaurement] = new_id;
    toString[new_id] = unit_of_mesaurement;

    return new_id;
    
}

std::optional<unit_of_mesaurement_id_t> UnitOfMesaurementRegistry::getId(const std::string& unit_of_mesaurement) const{
    std::shared_lock<std::shared_mutex> lock(mux);
    auto it = toId.find(unit_of_mesaurement);
    if(it == toId.end())
        return std::nullopt;
    return it->second;
}