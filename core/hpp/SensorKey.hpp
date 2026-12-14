#pragma once
#include<string>
#include<boost/functional/hash.hpp>

/**
 * @author giam3tta
 * 
 * @struct 
 * @brief represents the "primary key" of a given sensor
 * 
 * @details it is the pair sensor_key and the device_key, unique indentifier of the device of which the sensor is part of
 * 
 */

struct SensorKey{
    std::string device_id; ///Id of the device
    std::string sensor_id; ///Id of the sensor

    bool operator==(const SensorKey& other) const {
        return device_id == other.device_id && sensor_id == other.sensor_id;
    }
};

/**
 * Making the SensorKey Hashable
 * 
 */

namespace std{

    template<>
    struct hash<SensorKey>{
        std::size_t operator()(const SensorKey& k) const{
            std::size_t seed = 0;
            boost::hash_combine(seed, k.device_id);
            boost::hash_combine(seed, k.sensor_id);
            return seed;
        }
    };
}