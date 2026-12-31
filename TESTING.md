# To try in the game
Nothing here has been tried in the game yet. `test/run.sh` plays most of it through in a made-up world, so the rules are tried. How it looks, how things feel in the hands and
how the van drives are not. Use a map that does not matter.

0. **It loads.** `mods/modloader.log` says `dirttown_utilities: ready`, and nothing about a model that did not load, or a tool that Hand Tools did not take.
1. **In the hands.** Order one of each: bracket, service loop, pole box, street light, data cable, the three pipes. Each lies down as something you can carry (the big reel as four small ones). Pick each up and put it
   down. *Most likely to fail:* Hand Tools takes only certain sizes, and these nine have not been tried. One that jumps or falls through the ground needs another size in `src/goods.cpp`.
2. **The simplest data line.** Traffic box and house of Lines & Power, 40 m apart, the house's meter side towards the box. Reel at the box, walk to the gray box on the house, connect it. Van beside the traffic box, open it, join blue
   to blue. The house says "It has data".
3. **The van.** Legs down, boom up from the cab, get out, `R` into the bucket, boom from there. It must not hit its own cab, and must stow with `P`. Carry a bracket up in the bucket.
4. **Over poles.** Bracket on one pole and service loop on the next, 7 m up. Is the bracket on the pole's surface, with the cable in it? Are the loop's ends clear of the wires of Lines & Power?
5. **The splice screen.** Does the mouse come free, does `Esc` shut it without the game's menu, is it readable? Join two cables at the loop.
6. **On a tower.** Bracket on a leg of a standing base section. *Likely to need a change:* whether it sits on the steel.
7. **Water.** Hydrant and house. Dig from stub to stub with the excavator, lay pipe, fill in. The same with sewer and gas. *Likely to need a change:* whether 60 cm is a good depth, and how easy the
   ends are to reach from the edge of the trench.
8. **A cable in the trench.** Walk the reel through a trench and fill it in: the cable stays down.
9. **Trench box.** Lift it in with a chain. Does it stand on the floor of a 1.5 m wide trench?
10. **Street light.** On a pole with live wires, then switch the power off.
11. **Save, leave, load.** All of it is as it was, and the house still has data.

**Off-map boxes.** Source and receiver 40 m apart. Wires from the source's pins to a pole, a transformer there, a service cable to the receiver: its first lamp goes green. The same with data, water and gas. Switch the source off: all lamps go red. Save, load: still off. Try whether a map file can place them (`tool = "machine"` and `tool = "spawn"`).
