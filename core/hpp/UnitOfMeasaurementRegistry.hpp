#pragma once
#include<unordered_map>
#include<string>
#include<cstdint>
#include<shared_mutex>
#include<optional>
#include<mutex>

using unit_of_measaurement_id_t = std::uint16_t;

/**
 * @author giam3tta
 * 
 * @brief Keeps track dynamically of the units of mesaure in the system
 * 
 * 
 * 
 * @details Singleton that keeps a table of every Unit of Mesaure used in the system
 * it acts as a dynamic enum as a static one would have required to enumerate in advance
 * every possible unit of mesaure that a sensor may have. 
 * With this approach, when a new Unit of measaure previously unbeknownst to the program is instantiated
 * throgh the declaration of a new Sensor, it is recorded in the registry, and an id is given to it
 * to ensure the ease of operation and the speed of confrontations
 * 
 * unordered maps are used to keep the time complexity low.
 * 
 * @warning Multiple references to the same unit of mesaure espressed in different ways
 * (@a eg: "°C", "C°", "Celsius", "°Celsius" ...) WILL RESULT in multiple ids for the same
 * unit.
 * 
 */

class UnitOfMeasaurementRegistry{
    std::unordered_map<std::string, unit_of_measaurement_id_t> toId; ///maps unit to its id
    std::unordered_map<unit_of_measaurement_id_t, std::string> toString; ///maps id to its unit
    unit_of_measaurement_id_t count = 0; //counts the number of unit recorded, also the id of the next new unit
    mutable std::shared_mutex mux;

    UnitOfMeasaurementRegistry() = default;
    ~UnitOfMeasaurementRegistry() = default;
    

public:

    UnitOfMeasaurementRegistry(UnitOfMeasaurementRegistry&) = delete;
    UnitOfMeasaurementRegistry& operator=(UnitOfMeasaurementRegistry&) = delete;

    static UnitOfMeasaurementRegistry& getInstance(){
        static UnitOfMeasaurementRegistry instance;
        return instance;
    }

    unit_of_measaurement_id_t getCount() const;


    /**
     * @brief finds the id of the unit of mesaurement, if the unit has not been yet registered, it is added to the map
     * 
     * @param unit_of_mesaurement the unit of mesaurement to be found or added
     * 
     * @returns the id of the unit passed
     */
    unit_of_measaurement_id_t getOrCreateId(const std::string& unit_of_measaurement);

    /**
     * 
     * @brief finds the id of the unit of mesaurement
     * 
     * @param unit_of_measaurement the unit of mesaurement to be found
     * 
     * @returns optional containing the id of the unit passed or nullopt if not found
     */
    std::optional<unit_of_measaurement_id_t> getId(const std::string& unit_of_mesaurament) const;

    /**
     * @brief gets the unit from the id
     * 
     * @param id of the unit to be found
     * 
     * @returns optional containing the name of the unit of mesaure as a string if present or nullopt if not found
     * note that a hard copy has to be passed in order to to maintain thread safety
     */
    std::optional<std::string> getUnit(unit_of_measaurement_id_t id) const;

};