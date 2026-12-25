#pragma once

#include <cstddef>
#include <cstdint>
#include "constants.hpp"

// flat hashmap with linear probing with robinhood hashing scheme
namespace matcha {
  enum class upsert_result {
    S_INSERT, S_UPDATE,
    F_FULL
  };

  class map {
    public:
      using key_type = uint64_t;
      using value_type = uint32_t;
      static constexpr uint64_t k_capacity = 2 * ARENA_SLOTS;

      static_assert(k_capacity > 0 && ((k_capacity & (k_capacity - 1)) == 0),
          "Capacity != 2**n");

    private:
      struct slot {
        key_type key;     // key      
        value_type value; // value
        uint32_t dfh;     // distance from home for each key
      };

      slot* m_slots = nullptr;
      std::size_t m_size = 0;

    public:
      // @ctors and dtor
      map();
      ~map();
      map(const map&)             = delete;
      map& operator=(const map&)  = delete;
      map(map&&)                  = delete;
      map& operator=(map&&)       = delete;

      // @getters
      bool contains(key_type key) const noexcept;
      value_type operator[](key_type key) const noexcept;

      // @upserter and deleter
      upsert_result insert(key_type key, value_type value) noexcept;
      bool erase(key_type key) noexcept;
  };
}
