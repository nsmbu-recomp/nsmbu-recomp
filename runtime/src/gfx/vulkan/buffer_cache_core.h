

#pragma once
#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstring>
#include <map>
#include <unordered_map>
#include <vector>

#include "core/env.h"
#include "core/write_watch.h"

namespace gfxvk::bufcache {

bool odin_take_range_allocate(
    int count,
    const uint64_t* off,
    const uint64_t* len,
    const uint64_t* seq,
    uint64_t size,
    uint64_t used,
    uint64_t* out_offset,
    uint64_t* out_used,
    uint64_t* new_off,
    uint64_t* new_len,
    uint64_t* new_seq,
    int new_cap,
    int* new_count);
void odin_compare_range_allocate(
    const uint64_t* off,
    const uint64_t* len,
    const uint64_t* seq,
    int count,
    uint64_t size,
    uint64_t used,
    uint64_t cxx_offset,
    uint64_t cxx_used,
    const uint64_t* cxx_off,
    const uint64_t* cxx_len,
    int cxx_count);
bool odin_take_range_release(
    int count,
    const uint64_t* off,
    const uint64_t* len,
    const uint64_t* seq,
    uint64_t rel_off,
    uint64_t rel_size,
    uint64_t used,
    uint64_t* out_used,
    uint64_t* new_off,
    uint64_t* new_len,
    uint64_t* new_seq,
    int new_cap,
    int* new_count);
void odin_compare_range_release(
    const uint64_t* off,
    const uint64_t* len,
    const uint64_t* seq,
    int count,
    uint64_t rel_off,
    uint64_t rel_size,
    uint64_t used,
    uint64_t cxx_used,
    const uint64_t* cxx_off,
    const uint64_t* cxx_len,
    int cxx_count);
bool odin_take_range_reset(
    uint64_t capacity,
    uint64_t* out_used,
    uint64_t* out_capacity,
    uint64_t* new_off,
    uint64_t* new_len,
    uint64_t* new_seq,
    int new_cap,
    int* new_count);
void odin_compare_range_reset(
    uint64_t capacity,
    uint64_t cxx_used,
    uint64_t cxx_capacity,
    const uint64_t* cxx_off,
    const uint64_t* cxx_len,
    int cxx_count);
bool odin_take_key_hash(uint32_t addr, uint32_t kind, uint64_t params, uint32_t extra, uint64_t* out);
void odin_compare_key_hash(uint32_t addr, uint32_t kind, uint64_t params, uint32_t extra, uint64_t cxx);
bool odin_take_key_eq(
    uint32_t addr,
    uint32_t kind,
    uint64_t params,
    uint32_t extra,
    uint32_t other_addr,
    uint32_t other_kind,
    uint64_t other_params,
    uint32_t other_extra,
    bool* out);
void odin_compare_key_eq(
    uint32_t addr,
    uint32_t kind,
    uint64_t params,
    uint32_t extra,
    uint32_t other_addr,
    uint32_t other_kind,
    uint64_t other_params,
    uint32_t other_extra,
    bool cxx);
bool odin_take_idle(uint64_t lastUse, uint64_t frame, uint64_t until, bool* out);
void odin_compare_idle(uint64_t lastUse, uint64_t frame, uint64_t until, bool cxx);
bool odin_take_resident_target(uint64_t budget, uint64_t* out);
void odin_compare_resident_target(uint64_t budget, uint64_t cxx);
bool odin_take_sweep(bool over, uint64_t frame, uint64_t lastSweep, bool* out);
void odin_compare_sweep(bool over, uint64_t frame, uint64_t lastSweep, bool cxx);
bool odin_take_classify(bool inserted, bool valid, bool epoch_ok, bool fits, bool current_ok, int* out);
void odin_compare_classify(bool inserted, bool valid, bool epoch_ok, bool fits, bool current_ok, int cxx);
bool odin_take_bypass_or_miss(uint64_t frame, uint64_t until, int* out);
void odin_compare_bypass_or_miss(uint64_t frame, uint64_t until, int cxx);
bool odin_take_memo_slot(uint32_t addr, uint32_t* out);
void odin_compare_memo_slot(uint32_t addr, uint32_t cxx);
bool odin_take_over_budget(uint64_t resident, uint64_t budget, bool pressure, bool* out);
void odin_compare_over_budget(uint64_t resident, uint64_t budget, bool pressure, bool cxx);
bool odin_take_lru_candidate(bool valid, uint64_t lastUse, uint64_t frame, bool* out);
void odin_compare_lru_candidate(bool valid, uint64_t lastUse, uint64_t frame, bool cxx);
bool odin_take_under_target(uint64_t resident, uint64_t target, bool* out);
void odin_compare_under_target(uint64_t resident, uint64_t target, bool cxx);
bool odin_take_lru_order(const uint64_t* lastUse, int count, int* order);
void odin_compare_lru_order(const uint64_t* lastUse, int count, const int* cxx);
bool odin_take_round(uint64_t n, uint64_t* out);
void odin_compare_round(uint64_t n, uint64_t cxx);
bool odin_take_verify(
    const uint8_t* expected,
    const uint8_t* have,
    uint32_t n,
    bool raced,
    bool* out_ok,
    uint32_t* out_diff);
void odin_compare_verify(
    const uint8_t* expected,
    const uint8_t* have,
    uint32_t n,
    bool raced,
    bool cxx_ok,
    uint32_t cxx_diff);
bool odin_take_note_write(
    uint64_t frame,
    uint64_t uploadFrame,
    uint32_t churn,
    uint32_t backoffs,
    uint64_t until,
    uint32_t* out_churn,
    uint32_t* out_backoffs,
    uint64_t* out_until,
    bool* out_dynamic);
void odin_compare_note_write(
    uint64_t frame,
    uint64_t uploadFrame,
    uint32_t churn,
    uint32_t backoffs,
    uint64_t until,
    bool cxx_dynamic,
    uint32_t cxx_churn,
    uint32_t cxx_backoffs,
    uint64_t cxx_until);
bool odin_take_current(uint64_t seq, uint64_t checked, bool changed, bool* out_ok, uint64_t* out_checked);
void odin_compare_current(uint64_t seq, uint64_t checked, bool changed, bool cxx_ok, uint64_t cxx_checked);

class RangeAllocator {
 public:
  static constexpr uint64_t kFail = ~uint64_t{0};
  explicit RangeAllocator(uint64_t capacity = 0) { reset(capacity); }
  void reset(uint64_t capacity) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
      uint64_t odin_used = 0, odin_capacity = 0;
      uint64_t new_off = 0, new_len = 0, new_seq = 0;
      int new_count = 0;
      if (odin_take_range_reset(
              capacity, &odin_used, &odin_capacity, &new_off, &new_len, &new_seq, 1, &new_count)) {
        byOffset_.clear();
        bySize_.clear();
        used_ = odin_used;
        capacity_ = odin_capacity;
        if (new_count == 1)
          insert(new_off, new_len);
        return;
      }
    }
    env::odin_only_note_fallback();
    reset_cxx(capacity);
    NSMBU_IF_ODIN(env::odin_compare_on()) {
      std::vector<uint64_t> after_off, after_len;
      uint64_t after_seq = 0;
      for (auto it = bySize_.begin(); it != bySize_.end(); ++it, ++after_seq) {
        after_off.push_back(it->second);
        after_len.push_back(it->first);
      }
      odin_compare_range_reset(
          capacity, used_, capacity_, after_off.data(), after_len.data(), (int)after_off.size());
    }
  }
  uint64_t allocate(uint64_t size) {
    std::vector<uint64_t> off, len, seq;
    uint64_t next_seq = 0;
    for (auto it = bySize_.begin(); it != bySize_.end(); ++it, ++next_seq) {
      off.push_back(it->second);
      len.push_back(it->first);
      seq.push_back(next_seq);
    }
    const int count = (int)off.size();
    const uint64_t used_before = used_;
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
      uint64_t odin_offset = 0, odin_used = 0;
      std::vector<uint64_t> new_off(count), new_len(count), new_seq(count);
      int new_count = 0;
      if (odin_take_range_allocate(
              count,
              off.data(),
              len.data(),
              seq.data(),
              size,
              used_before,
              &odin_offset,
              &odin_used,
              new_off.data(),
              new_len.data(),
              new_seq.data(),
              count,
              &new_count)) {
        byOffset_.clear();
        bySize_.clear();
        used_ = odin_used;
        std::vector<int> order(new_count);
        for (int i = 0; i < new_count; ++i)
          order[i] = i;
        std::sort(order.begin(), order.end(), [&](int a, int b) { return new_seq[a] < new_seq[b]; });
        for (int i : order)
          insert(new_off[i], new_len[i]);
        return odin_offset;
      }
    }
    env::odin_only_note_fallback();
    const uint64_t cxx_offset = allocate_cxx(size);
    NSMBU_IF_ODIN(env::odin_compare_on()) {
      std::vector<uint64_t> after_off, after_len;
      uint64_t after_seq = 0;
      for (auto it = bySize_.begin(); it != bySize_.end(); ++it, ++after_seq) {
        after_off.push_back(it->second);
        after_len.push_back(it->first);
      }
      odin_compare_range_allocate(
          off.data(),
          len.data(),
          seq.data(),
          count,
          size,
          used_before,
          cxx_offset,
          used_,
          after_off.data(),
          after_len.data(),
          (int)after_off.size());
    }
    return cxx_offset;
  }
  void release(uint64_t offset, uint64_t size) {
    std::vector<uint64_t> off, len, seq;
    uint64_t next_seq = 0;
    for (auto it = bySize_.begin(); it != bySize_.end(); ++it, ++next_seq) {
      off.push_back(it->second);
      len.push_back(it->first);
      seq.push_back(next_seq);
    }
    const int count = (int)off.size();
    const uint64_t used_before = used_;
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
      uint64_t odin_used = 0;
      std::vector<uint64_t> new_off(count + 1), new_len(count + 1), new_seq(count + 1);
      int new_count = 0;
      if (odin_take_range_release(
              count,
              off.data(),
              len.data(),
              seq.data(),
              offset,
              size,
              used_before,
              &odin_used,
              new_off.data(),
              new_len.data(),
              new_seq.data(),
              count + 1,
              &new_count)) {
        byOffset_.clear();
        bySize_.clear();
        used_ = odin_used;
        std::vector<int> order(new_count);
        for (int i = 0; i < new_count; ++i)
          order[i] = i;
        std::sort(order.begin(), order.end(), [&](int a, int b) { return new_seq[a] < new_seq[b]; });
        for (int i : order)
          insert(new_off[i], new_len[i]);
        return;
      }
    }
    env::odin_only_note_fallback();
    release_cxx(offset, size);
    NSMBU_IF_ODIN(env::odin_compare_on()) {
      std::vector<uint64_t> after_off, after_len;
      uint64_t after_seq = 0;
      for (auto it = bySize_.begin(); it != bySize_.end(); ++it, ++after_seq) {
        after_off.push_back(it->second);
        after_len.push_back(it->first);
      }
      odin_compare_range_release(
          off.data(),
          len.data(),
          seq.data(),
          count,
          offset,
          size,
          used_before,
          used_,
          after_off.data(),
          after_len.data(),
          (int)after_off.size());
    }
  }
  uint64_t used() const { return used_; }
  uint64_t capacity() const { return capacity_; }
  size_t free_ranges() const { return byOffset_.size(); }

 private:
  void reset_cxx(uint64_t capacity) {
    byOffset_.clear(); bySize_.clear();
    capacity_ = capacity; used_ = 0;
    if (capacity) insert(0, capacity);
  }
  void release_cxx(uint64_t offset, uint64_t size) {
    if (!size) return;
    used_ -= size;
    auto next = byOffset_.lower_bound(offset);
    if (next != byOffset_.end() && offset + size == next->first) {
      size += next->second;
      erase_size(next->second, next->first);
      next = byOffset_.erase(next);
    }
    if (next != byOffset_.begin()) {
      auto prev = std::prev(next);
      if (prev->first + prev->second == offset) {
        offset = prev->first;
        size += prev->second;
        erase_size(prev->second, prev->first);
        byOffset_.erase(prev);
      }
    }
    insert(offset, size);
  }
  uint64_t allocate_cxx(uint64_t size) {
    if (!size) return kFail;
    auto it = bySize_.lower_bound(size);
    if (it == bySize_.end()) return kFail;
    const uint64_t length = it->first, offset = it->second;
    bySize_.erase(it);
    byOffset_.erase(offset);
    if (length > size) insert(offset + size, length - size);
    used_ += size;
    return offset;
  }
  void insert(uint64_t offset, uint64_t size) {
    byOffset_[offset] = size;
    bySize_.emplace(size, offset);
  }
  void erase_size(uint64_t size, uint64_t offset) {
    auto [a, b] = bySize_.equal_range(size);
    for (; a != b; ++a)
      if (a->second == offset) { bySize_.erase(a); return; }
  }
  std::map<uint64_t, uint64_t> byOffset_;
  std::multimap<uint64_t, uint64_t> bySize_;
  uint64_t capacity_ = 0, used_ = 0;
};

