#include "map.hpp"
#include <sys/mman.h>
#include <algorithm>
#include <cstdint>
#include <stdexcept>
#include "constants.hpp"

namespace matcha {
  uint32_t hash(uint64_t key) {
    return ((key * 0x9e3779b97f4a7c15)
        >> (__builtin_clzll(map::k_capacity) + 1));
  }

  map::map() {
    void *arena = mmap(
        nullptr, k_capacity * sizeof(slot), PROT_READ | PROT_WRITE,
        MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (arena == (void *)(-1)) {
      throw std::runtime_error("Failed to mmap memory.");
    }

    // no need to initialise with zeros, MAP_ANONYMOUS implies it is done
    m_slots = static_cast<slot *>(arena);
    m_size = 0;
  }

  map::~map() {
    if (m_slots) {
      munmap(m_slots, k_capacity * sizeof(slot));
      m_slots = nullptr;
    }
  }

  bool map::contains(key_type key) const noexcept {
    return (*this)[key] != INVALID_IDX;
  }

  map::value_type map::operator[](key_type key) const noexcept {
    slot probe_slot = {
      .key    = key,
      .value  = INVALID_IDX,
      .dfh    = 1
    };

    auto curr = hash(key);
    while (true) {
      auto cnd = m_slots[curr];
      if (probe_slot.dfh > cnd.dfh) {
        break;            // key cannot exist in this case
                          // as it would have displaced
                          // current key during insertion
      }
      if (cnd.key == key) {
        probe_slot = cnd; // key found
        break;
      }

      probe_slot.dfh++;
      curr = (curr + 1) & (k_capacity - 1);
    }

    return probe_slot.value;
  }


  upsert_result map::insert(key_type key, value_type value) noexcept {
    slot probe_slot = {
      .key   = key,
      .value = value,
      .dfh   = 1
    };

    auto curr = hash(key);
    while (true) {
      auto& cnd = m_slots[curr];
      if (cnd.dfh == 0) {
        if (m_size == ARENA_SLOTS) return upsert_result::F_FULL;
        cnd = probe_slot;
        m_size++;
        return upsert_result::S_INSERT;
      }
      if (cnd.key == key) {
        cnd = probe_slot;
        return upsert_result::S_UPDATE;
      }
      if (probe_slot.dfh > cnd.dfh) {
        if (m_size == ARENA_SLOTS) return upsert_result::F_FULL;
        std::swap(probe_slot, cnd);
        break;
      }
      probe_slot.dfh++;
      curr = (curr + 1) & (k_capacity - 1);
    }

    // probe_slot now holds a displaced key.
    while (true) {
      probe_slot.dfh++;
      curr = (curr + 1) & (k_capacity - 1);
      auto& cnd = m_slots[curr];
      if (cnd.dfh == 0) {
        cnd = probe_slot;
        m_size++;
        return upsert_result::S_INSERT;
      }
      if (probe_slot.dfh > cnd.dfh) {
        std::swap(probe_slot, cnd);
      }
    }
  }

  bool map::erase(key_type key) noexcept {
    uint32_t probe_dfh = 1;
    auto curr = hash(key);

    while (true) {
      auto& cnd = m_slots[curr];
      if (probe_dfh > cnd.dfh) {
        return false;
      }
      if (cnd.key == key) {
        break;
      }
      probe_dfh++;
      curr = (curr + 1) & (k_capacity - 1);
    }

    while (true) {
      auto next = (curr + 1) & (k_capacity - 1);
      auto& next_slot = m_slots[next];
      if (next_slot.dfh <= 1) {
        m_slots[curr].dfh = 0;
        --m_size;
        return true;
      }
      m_slots[curr] = {
        .key   = next_slot.key,
        .value = next_slot.value,
        .dfh   = next_slot.dfh - 1
      };
      curr = next;
    }
  }

}
