#pragma once
#include <optional>

/**
* @class Buffer
* @brief queue interface between network(writing) and analysis(reading)
*/
template <typename T>
class Buffer {
    public:
    virtual ~Buffer() = default;
    
    //tries to push an item in the queue, returns false if the buffer is closed
    virtual bool try_push(T item) = 0;

    virtual std::optional<T> pop() = 0;

    virtual void close() = 0;

};
