#pragma once

#include <array>
#include <atomic>
#include <cstddef>
#include <optional>
#include <new>
#include <concepts>

namespace lockfree
{

    // Todo: Add tag for dynamic (vector) and static (array) versions
    template< typename T, std::size_t Capacity >
        requires std::is_trivially_constructible_v< T >
    class SpscQueue
    {

        static_assert( Capacity >= 2, "Capacity must be at least 2" );

    public:

        // Producer thread only
        bool push( const T& data )
        {
            // We are acquiring our own threads publish - as a producer we don't care about ordering.
            const std::size_t& producer = m_producer.load( std::memory_order_relaxed );

            // For the consumer we do - so we need an acquire and release; remember, the other thread could be consuming as this "push()" runs
            const std::size_t& consumer = m_consumer.load( std::memory_order_acquire );

            // Handle wrap arounds/full
            if ( Next( producer ) == consumer )
                return false;
               
            m_data[ producer ] = data; 
            m_producer.store( Next( producer ), std::memory_order_release );

            return true;
        }

        // Consumer thread only
        std::optional< T > Pop()
        {
            const std::size_t& consumer = m_consumer.load( std::memory_order_relaxed );

            const std::size_t& producer = m_producer.load( std::memory_order_acquire );

            if ( consumer == producer )
                return std::nullopt;

            T result = std::move( m_data[ consumer ] );

            m_consumer.store( Next( consumer ), std::memory_order_release );

            return result;
        }

        [[ nodiscard ]] bool Empty() const noexcept
        {
            return      m_producer.load( std::memory_order_acquire ) 
                    ==  m_consumer.load( std::memory_order_acquire );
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


        size_t Next( std::size_t i )
        {
            return ( i + 1 ) % Capacity; // Remember we increment and then clamp it to Capacity
        }
    };
}