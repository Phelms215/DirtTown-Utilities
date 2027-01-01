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
is a main). `is` can also be one of these, which are no buildings and are not in the list of `Buildings`:

| `is` | what it is | what it needs |
|---|---|---|
| `handhole` | a box in the ground that data cables end in, opened from beside it | `data`, where one opens it, and `hook`, where cables are tied |
| `basin` | a drain. Connected to the sewer, it takes the water that stands around its grate | `sewer`, and `high`: how high over its foot the grate is. Its middle is that of the item |
| `station` | pipe goes in at one side and on at the other | `gas` and `gas_out`, or the same with `water` or `sewer` |
| `steel` | carries data brackets | `legs`: nine numbers each, from, to, and which way it looks out. `beams`: six each, from and to, for steel that lies level. `up`: which way of the model looks up when it stands |

The item needs a body named `thing`, or Utilities does not know how it stands. A later file for the same item goes over an earlier one.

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
* `Building` with the same mod and key again replaces it: call it whenever your building has grown, as one that is built board by board does. What is connected stays on. The cable is let out or taken in as far as its
  150 m reach. A pipe stays on when its place moved by up to 12 m: its end comes along when the last piece reaches, else it stays where it lies. A place you leave out now lets go of what was on it.
* `Show(id, 1)`, since version 2, has Utilities draw the data box on the wall, the hook over it, and the stubs that stand out of the ground, as on its own houses. Without it nothing is drawn, and you draw your own. It is
  kept when you add the building again, but not over `Opened()`. A mod built with version 1 of the header gets all of it drawn, as before.
* `Remove` takes it away for good, and its cable comes down.
* `State` says whether a building has something, and if not, what is missing, in a sentence for the player.
* What can be refused returns 0, and `Why()` says why.
* In multiplayer Utilities does nothing, and `Opened()` stays 0.
