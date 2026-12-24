#pragma once

#include "recipe.h"

// Groups of effects put together in the browser, and the order in which the page
// shows all the groups. They live on the garland, so every phone sees the same.
namespace groups {

// The numbers go on from those of the ready-made groups, see effects::OWN_GROUP.
constexpr uint8_t FIRST = 101;
constexpr uint8_t SLOTS = 12;
constexpr uint8_t MAX_EFFECTS = 40;
constexpr uint8_t MAX_ORDER = 48;

struct Group {
  char name[Recipe::NAME_BYTES] = "";  // empty = free slot
  uint8_t count = 0;
  uint8_t effects[MAX_EFFECTS] = {};  // in the order in which they play

  bool add(uint8_t id);  // false when it is full; an effect is in a group once
};

struct Order {
  uint8_t count = 0;  // 0 = the page has an order of its own
  uint8_t numbers[MAX_ORDER] = {};

  bool add(uint8_t number);
};

inline bool isOwn(uint8_t number) { return number >= FIRST && number < FIRST + SLOTS; }

void begin();
const Group *find(uint8_t number);
uint8_t save(uint8_t number, const Group &group);  // number 0 = new; returns the number, or 0 when there is no room
void remove(uint8_t number);
void forgetEffect(uint8_t id);
uint8_t next(uint8_t number, uint8_t id);  // the effect after this one; the same id when there is nothing to play
const Order &order();
void setOrder(const Order &order);

}  // namespace groups
