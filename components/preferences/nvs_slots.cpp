#include "nvs_slots.h"

#if defined(USE_PREFERENCES_BACKUP) && defined(USE_ESP32)

#include "esphome/core/helpers.h"
#include "esphome/components/binary_storage/nvs_store.h"
#ifdef USE_STORAGE_WORKER
#include "esphome/components/storage/storage_worker.h"
#endif

#include <nvs.h>
#include <driver/gpio.h>
#include <cinttypes>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <string>

namespace esphome::preferences {

static bool is_u32(const NvsSlots *slots, const char *key) {
  const size_t len = std::strlen(key);
  for (const char *word = slots->u32_key; word != nullptr && *word != '\0';) {
    const char *end = std::strchr(word, ' ');
    const size_t word_len = end != nullptr ? static_cast<size_t>(end - word) : std::strlen(word);
    if (word_len == len && std::strncmp(word, key, len) == 0)
      return true;
    word = end != nullptr ? end + 1 : nullptr;
  }
  return false;
}

static int slot_index(const NvsSlots *slots, const void *slot) {
  for (uint8_t i = 0; i < slots->count; i++) {
    if (slots->slots[i] == slot)
      return i;
  }
  return -1;
}

static void slots_write(void *ctx, std::string &out, bool json) {
  auto *slots = static_cast<NvsSlots *>(ctx);
  out += json ? "\"" : "[";
  out += slots->name;
  out += json ? "\":{" : "]\n";
  bool first = true;
  for (uint8_t i = 0; i < slots->count; i++) {
    if (slots->busy[i])
      continue;
    nvs_handle_t handle;
    if (nvs_open(slots->namespaces[i], NVS_READONLY, &handle) != ESP_OK)
      continue;
    for (uint8_t k = 0; k < slots->key_count; k++) {
      const char *key = slots->keys[k];
      char value[NvsSlots::VALUE_LEN];
      if (is_u32(slots, key)) {
        uint32_t number = 0;
        if (nvs_get_u32(handle, key, &number) != ESP_OK)
          continue;
        snprintf(value, sizeof(value), "%" PRIu32, number);
      } else {
        int8_t number = -1;
        if (nvs_get_i8(handle, key, &number) != ESP_OK)
          continue;
        snprintf(value, sizeof(value), "%d", number);
      }
      if (json) {
        if (!first)
          out += ',';
        out += '"';
      }
      first = false;
      out += slots->namespaces[i];
      out += '.';
      out += key;
      out += json ? "\":\"" : "=";
      out += value;
      out += json ? "\"" : "\n";
    }
    nvs_close(handle);
  }
  if (json)
    out += '}';
}

static bool slots_read(void *ctx, const char *, const char *key, size_t key_len, const char *value,
                       size_t value_len) {
  auto *slots = static_cast<NvsSlots *>(ctx);
  const char *dot = static_cast<const char *>(std::memchr(key, '.', key_len));
  if (dot == nullptr)
    return false;
  const size_t name_len = static_cast<size_t>(dot - key);
  const std::string field(dot + 1, key_len - name_len - 1);
  int index = -1;
  for (uint8_t i = 0; i < slots->count; i++) {
    if (std::strlen(slots->namespaces[i]) == name_len && std::memcmp(slots->namespaces[i], key, name_len) == 0)
      index = i;
  }
  bool known = false;
  for (uint8_t k = 0; k < slots->key_count; k++)
    known = known || field == slots->keys[k];
  if (index < 0 || !known || slots->busy[index])
    return false;
  const std::string text(value, value_len);
  if (!text.empty() && slots->accept != nullptr &&
      !slots->accept(slots->slots[index], field.c_str(), std::strtol(text.c_str(), nullptr, 0)))
    return false;
  nvs_handle_t handle;
  if (nvs_open(slots->namespaces[index], NVS_READWRITE, &handle) != ESP_OK)
    return false;
  esp_err_t err;
  if (text.empty() && field == slots->keys[0]) {
    err = nvs_erase_all(handle);
  } else if (text.empty()) {
    err = nvs_erase_key(handle, field.c_str());
  } else if (is_u32(slots, field.c_str())) {
    err = nvs_set_u32(handle, field.c_str(), static_cast<uint32_t>(std::strtoul(text.c_str(), nullptr, 0)));
  } else {
    err = nvs_set_i8(handle, field.c_str(), static_cast<int8_t>(std::strtol(text.c_str(), nullptr, 0)));
  }
  if (err == ESP_ERR_NVS_NOT_FOUND)
    err = ESP_OK;
  if (err == ESP_OK)
    err = nvs_commit(handle);
  nvs_close(handle);
  slots->changed[index] = slots->changed[index] || err == ESP_OK;
  return err == ESP_OK;
}

static void slots_end(void *ctx) {
  auto *slots = static_cast<NvsSlots *>(ctx);
  for (uint8_t i = 0; i < slots->count; i++) {
    if (slots->changed[i] && slots->written != nullptr)
      slots->written(slots->slots[i]);
    slots->changed[i] = false;
  }
}

static constexpr uint8_t MAX_SETS = 6;
static NvsSlots *s_sets[MAX_SETS]{};
static uint8_t s_set_count = 0;

void nvs_slots_add(NvsSlots *slots, const char *ns, void *slot) {
  if (slots->count >= NvsSlots::MAX_SLOTS)
    return;
  if (slots->count == 0 && s_set_count >= MAX_SETS)
    return;
  slots->namespaces[slots->count] = ns;
  slots->slots[slots->count] = slot;
  slots->count++;
  if (slots->count == 1) {
    slots->section = {.name = slots->name, .write = slots_write, .read = slots_read, .end = slots_end, .ctx = slots};
    register_settings_section(&slots->section);
    s_sets[s_set_count++] = slots;
  }
}

bool nvs_slots_busy(const NvsSlots *slots, const void *slot) {
  const int index = slots != nullptr ? slot_index(slots, slot) : -1;
  return index >= 0 && slots->busy[index];
}

void *nvs_slots_find(const char *set_name, const char *ns) {
  if (set_name == nullptr || ns == nullptr)
    return nullptr;
  for (uint8_t s = 0; s < s_set_count; s++) {
    const NvsSlots *slots = s_sets[s];
    if (std::strcmp(slots->name, set_name) != 0)
      continue;
    for (uint8_t i = 0; i < slots->count; i++) {
      if (slots->namespaces[i] != nullptr && std::strcmp(slots->namespaces[i], ns) == 0)
        return slots->slots[i];
    }
  }
  return nullptr;
}

uint8_t nvs_slots_list(const char *set_name, void **slots, const char **namespaces, uint8_t max) {
  if (set_name == nullptr)
    return 0;
  for (uint8_t s = 0; s < s_set_count; s++) {
    const NvsSlots *set = s_sets[s];
    if (std::strcmp(set->name, set_name) != 0)
      continue;
    uint8_t count = 0;
    for (uint8_t i = 0; i < set->count && count < max; i++, count++) {
      if (slots != nullptr)
        slots[count] = set->slots[i];
      if (namespaces != nullptr)
        namespaces[count] = set->namespaces[i];
    }
    return count;
  }
  return 0;
}

static const NvsSlots *pin_slot(int pin, const void *except_slot) {
  if (pin < 0)
    return nullptr;
  for (uint8_t s = 0; s < s_set_count; s++) {
    const NvsSlots *slots = s_sets[s];
    if (slots->pins == nullptr)
      continue;
    for (uint8_t i = 0; i < slots->count; i++) {
      if (slots->slots[i] == nullptr || slots->slots[i] == except_slot)
        continue;
      int8_t used[8];
      const uint8_t count = slots->pins(slots->slots[i], used, sizeof(used));
      for (uint8_t p = 0; p < count && p < sizeof(used); p++) {
        if (used[p] != pin)
          continue;
        return slots;
      }
    }
  }
  return nullptr;
}

bool nvs_slots_pin_taken(int pin, const void *except_slot) {
  return pin_slot(pin, except_slot) != nullptr;
}

bool nvs_slots_pin_in_use(int pin, const void *except_slot) {
  return nvs_slots_pin_taken(pin, except_slot);
}

uint64_t nvs_slots_free_pins(const void *except_slot) {
  uint64_t free = 0;
  for (int pin = 0; pin < GPIO_NUM_MAX && pin < 64; pin++) {
    if (!GPIO_IS_VALID_OUTPUT_GPIO(pin) ||
        nvs_slots_pin_in_use(pin, except_slot))
      continue;
    free |= uint64_t{1} << pin;
  }
  return free;
}

#if defined(USE_STORAGE_WORKER) && defined(USE_STORAGE_WORKER_TASK)

static constexpr uint8_t MAX_KEYS = 16;

static binary_storage::NVSStore *slots_store() {
  static binary_storage::NVSStore store;
  return &store;
}

struct SlotJob {
  NvsSlots *slots{nullptr};
  uint8_t index{0};
  const void *owner{nullptr};
  NvsSlotsDone done;
  storage::KvItem items[MAX_KEYS]{};
  storage::KvRead reads[MAX_KEYS]{};
  const char *values[MAX_KEYS]{};
  char text[MAX_KEYS][NvsSlots::VALUE_LEN]{};
};

static SlotJob *job_new(NvsSlots *slots, int index, NvsSlotsDone &&done, const void *owner) {
  RAMAllocator<SlotJob> allocator(RAMAllocator<SlotJob>::ALLOC_EXTERNAL);
  SlotJob *memory = allocator.allocate(1);
  if (memory == nullptr)
    return nullptr;
  SlotJob *job = new (memory) SlotJob();
  job->slots = slots;
  job->index = static_cast<uint8_t>(index);
  job->owner = owner;
  job->done = std::move(done);
  return job;
}

static void job_free(SlotJob *job) {
  job->~SlotJob();
  RAMAllocator<SlotJob>(RAMAllocator<SlotJob>::ALLOC_EXTERNAL).deallocate(job, 1);
}

static const char *job_check(NvsSlots *slots, void *slot, int *index) {
  if (slots == nullptr || slot == nullptr)
    return "no bus slot";
  *index = slot_index(slots, slot);
  if (*index < 0)
    return "no bus slot";
  if (slots->key_count == 0 || slots->key_count > MAX_KEYS)
    return "bad slot keys";
  if (storage::global_storage_worker == nullptr)
    return "no storage worker";
  if (slots->busy[*index] || settings_job_running())
    return "busy";
  return nullptr;
}

static void job_finish(SlotJob *job, storage::StorageError err) {
  NvsSlots *slots = job->slots;
  const uint8_t index = job->index;
  slots->busy[index] = false;
  slots->jobs[index] = nullptr;
  const char *error = err == storage::StorageError::STORAGE_ERROR_OK ? nullptr : "storage error";
  NvsSlotsDone done = std::move(job->done);
  if (done)
    done(error, job->values);
  job_free(job);
}

static const char *job_submit(SlotJob *job, bool read, size_t count) {
  NvsSlots *slots = job->slots;
  const uint8_t index = job->index;
  slots->busy[index] = true;
  slots->jobs[index] = job;
  auto on_done = [job](storage::StorageError err) { job_finish(job, err); };
  const storage::StorageError err =
      read ? storage::global_storage_worker->async_kv_read(slots_store(), slots->namespaces[index], job->reads, count,
                                                           on_done)
           : storage::global_storage_worker->async_kv_batch(slots_store(), slots->namespaces[index], job->items, count,
                                                            on_done);
  if (err == storage::StorageError::STORAGE_ERROR_OK)
    return nullptr;
  slots->busy[index] = false;
  slots->jobs[index] = nullptr;
  job_free(job);
  return err == storage::StorageError::STORAGE_ERROR_NOT_READY ? "busy" : "storage error";
}

void nvs_slots_cancel(const void *owner) {
  if (owner == nullptr)
    return;
  for (uint8_t s = 0; s < s_set_count; s++) {
    for (uint8_t i = 0; i < s_sets[s]->count; i++) {
      auto *job = static_cast<SlotJob *>(s_sets[s]->jobs[i]);
      if (job != nullptr && job->owner == owner) {
        job->done = nullptr;
        job->owner = nullptr;
      }
    }
  }
}

const char *nvs_slots_save(NvsSlots *slots, void *slot, const char *const *values, NvsSlotsDone &&done,
                           const void *owner) {
  int index = -1;
  if (const char *problem = job_check(slots, slot, &index))
    return problem;
  if (values == nullptr)
    return "no values";
  SlotJob *job = job_new(slots, index, std::move(done), owner);
  if (job == nullptr)
    return "no memory";
  size_t count = 0;
  for (uint8_t k = 0; k < slots->key_count; k++) {
    if (values[k] == nullptr)
      continue;
    std::strncpy(job->text[k], values[k], NvsSlots::VALUE_LEN - 1);
    job->items[count].key = slots->keys[k];
    job->items[count].value = values[k][0] != '\0' ? job->text[k] : nullptr;
    job->items[count].type = is_u32(slots, slots->keys[k]) ? 'u' : 'b';
    count++;
  }
  if (count == 0) {
    job_free(job);
    return "no values";
  }
  return job_submit(job, false, count);
}

const char *nvs_slots_clear(NvsSlots *slots, void *slot, NvsSlotsDone &&done, const void *owner) {
  int index = -1;
  if (const char *problem = job_check(slots, slot, &index))
    return problem;
  SlotJob *job = job_new(slots, index, std::move(done), owner);
  if (job == nullptr)
    return "no memory";
  job->items[0].type = 'e';
  return job_submit(job, false, 1);
}

const char *nvs_slots_load(NvsSlots *slots, void *slot, NvsSlotsDone &&done, const void *owner) {
  int index = -1;
  if (const char *problem = job_check(slots, slot, &index))
    return problem;
  SlotJob *job = job_new(slots, index, std::move(done), owner);
  if (job == nullptr)
    return "no memory";
  for (uint8_t k = 0; k < slots->key_count; k++) {
    job->reads[k].key = slots->keys[k];
    job->reads[k].out = job->text[k];
    job->reads[k].cap = NvsSlots::VALUE_LEN;
    job->reads[k].type = is_u32(slots, slots->keys[k]) ? 'u' : 'b';
    job->values[k] = job->text[k];
  }
  return job_submit(job, true, slots->key_count);
}

#else

const char *nvs_slots_save(NvsSlots *, void *, const char *const *, NvsSlotsDone &&, const void *) {
  return "no storage worker task";
}
const char *nvs_slots_clear(NvsSlots *, void *, NvsSlotsDone &&, const void *) { return "no storage worker task"; }
const char *nvs_slots_load(NvsSlots *, void *, NvsSlotsDone &&, const void *) { return "no storage worker task"; }
void nvs_slots_cancel(const void *) {}

#endif

}

#endif
