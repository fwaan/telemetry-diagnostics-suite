#pragma once
#include<shared_mutex>
#include<atomic>
#include"INetworkStat.hpp"
#include"IDeviceRegistry.hpp"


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
     * @brief encapusaletes atomic counters and offers conversion methods for snapshot creation
     * @struct
     */
    struct AtomicSensorStatVector{
        std::array<std::atomic<std::uint64_t>, PACKET_CATEGORIES> counters {}; ///Atomic counters initialized to zero by default 

        /**
         * @brief encapsulator for add
         * @param idx packet type index as a number
         * @attention assumes idx to be validated
         * @param count the number of packets to be added @default = 1
         */
        inline void add(const std::uint8_t idx, const std::uint64_t count = 1) noexcept{ counters[idx].fetch_add(count, std::memory_order_relaxed); }

        /**
         * @brief turns an AtomicSensorStatVector to a @see SensorStatVector
         * @details used for snapshot exportation
         */
        SensorStatVector toSensorStatVector() const noexcept;
    };
    
    /**
     * @struct
     * @brief internal data block for the map
     */
    struct DeviceBlock{
        /// @brief maps the device's sensors to their counts
        std::unordered_map<std::string, AtomicSensorStatVector> sensor_row;
        /// @brief the number of uncategorized discarded packets for the device
        std::atomic<std::uint64_t> uncategorized{0};
    };

    std::unordered_map<std::string, DeviceBlock> sensor_matrix;
    mutable std::shared_mutex mux;

public:

    NetworkStat() = default;
    /// @brief Builds from a device registry
    /// @param registry the registry from which to initialize the stat
    explicit NetworkStat(const IDeviceRegistryReader& registry);

    /// @brief  builds snapshot for the system
    /// @details the snapshot is a copy, not a reference
    /// @see INetworkStatReader
    /// @override
    /// COMPLEXITY: O(D + S) with D number of devices, S number of Sensors 
    StatSnapshot snapshot(std::chrono::system_clock::time_point* timestamp = nullptr) const override;

    /// @brief builds snapshot for the sensor 
    /// @see INetworkStatReader
    /// @details the snapshot is a copy, not a reference
    /// @override
    /// COMPLEXITY: O(1)
    std::optional<SensorStatVector> snapshot(const SensorKey& s_key, std::chrono::system_clock::time_point* timestamp = nullptr) const override;

    /// @brief builds snapshot for the device
    /// @see INetworkStatReader
    /// @details the snapshot is a copy, not a reference
    /// @override
    /// COMPLEXITY: O(1)
    std::optional<DeviceStatSnapshot> snapshot(const std::string& device_id, std::chrono::system_clock::time_point* timestamp = nullptr) const override;

    /// @brief registers count packets of type to the sensor
    /// @see INetworkStatWriter
    /// @see PacketType
    /// @override
    StatCounterCreationOutcome add(const SensorKey& s_key, const PacketType type, const std::uint64_t count = 1) override;

    /// @brief registers count unregistered packets to the device
    /// @see INetworkStatWriter
    /// @override
    bool addUnroutable(const std::string& device_id, const std::uint64_t count = 1) override;

    /// @brief tries to create a track for the specified device
    /// @see INetworkStatWriter
    /// @override
    bool createTrack(const std::string& device_id) override;

    /// @brief tries to create a track for the specified sensor 
    /// @see INetworkStatReader
    /// @override
    SensorTrackCreationOutcome createTrack(const SensorKey& s_key) override;
};