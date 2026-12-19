#pragma once
#include<shared_mutex>
#include"INetworkStat.hpp"

/**
 * @author giam3tta
 * 
 * @brief concrete shared NetworkStat based on unordered map
 * @implements INetworkStatReader
 * @implements INetowrkStatWriter
 * @details thread safe with multiple readers allowed
 */
class NetworkStat: public INetworkStatReader, public INetworkStatWriter{
    
    /**
     * @struct
     * @brief internal data block for the map
     */
    struct DeviceBlock{
        /// @brief maps the device's sensors to their counts
        std::unordered_map<std::string, SensorStatVector> sensor_row;
        /// @brief the number of uncategorized discarded packets for the device
        std::uint64_t uncategorized;
    };

    std::unordered_map<std::string, DeviceBlock> sensor_matrix;
    mutable std::shared_mutex mux;

public:

    /// @brief  builds snapshot for the system
    /// @see INetworkStatReader
    /// @override
    /// COMPLEXITY: O(D + S) with D number of devices, S number of Sensors 
    StatSnapshot snapshot(std::chrono::system_clock::time_point* timestamp = nullptr) const override;

    /// @brief builds snapshot for the sensor 
    /// @see INetworkStatReader
    /// @override
    /// COMPLEXITY: O(1)
    std::optional<SensorStatVector> snapshot(const SensorKey& s_key, std::chrono::system_clock::time_point* timestamp = nullptr) const override;

    /// @brief builds snapshot for the device
    /// @see INetworkStatReader
    /// @override
    /// COMPLEXITY: O(1)
    std::optional<DeviceStatSnapshot> snapshot(const std::string& device_id, std::chrono::system_clock::time_point* timestamp = nullptr) const override;

    /// @brief registers count packets of type to the sensor
    /// @see INetworkStatWriter
    /// @see PacketType
    /// @override
    bool add(const SensorKey& s_key, const PacketType type, const std::uint64_t count = 1) override;

    /// @brief registers count unregistered packets to the device
    /// @see INetworkStatWriter
    /// @override
    bool addUnroutable(const std::string& device_id, const std::uint64_t count = 1) override;
};