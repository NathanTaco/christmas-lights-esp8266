#include "groups.h"

#include "effects.h"
#include "store.h"

namespace {

constexpr char PATH[] = "/groups1.bin";  // change the number when Stored changes shape

struct Stored {
  groups::Order order;
  groups::Group own[groups::SLOTS];
};
Stored stored;

void save() { store::write(PATH, &stored, sizeof(stored)); }

// Adds a number to a list unless it is there already.
bool append(uint8_t *list, uint8_t &count, uint8_t capacity, uint8_t value) {
  if (memchr(list, value, count)) return true;
  if (count == capacity) return false;
  list[count++] = value;
  return true;
}

bool drop(uint8_t *list, uint8_t &count, uint8_t value) {
  uint8_t *at = static_cast<uint8_t *>(memchr(list, value, count));
  if (!at) return false;
  memmove(at, at + 1, list + count - at - 1);
  count--;
  return true;
}

}  // namespace

namespace groups {

bool Group::add(uint8_t id) { return append(effects, count, MAX_EFFECTS, id); }

bool Order::add(uint8_t number) { return append(numbers, count, MAX_ORDER, number); }

void begin() {
  if (!store::read(PATH, &stored, sizeof(stored))) stored = Stored();
}

const Group *find(uint8_t number) {
  if (!isOwn(number)) return nullptr;
  const Group &group = stored.own[number - FIRST];
  return group.name[0] ? &group : nullptr;
}

uint8_t save(uint8_t number, const Group &group) {
  if (!find(number)) {
    number = FIRST;
    while (isOwn(number) && find(number)) number++;
    if (!isOwn(number)) return 0;
  }
  stored.own[number - FIRST] = group;
  ::save();
  return number;
}

void remove(uint8_t number) {
  if (!find(number)) return;
  stored.own[number - FIRST] = Group();
  drop(stored.order.numbers, stored.order.count, number);
  ::save();
}

void forgetEffect(uint8_t id) {
  bool changed = false;
  for (Group &group : stored.own) changed |= drop(group.effects, group.count, id);
  if (changed) ::save();
}

uint8_t next(uint8_t number, uint8_t id) {
  const Group *group = find(number);
  if (!group) return id;
  uint8_t at = 0;
  while (at < group->count && group->effects[at] != id) at++;
  // Not in the group: start from its first effect.
  for (uint8_t step = 1; step <= group->count; step++) {
    const uint8_t candidate = group->effects[at == group->count ? step - 1 : (at + step) % group->count];
    if (effects::exists(candidate)) return candidate;
  }
  return id;
}

const Order &order() { return stored.order; }

void setOrder(const Order &order) {
  stored.order = order;
  ::save();
}

}  // namespace groups