struct Region {
  uint32_t block = UINT32_MAX;
  uint64_t offset = 0, size = 0;
  uint8_t* mapped = nullptr;
  bool valid() const { return block != UINT32_MAX; }
};

struct Backing {
  virtual ~Backing() = default;

  virtual bool allocate(uint64_t size, Region& out) = 0;

  virtual void retire(const Region& region) = 0;
};

enum Kind : uint32_t { kRaw = 0, kIndexNative = 1, kIndexConverted = 2 };

struct Key;
inline bool key_eq_cxx(const Key& a, const Key& b);

struct Key {
  uint32_t addr = 0;
  uint32_t kind = kRaw;
  uint64_t params = 0;
  uint32_t extra = 0;
  bool operator==(const Key& o) const {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
      bool odin = false;
      if (odin_take_key_eq(addr, kind, params, extra, o.addr, o.kind, o.params, o.extra, &odin))
        return odin;
    }
    env::odin_only_note_fallback();
    const bool cxx = key_eq_cxx(*this, o);
    NSMBU_IF_ODIN(env::odin_compare_on())
      odin_compare_key_eq(addr, kind, params, extra, o.addr, o.kind, o.params, o.extra, cxx);
    return cxx;
  }
};
inline bool key_eq_cxx(const Key& a, const Key& b) {
  return a.addr == b.addr && a.kind == b.kind && a.params == b.params && a.extra == b.extra;
}
inline uint64_t key_hash_cxx(const Key& k) {
  uint64_t h = (uint64_t(k.kind) << 32 | k.addr) * 0x9E3779B97F4A7C15ull;
  h ^= (k.params + (uint64_t(k.extra) << 17)) * 0xC2B2AE3D27D4EB4Full;
  return h ^ (h >> 29);
}
struct KeyHash {
  size_t operator()(const Key& k) const {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
      uint64_t odin = 0;
      if (odin_take_key_hash(k.addr, k.kind, k.params, k.extra, &odin))
        return size_t(odin);
    }
    env::odin_only_note_fallback();
    const uint64_t cxx = key_hash_cxx(k);
    NSMBU_IF_ODIN(env::odin_compare_on())
      odin_compare_key_hash(k.addr, k.kind, k.params, k.extra, cxx);
    return size_t(cxx);
  }
};

