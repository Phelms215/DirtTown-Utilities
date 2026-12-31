# Utilities for Dirt Town

Data, water, sewer, gas and street lights. You run every cable from box to box yourself, open the splice box from a bucket and join its colored
lines, and lay pipe in a trench. A building has it or it doesn't.

**Hardly played yet.** This is a first, simple version. The van and the off-map boxes were used in the game for a short while, most of the rest was only tried outside it. See `TESTING.md`.

## Install
1. Install the Dirt Town Mod Loader 4.0 or newer, by veilednet.
2. Put [Hand Tools](https://github.com/Phelms215/DirtTown-HandTools/releases) 0.2.0 or newer in the game's `mods` folder. Utilities needs it.
3. Put `Utilities-0.1.0.zip` there too.

[Lines & Power](https://github.com/Phelms215/DirtTown-LinesPower/releases) is not required, but the poles, towers and houses come from it. Without it there is
nothing to hang a bracket on, and no house, unless another mod brings some. With Economy the things have prices, and with Planner 0.3 or newer
you can plan all of it.

For single player: in multiplayer it does nothing. Made for Dirt Town 0.2.0 (`8bc760ee0dcf`). On another version it stays off and says so.

You work with the keys of Hand Tools: `E` to do something, `R` to climb in and out of the bucket. The card at the bottom says what they do.

## Data
1. Set a **traffic box** on the ground. The town's data comes up in it.
2. Bolt **data brackets** on the wood poles on the way, or on the legs of the lower two sections of a steel tower. Where cables meet, bolt on a **service loop** with its splice box, or a
   **pole box** on a wood pole.
3. Take a **reel of data cable**, 150 m, and hold `E` at the traffic box. Walk with it, and hang it in the brackets. End it in a box, or at the gray data box on the wall of a house.
   Up on a pole it hangs. On the ground it lies the way you walked, also down in a trench, and it stays there when you fill that in.
4. Park the **splicing van** within 25 m of the box, stand at the box and press `E`. You see all cables that end there, each with six colored lines. Click a line, then the one it goes
   on to. Any color can go on to any other. Click two cable names to join them color to color. Right-click takes a line apart. A line with a green ring has data.

A house has data when one of its lines gets through to the town. Its box says what is missing.

**The van.** Legs down first, then the boom. From the cab with the van's own levers, from the bucket with `J` `L` turn, `I` `K` boom, `O` `U` upper boom, `.` `,` length, `B` slow, `P` stows everything.

## Water, sewer and gas
Pipe goes from a building to a main of the same sort. The water main is at the **fire hydrant**, the sewer main at the **manhole ring**, the gas main at the **marker**. At each of
them, and behind each house, a stub stands out of the ground: blue is water, green is sewer, yellow is gas.

Dig a trench from stub to stub. They lie 60 cm deep. Take a pipe, stand at the stub and look where it shall go: you see it lying there. Hold `E`. Couplings, elbows and tees come by themselves, and
the last piece is cut to fit. Then fill in the trench: it works when there are 30 cm of ground over all of it. A pipe that lies open can be taken up again.

The **trench box** is lifted into the trench on its four eyes. It is there to be set, and holds nothing back.

## Street lights
Bolt one on a wood pole. It is lit while the wires of that pole have power.

## Off-map boxes
Two black boxes to tie a line to. Set them down where you like and leave them.
- **Off-map source:** power, data, water and gas come from it.
- **Off-map receiver:** takes all four. It has a lamp for each: power, data, water, gas. Sewer goes out through it.

Each has a switch on its front. Off cuts everything through that box. Power needs Lines & Power: wires go on the three pins of the source, a service cable to the receiver. Switch the source off before you tie wires to it.

## On the plan
Planner 0.3 gets the tabs **Data**, **Water** and **Gas**, each with supports, equipment, cable or pipe, and accessories. Brackets, service loops, pole boxes and street lights go on a planned
pole when you click it. What you have set and laid for real is marked as built. Valves, meters, handholes, catch basins and the gas regulator can only be planned so far.

## What it does not do yet
Cut a cable, or take it out of a single bracket: take the whole cable out in a splice box, or at the house. Slope for sewers, valves, meters. Data on the two upper tower
sections. Sounds of its own, other than the van's.

## For other mods
`sdk/utilities.h` lets your mod's buildings take data, water, sewer and gas. A `*.places.toml` file does it without code. See `docs/sdk.md`.

## Build
From WSL with the Visual Studio 2022 Build Tools: `./build.sh zip`, then `test/run.sh` for the tests. MIT license. What it is built with: `THIRD_PARTY.md`.
