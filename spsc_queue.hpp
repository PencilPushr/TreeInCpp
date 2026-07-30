#pragma once

#include <array>
#include <atomic>
#include <cstddef>
#include <optional>

namespace lockfree
{

    // Todo: Add tag for dynamic (vector) and static (array) versions
    template< typename T, std::size_t Capacity >
    class SpscQueue
    {

        static_assert( Capacity >= 2, "Capacity must be at least 2" );

    public:

        // Producer thread only
        bool push( const T& data )
        {
            const auto 
        }

        // Consumer thread only
        std::optional< T > Pop()
        {

        }

        [[ nodiscard ]] bool Empty() const noexcept
        {
            return m_data.empty();
        }

    private:
        std::array< T, Capacity > m_data;

        // Use std::hardware_destructive_interference_size (or default to 64 bytes)
    #if defined(__cpp_lib_hardware_interference_size)
        static constexpr std::size_t CacheLineSize = std::hardware_destructive_interference_size;
    #else
        static constexpr std::size_t CacheLineSize = 64;
    #endif

        alignas( CacheLineSize ) std::atomic< std::size_t > m_producer = 0;
        alignas( CacheLineSize ) std::atomic< std::size_t > m_consumer = 0;

    }


}