struct Entry {
  uint32_t addr = 0, size = 0;
  uint32_t outSize = 0;
  Region region;
  uint64_t stamp = 0;
  uint64_t checkedSeq = 0;
  uint32_t epoch = 0;
  uint64_t lastUse = 0, uploadFrame = 0, dynamicUntil = 0;
  uint32_t churn = 0, backoffs = 0;
  bool armed = false;
  uint64_t armStamp = 0, armSeq = 0;
  uint32_t armSize = 0;

  uint64_t memoKey = ~uint64_t{0};
  uint32_t memo[3] = {};
  std::vector<uint8_t> shadow;
};

struct Stats {
  uint64_t lookups = 0, hits = 0, uploads = 0, uploadBytes = 0;
  uint64_t staleWrites = 0, staleHintOnly = 0, grows = 0, newEntries = 0;
  uint64_t bypassDynamic = 0, bypassNoMemory = 0, becameDynamic = 0;
  uint64_t verifyChecks = 0, verifyMismatches = 0, verifyRaced = 0;
  uint64_t evictions = 0, epochDrops = 0;
};

enum Status { kHit, kMiss, kBypass };

class Cache {
 public:

  bool keepShadow = false;
  static constexpr uint32_t kChurnLimit = 3, kChurnFrames = 4;
  static constexpr uint64_t kFirstBackoff = 64, kMaxBackoff = 2048;
  static constexpr uint64_t kIdleFrames = 1800;
  static constexpr uint64_t kAlign = 256;

