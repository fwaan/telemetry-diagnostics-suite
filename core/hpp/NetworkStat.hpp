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
    /// @brief number of packets of which a device could not be coupled
    std::atomic<std::uint64_t> uncategorized{0};
    mutable std::shared_mutex mux;

public:

    NetworkStat() = default;
    /// @brief Builds from a device registry
    /// @param registry the registry from which to initialize the stat
    explicit NetworkStat(const IDeviceRegistryReader& registry);

    /** 
     * @brief  builds snapshot for the system
     * @details the snapshot is a copy, not a reference
     * @see INetworkStatReader
     *  @override
     * @warning the resulting snapshot is not a valid picture of the system. Because the method to register packets uses a shared lock, (data race avoided with atomic)
     * and also the snapshot uses a shared lock to maximaze concurrency, the very concrete edge case for wich one of the sensors in the system is being
     * updated whilst the snapshot is being built resulting in a snapshot of different statuses of the network CAN OCCOUR.
     * However such an implementation is maintained because the inaccuracy that can arise and be mesaured in a 1Hz system is supposed to be neglectable
     * Should the system requirements change, a different version of the snapshot should be designed.
     * If the only concern is to get an authentic snapshot of the system, the only change that should be done is to change the shared lock in this function
     * into a unique lock
     * For the reasons explained above this was not done and the function was kept on shared lock, if need so, please request the change
     * COMPLEXITY: O(D + S) with D number of devices, S number of Sensors 
    */
    StatSnapshot snapshot(std::chrono::system_clock::time_point* timestamp = nullptr) const override;

    /// @brief builds snapshot for the sensor 
    /// @see INetworkStatReader
    /// @details the snapshot is a copy, not a reference
    /// @override
    /// @warning the resulting snapshot is not punctual, for further informations see snapshot(std::chrono::system_clock:time_point*)
    /// COMPLEXITY: O(1)
    std::optional<SensorStatVector> snapshot(const SensorKey& s_key, std::chrono::system_clock::time_point* timestamp = nullptr) const override;

    /// @brief builds snapshot for the device
    /// @see INetworkStatReader
    /// @details the snapshot is a copy, not a reference
    /// @override
    /// @warning the resulting snapshot is not punctual, for further informations see snapshot(std::chrono::system_clock:time_point*)
    /// COMPLEXITY: O(1)
    std::optional<DeviceStatSnapshot> snapshot(const std::string& device_id, std::chrono::system_clock::time_point* timestamp = nullptr) const override;

    /// @brief registers count packets of type to the sensor
    /// @see INetworkStatWriter
    /// @see PacketType
    /// @override
    StatCounterCreationOutcome add(const SensorKey& s_key, const PacketType type, const std::uint64_t count = 1) override;

    /// @brief registers count unroutable packets to the device
    /// @see INetworkStatWriter
    /// @override
    bool addUnroutable(const std::string& device_id, const std::uint64_t count = 1) override;

    /// @brief registers count unroutable packets to the network
    /// @see INetworkStatWriter
    /// @override
    inline std::uint64_t addUnroutable(const std::uint64_t count = 1) override { return uncategorized.fetch_add(count, std::memory_order_relaxed); };

    /// @brief tries to create a track for the specified device
    /// @see INetworkStatWriter
    /// @override
    bool createTrack(const std::string& device_id) override;

    /// @brief tries to create a track for the specified sensor 
    /// @see INetworkStatWriter
    /// @override
    StatUpdateOutcome createTrack(const SensorKey& s_key) override;
};