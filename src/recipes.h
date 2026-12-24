#pragma once

#include "recipe.h"

// The effects made in the browser. They share the id space of the built-in ones.
namespace recipes {

constexpr uint8_t DRAFT_ID = 99;  // the one being edited right now; never stored
constexpr uint8_t FIRST_ID = 100;
constexpr uint8_t SLOTS = 32;

inline bool isOwn(uint8_t id) { return id >= FIRST_ID && id < FIRST_ID + SLOTS; }

void begin();
const Recipe *find(uint8_t id);  // also the ready-made ones; nullptr when there is no such effect
uint8_t save(uint8_t id, const Recipe &recipe);  // id 0 = new; returns the id, or 0 when there is no room
void remove(uint8_t id);
void setDraft(const Recipe &recipe);

}  // namespace recipes