  static uint64_t round(uint64_t n) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
      uint64_t odin = 0;
      if (odin_take_round(n, &odin))
        return odin;
    }
    env::odin_only_note_fallback();
    const uint64_t cxx = round_cxx(n);
    NSMBU_IF_ODIN(env::odin_compare_on())
      odin_compare_round(n, cxx);
    return cxx;
  }

  static bool idle(uint64_t lastUse, uint64_t frame, uint64_t dynamicUntil) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
      bool odin = false;
      if (odin_take_idle(lastUse, frame, dynamicUntil, &odin))
        return odin;
    }
    env::odin_only_note_fallback();
    const bool cxx = idle_cxx(lastUse, frame, dynamicUntil);
    NSMBU_IF_ODIN(env::odin_compare_on())
      odin_compare_idle(lastUse, frame, dynamicUntil, cxx);
    return cxx;
  }

  static uint64_t resident_target(uint64_t budget) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
      uint64_t odin = 0;
      if (odin_take_resident_target(budget, &odin))
        return odin;
    }
    env::odin_only_note_fallback();
    const uint64_t cxx = resident_target_cxx(budget);
    NSMBU_IF_ODIN(env::odin_compare_on())
      odin_compare_resident_target(budget, cxx);
    return cxx;
  }

  static bool sweep(bool over, uint64_t frame, uint64_t lastSweep) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
      bool odin = false;
      if (odin_take_sweep(over, frame, lastSweep, &odin))
        return odin;
    }
    env::odin_only_note_fallback();
    const bool cxx = sweep_cxx(over, frame, lastSweep);
    NSMBU_IF_ODIN(env::odin_compare_on())
      odin_compare_sweep(over, frame, lastSweep, cxx);
    return cxx;
  }

  static int classify(bool inserted, bool valid, bool epoch_ok, bool fits, bool current_ok) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
      int odin = 0;
      if (odin_take_classify(inserted, valid, epoch_ok, fits, current_ok, &odin))
        return odin;
    }
    env::odin_only_note_fallback();
    const int cxx = classify_cxx(inserted, valid, epoch_ok, fits, current_ok);
    NSMBU_IF_ODIN(env::odin_compare_on())
      odin_compare_classify(inserted, valid, epoch_ok, fits, current_ok, cxx);
    return cxx;
  }

  static int bypass_or_miss(uint64_t frame, uint64_t until) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
      int odin = 0;
      if (odin_take_bypass_or_miss(frame, until, &odin))
        return odin;
    }
    env::odin_only_note_fallback();
    const int cxx = bypass_or_miss_cxx(frame, until);
    NSMBU_IF_ODIN(env::odin_compare_on())
      odin_compare_bypass_or_miss(frame, until, cxx);
    return cxx;
  }

  static uint32_t memo_slot(uint32_t addr) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
      uint32_t odin = 0;
      if (odin_take_memo_slot(addr, &odin))
        return odin;
    }
    env::odin_only_note_fallback();
    const uint32_t cxx = memo_slot_cxx(addr);
    NSMBU_IF_ODIN(env::odin_compare_on())
      odin_compare_memo_slot(addr, cxx);
    return cxx;
  }

  static bool over_budget(uint64_t resident, uint64_t budget, bool pressure) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
      bool odin = false;
      if (odin_take_over_budget(resident, budget, pressure, &odin))
        return odin;
    }
    env::odin_only_note_fallback();
    const bool cxx = over_budget_cxx(resident, budget, pressure);
    NSMBU_IF_ODIN(env::odin_compare_on())
      odin_compare_over_budget(resident, budget, pressure, cxx);
    return cxx;
  }

  static bool lru_candidate(bool valid, uint64_t lastUse, uint64_t frame) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
      bool odin = false;
      if (odin_take_lru_candidate(valid, lastUse, frame, &odin))
        return odin;
    }
    env::odin_only_note_fallback();
    const bool cxx = lru_candidate_cxx(valid, lastUse, frame);
    NSMBU_IF_ODIN(env::odin_compare_on())
      odin_compare_lru_candidate(valid, lastUse, frame, cxx);
    return cxx;
  }

  static bool under_target(uint64_t resident, uint64_t target) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
      bool odin = false;
      if (odin_take_under_target(resident, target, &odin))
        return odin;
    }
    env::odin_only_note_fallback();
    const bool cxx = under_target_cxx(resident, target);
    NSMBU_IF_ODIN(env::odin_compare_on())
      odin_compare_under_target(resident, target, cxx);
    return cxx;
  }

  static void lru_order(const uint64_t* lastUse, int count, int* order) {
    if (count <= 0 || !lastUse || !order)
      return;
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
      if (odin_take_lru_order(lastUse, count, order))
        return;
    }
    env::odin_only_note_fallback();
    lru_order_cxx(lastUse, count, order);
    NSMBU_IF_ODIN(env::odin_compare_on())
      odin_compare_lru_order(lastUse, count, order);
  }

  explicit Cache(Backing& backing) : backing_(backing) {}
  ~Cache() { clear(); }

  void set_frame(uint64_t frame) { frame_ = frame; }
  uint64_t frame() const { return frame_; }

  void invalidate_all() {
    epoch_.fetch_add(1, std::memory_order_acq_rel);
    bump_slice_epoch();
  }
  uint64_t slice_epoch() const { return sliceEpoch_.load(std::memory_order_acquire); }

  Status lookup(const Key& key, uint32_t size, Entry*& e) {
    ++stats.lookups;
    const uint32_t epoch = epoch_.load(std::memory_order_acquire);
    bool inserted = false;
    MemoSlot& ms = memo_[memo_slot_cxx(key.addr)];
    if (ms.entry && ms.key == key) {
      e = ms.entry;
    } else {
      auto [it, ins] = map_.try_emplace(key);
      inserted = ins;
      e = &it->second;
      ms.key = key;
      ms.entry = e;
    }
    Entry& x = *e;
    x.lastUse = frame_;
    if (inserted) {
      ++stats.newEntries;
      x.addr = key.addr;
    }
    const bool region_valid = x.region.valid();
    const bool epoch_ok = x.epoch == epoch;
    const bool fits = size <= x.size;
    bool current_ok = false;
    if (!inserted && region_valid && epoch_ok && fits)
      current_ok = current(x);
    switch (classify_cxx(inserted, region_valid, epoch_ok, fits, current_ok)) {
      case 0:
        ++stats.hits;
        return kHit;
      case 2:
        ++stats.epochDrops;
        drop_region(x);
        break;
      case 3: {
        ++stats.staleWrites;
        const bool hintOnly = !wwatch::written_since(x.addr, x.size, x.stamp);
        stats.staleHintOnly += hintOnly;
        if (note_write(x) && onDynamic) onDynamic(key, x, hintOnly);
        drop_region(x);
        break;
      }
      case 4:
        ++stats.grows;
        drop_region(x);
        break;
      default:
        break;
    }
    if (bypass_or_miss_cxx(frame_, x.dynamicUntil) == 2) {
      ++stats.bypassDynamic;
      x.armed = false;
      return kBypass;
    }

    x.armSeq = wwatch::write_seq();
    x.armStamp = wwatch::arm(key.addr, size);
    x.armSize = size;
    x.armed = true;
    return kMiss;
  }

  bool upload(Entry& e, const void* bytes, uint32_t outSize) {
    if (!e.armed) return false;
    e.armed = false;
    Region region;
    if (!outSize || !backing_.allocate(round_cxx(outSize), region)) {
      ++stats.bypassNoMemory;
      pressure_ = true;
      return false;
    }
    std::memcpy(region.mapped, bytes, outSize);
    if (keepShadow) {
      const auto* b = static_cast<const uint8_t*>(bytes);
      e.shadow.assign(b, b + outSize);
    } else {
      e.shadow.clear();
    }
    e.region = region;
    e.size = e.armSize;
    e.outSize = outSize;
    e.stamp = e.armStamp;
    e.checkedSeq = e.armSeq;
    e.epoch = epoch_.load(std::memory_order_acquire);
    e.uploadFrame = frame_;
    e.memoKey = ~uint64_t{0};
    resident_ += region.size;
    ++stats.uploads;
    stats.uploadBytes += outSize;
    return true;
  }

  bool verify(Entry& e, const void* expected, uint32_t n, uint32_t* firstDiff = nullptr) {
    const uint32_t clipped = std::min(n, e.outSize);
    const auto* a = static_cast<const uint8_t*>(expected);
    const uint8_t* have = e.shadow.size() >= clipped ? e.shadow.data() : e.region.mapped;
    bool raced = false;
    if (clipped > 0 && a && have && std::memcmp(a, have, clipped) != 0)
      raced = wwatch::changed_since(e.addr, e.size, e.stamp);
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
      bool odin_ok = false;
      uint32_t odin_diff = 0;
      if (odin_take_verify(a, have, clipped, raced, &odin_ok, &odin_diff)) {
        ++stats.verifyChecks;
        if (odin_ok && raced) ++stats.verifyRaced;
        if (!odin_ok) {
          ++stats.verifyMismatches;
          if (firstDiff) *firstDiff = odin_diff;
        }
        return odin_ok;
      }
    }
    env::odin_only_note_fallback();
    const bool cxx_ok = verify_cxx(e, expected, n, firstDiff);
    NSMBU_IF_ODIN(env::odin_compare_on()) {
      uint32_t cxx_diff = 0;
      if (!cxx_ok && firstDiff) cxx_diff = *firstDiff;
      odin_compare_verify(a, have, clipped, raced, cxx_ok, cxx_diff);
    }
    return cxx_ok;
  }

  void end_frame(uint64_t budgetBytes) {
    const bool over = over_budget_cxx(resident_, budgetBytes, pressure_);
    if (!sweep_cxx(over, frame_, lastSweep_)) return;
    lastSweep_ = frame_;
    pressure_ = false;
    for (auto it = map_.begin(); it != map_.end();) {
      Entry& x = it->second;
      if (idle_cxx(x.lastUse, frame_, x.dynamicUntil)) {
        if (x.region.valid()) ++stats.evictions;
        drop_region(x);
        forget_memo();
        it = map_.erase(it);
      } else ++it;
    }
    const uint64_t target = resident_target_cxx(budgetBytes);
    if (under_target_cxx(resident_, target) && !over) return;
    std::vector<uint64_t> lastUse;
    std::vector<Entry*> lru;
    for (auto& [k, x] : map_)
      if (lru_candidate_cxx(x.region.valid(), x.lastUse, frame_)) {
        lastUse.push_back(x.lastUse);
        lru.push_back(&x);
      }
    std::vector<int> order(lastUse.size());
    lru_order_cxx(lastUse.data(), (int)lastUse.size(), order.data());
    for (int i : order) {
      if (under_target_cxx(resident_, target)) break;
      ++stats.evictions;
      drop_region(*lru[i]);
    }
  }

  void clear() {
    for (auto& [k, x] : map_) drop_region(x);
    forget_memo();
    map_.clear();
    bump_slice_epoch();
  }

  uint64_t resident_bytes() const { return resident_; }
  size_t entries() const { return map_.size(); }
  Stats stats;

  void (*onDynamic)(const Key& key, const Entry& entry, bool hintOnly) = nullptr;

 private:
  struct MemoSlot { Key key{}; Entry* entry = nullptr; };
  MemoSlot memo_[32]{};
  void forget_memo() { for (auto& s : memo_) s.entry = nullptr; }
  static uint64_t round_cxx(uint64_t n) { return (std::max<uint64_t>(n, 16) + kAlign - 1) / kAlign * kAlign; }
  static bool idle_cxx(uint64_t lastUse, uint64_t frame, uint64_t dynamicUntil) {
    return lastUse + kIdleFrames < frame && frame >= dynamicUntil;
  }
  static uint64_t resident_target_cxx(uint64_t budget) { return budget / 4 * 3; }
  static bool sweep_cxx(bool over, uint64_t frame, uint64_t lastSweep) {
    return over || frame - lastSweep >= 64;
  }
  static int classify_cxx(bool inserted, bool valid, bool epoch_ok, bool fits, bool current_ok) {
    if (inserted)
      return 1;
    if (!valid)
      return 1;
    if (!epoch_ok)
      return 2;
    if (!fits)
      return 4;
    if (!current_ok)
      return 3;
    return 0;
  }
  static int bypass_or_miss_cxx(uint64_t frame, uint64_t until) {
    return frame < until ? 2 : 1;
  }
  static uint32_t memo_slot_cxx(uint32_t addr) {
    return (uint32_t)((size_t(addr) >> 4) & 31);
  }
  static bool over_budget_cxx(uint64_t resident, uint64_t budget, bool pressure) {
    return resident > budget || pressure;
  }
  static bool lru_candidate_cxx(bool valid, uint64_t lastUse, uint64_t frame) {
    return valid && lastUse < frame;
  }
  static bool under_target_cxx(uint64_t resident, uint64_t target) {
    return resident <= target;
  }
  static void lru_order_cxx(const uint64_t* lastUse, int count, int* order) {
    if (count <= 0 || !lastUse || !order)
      return;
    for (int i = 0; i < count; ++i)
      order[i] = i;
    std::sort(order, order + count, [&](int a, int b) {
      if (lastUse[a] != lastUse[b])
        return lastUse[a] < lastUse[b];
      return a < b;
    });
  }
  bool verify_cxx(Entry& e, const void* expected, uint32_t n, uint32_t* firstDiff) {
    ++stats.verifyChecks;
    n = std::min(n, e.outSize);
    const auto* a = static_cast<const uint8_t*>(expected);
    const uint8_t* have = e.shadow.size() >= n ? e.shadow.data() : e.region.mapped;
    if (!std::memcmp(a, have, n)) return true;
    if (wwatch::changed_since(e.addr, e.size, e.stamp)) { ++stats.verifyRaced; return true; }
    ++stats.verifyMismatches;
    if (firstDiff) {
      uint32_t i = 0;
      while (i < n && a[i] == have[i]) ++i;
      *firstDiff = i;
    }
    return false;
  }
  bool current_cxx(Entry& e) {
    const uint64_t seq = wwatch::write_seq();
    if (seq == e.checkedSeq) return true;
    if (wwatch::changed_since(e.addr, e.size, e.stamp)) return false;
    e.checkedSeq = seq;
    return true;
  }
  bool current(Entry& e) {
    const uint64_t seq = wwatch::write_seq();
    const uint64_t checked = e.checkedSeq;
    const bool changed =
        seq == checked ? false : wwatch::changed_since(e.addr, e.size, e.stamp);
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
      bool odin_ok = false;
      uint64_t odin_checked = 0;
      if (odin_take_current(seq, checked, changed, &odin_ok, &odin_checked)) {
        e.checkedSeq = odin_checked;
        return odin_ok;
      }
    }
    env::odin_only_note_fallback();
    const bool cxx_ok = current_cxx(e);
    NSMBU_IF_ODIN(env::odin_compare_on())
      odin_compare_current(seq, checked, changed, cxx_ok, e.checkedSeq);
    return cxx_ok;
  }

  bool note_write_cxx(Entry& e) {
    const uint64_t age = frame_ - e.uploadFrame;
    if (age > kMaxBackoff) e.backoffs = 0;
    e.churn = age <= kChurnFrames ? e.churn + 1 : 1;
    if (e.churn < kChurnLimit) return false;
    e.churn = 0;
    e.dynamicUntil = frame_ + std::min<uint64_t>(kFirstBackoff << std::min<uint32_t>(e.backoffs, 16), kMaxBackoff);
    ++e.backoffs;
    ++stats.becameDynamic;
    return true;
  }
  bool note_write(Entry& e) {
    const uint64_t uploadFrame = e.uploadFrame;
    const uint32_t churn = e.churn;
    const uint32_t backoffs = e.backoffs;
    const uint64_t until = e.dynamicUntil;
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
      uint32_t odin_churn = 0, odin_backoffs = 0;
      uint64_t odin_until = 0;
      bool odin_dynamic = false;
      if (odin_take_note_write(
              frame_,
              uploadFrame,
              churn,
              backoffs,
              until,
              &odin_churn,
              &odin_backoffs,
              &odin_until,
              &odin_dynamic)) {
        e.churn = odin_churn;
        e.backoffs = odin_backoffs;
        e.dynamicUntil = odin_until;
        if (odin_dynamic) ++stats.becameDynamic;
        return odin_dynamic;
      }
    }
    env::odin_only_note_fallback();
    const bool cxx_dynamic = note_write_cxx(e);
    NSMBU_IF_ODIN(env::odin_compare_on())
      odin_compare_note_write(
          frame_, uploadFrame, churn, backoffs, until, cxx_dynamic, e.churn, e.backoffs, e.dynamicUntil);
    return cxx_dynamic;
  }
  void bump_slice_epoch() { sliceEpoch_.fetch_add(1, std::memory_order_acq_rel); }
  void drop_region(Entry& e) {
    if (!e.region.valid()) return;
    backing_.retire(e.region);
    resident_ -= e.region.size;
    e.region = {};
    std::vector<uint8_t>().swap(e.shadow);
    e.memoKey = ~uint64_t{0};
    bump_slice_epoch();
  }

  Backing& backing_;
  std::unordered_map<Key, Entry, KeyHash> map_;
  std::atomic<uint32_t> epoch_{0};
  std::atomic<uint64_t> sliceEpoch_{0};
  uint64_t frame_ = 0, lastSweep_ = 0, resident_ = 0;
  bool pressure_ = false;
};

}
