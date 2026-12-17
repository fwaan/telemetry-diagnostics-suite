#pragma once
#include <optional>

/**
* @enum
* @brief represents the possible outcomes of the try_push on a buffer
* @see try_push
*/
enum class PushOutcome{
    OK, ///Push successfull
    FULL, ///The Buffer is full
    CLOSED ///The Buffer is closed
};


/**
 * @author fwaan, giam3tta
* @class Buffer
* @tparam It's a communication packet @see SampleVariant
* @brief queue interface between network(writing) and analysis(reading)
*/

template <typename T>
class Buffer {
    public:
    virtual ~Buffer() = default;
    /**
     * @brief tries to push the element in the buffer
     * @details the push of the element occours if the buffer is open and there is space to effect the insertion
     * makes a signal on the condition variable to alert that an element is available
     * @param item the element to be pushed
     * @returns the code of execution @see PushOutcome
     */
    virtual bool try_push(T item) = 0;

    /**
     * @brief extracts element from the buffer when one is available
     * @details waits for an element to be available on the condition variable, when so, extracts the element form the buffer
     * @returns an option of the package read, std::nullopt if an error occored
     */
    virtual std::optional<T> pop() = 0;

    /**
     * @brief close the buffer
     * @details when the buffer is closed, remaining items may be popped but no new items may be inserted
     */
    virtual void close() = 0;

};
