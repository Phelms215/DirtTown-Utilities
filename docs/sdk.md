# Working with Utilities

Your mod's buildings can take data, water, sewer and gas. The player leads the cable and lays the pipe to them, just as to a house. All of it is a plain yes or no.

## A building that is a game item: no code
Put a file named `<yourmod>.places.toml` into your mod's folder:
```toml
[[place]]
item = "my_shop"               # the item's id
title = "Shop"
is = "building"
half = [6, 4]                  # half as wide and half as long as it is. No cable is led through it
high = 3                       # to its eaves
data = [6.0, 1.4, 1.0]         # where its data box hangs on an outside wall. Utilities draws the box
hook = [6.0, 2.6, 1.0]         # where the cable is tied, over that
out = [1, 0, 0]                # which way that wall looks
water = [-2, -0.6, -5]         # where pipe is joined: under the ground, 1 m out from the wall
sewer = [0, -0.6, -5]
gas = [2, -0.6, -5]
```
Meters in the item's own model: +x left, +y up, +z forward, 0 is its foot. Leave out what it does not take. `is` can also be `cabinet` (the town's data comes up in it) and `main` (its `water`, `sewer` or `gas`
is a main). The item needs a body named `thing`, or Utilities does not know how it stands. A later file for the same item goes over an earlier one.

`gives = ["water", "gas"]` names pipes that come from the item, or go away through it, when it is no `main`. The off-map boxes use it.

## Anything else: `sdk/utilities.h`
One C header, nothing else. `sdk/example` is a small mod with it.
```cpp
static const UtilitiesApi* utilities;
static void Told(uintptr_t, const UtilNews* n) { if (n->what == UTIL_ON && n->kind == UTIL_WATER) StartWashing(n->key); }
static void Tick(uintptr_t site) {
    static bool asked = false;
    static unsigned opened = 0;
    if (!asked) { asked = true; utilities = UtilitiesBind(); if (utilities) utilities->Tell("mymod", Told); }      // null when it is not installed
    if (!utilities) return;
    if (const unsigned now = utilities->Opened(); now != opened) { opened = now; if (now) AddOurs(site); }
}
```
* Bind from your first tick, not from `DllMain`.
* **Add your buildings again each time `Opened()` changes**, within the first ten seconds. Until then their cables wait for them. After that they come down.
* `Building` with the same mod and key again moves it. `Remove` takes it away for good, and its cable comes down.
* `State` says whether a building has something, and if not, what is missing, in a sentence for the player.
* What can be refused returns 0, and `Why()` says why.
* In multiplayer Utilities does nothing, and `Opened()` stays 0.
