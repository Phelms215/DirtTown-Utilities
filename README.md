# Utilities for Dirt Town

Data, water, sewer, gas and street lights. You run every cable from box to box yourself, open the splice box from a bucket and join its colored
lines, and lay pipe in a trench. A building has it or it doesn't.

**Hardly played yet.** This is a first, simple version. The van and the off-map boxes were used in the game for a short while, most of the rest was only tried outside it. All that is new since 0.2.0 has not been seen in the game: valves, meters, handholes, catch basins, the
regulator station, the upper tower sections. See `TESTING.md`.

## Install
1. Install the Dirt Town Mod Loader 4.0 or newer, by veilednet.
2. Put [Hand Tools](https://github.com/Phelms215/DirtTown-HandTools/releases) 0.2.1 or newer in the game's `mods` folder. Utilities needs it.
3. Put `Utilities-0.2.1.zip` there too.

[Lines & Power](https://github.com/Phelms215/DirtTown-LinesPower/releases) is not required, but the poles, towers and houses come from it. Without it there is
nothing to hang a bracket on, and no house, unless another mod brings some. With Economy the things have prices, and what you laid and set up raises the price of the land, by what it costs.
That needs an Economy that buys and sells land. With Planner 0.3 or newer you can plan all of it.

For single player: in multiplayer it does nothing. Made for Dirt Town 0.2.0 (`8bc760ee0dcf`) and its staging5 version (`d92831bb5c11`). On another version it stays off and says so.

You work with the keys of Hand Tools: `E` to do something, `R` to climb in and out of the bucket. The card at the bottom says what they do.

## Data
1. Set a **traffic box** on the ground. The town's data comes up in it.
2. Bolt **data brackets** on the wood poles on the way, or on a steel tower: on the legs of its three sections, or under its
   crossarm, once that is up. The top of a tower wants a taller bucket than that of the splicing van, such as the cherry picker of Lines & Power. Where cables meet, bolt on a **service loop** with its splice box, or a
   **pole box** on a wood pole.
3. Take a **reel of data cable**, 150 m, and hold `E` at the traffic box. Walk with it, and hang it in the brackets. End it in a box, or at the gray data box on the wall of a house.
   Up on a pole it hangs. On the ground it lies the way you walked, also down in a trench, and it stays there when you fill that in.
   To a house it comes along the ground too, and up the wall, unless it comes from high up on a pole.
4. Park the **splicing van** within 25 m of the box, stand at the box and press `E`. You see all cables that end there, each with six colored lines. Click a line, then the one it goes
   on to. Any color can go on to any other. Click two cable names to join them color to color. Right-click takes a line apart. A line with a green ring has data.

A house has data when one of its lines gets through to the town. Its box says what is missing.

**Out of one bracket.** Look at the cable in the bracket and hold `E` with empty hands: that one cable comes out, and hangs from the brackets before and after it. It cannot be done where it would then run through a building.

**The handhole** is a box for buried cable. Lift it with a chain into a hole 45 cm deep, so that its lid is level with the ground, and lead cables into it from the trench. It is opened like any other box, with
the van within 25 m, but you stand beside it and need no bucket.

**The van.** Legs down first, then the boom. From the cab with the van's own levers, from the bucket with `J` `L` turn, `I` `K` boom, `O` `U` upper boom, `.` `,` length, `B` slow, `P` stows everything.

## Water, sewer and gas
Pipe goes from a building to a main of the same sort. The water main is at the **fire hydrant**, the sewer main at the **manhole ring**, the gas main at the **marker**. At each of
them, and behind each house, a stub stands out of the ground: blue is water, green is sewer, yellow is gas.

Dig a trench from stub to stub. They lie 60 cm deep. Take a pipe, stand at the stub and look where it shall go: you see it lying there. Hold `E`. Couplings, elbows and tees come by themselves, and
the last piece is cut to fit. Then fill in the trench: it works when there are 30 cm of ground over all of it. A pipe that lies open can be taken up again.

**Shutoff valves**, for water and gas. Take one to a pipe that lies open in its trench and hold `E`: it goes into the pipe. When one is planned near there, it goes to that place. Its lid is level with the ground,
also when the trench is filled. Stand there and press `E` to shut it, and again to open it. Shut, it cuts everything behind it, and the building says which valve it is. While the pipe lies open you can take the valve out again.

**Meters**, for water and gas. Take one to the stub where the pipe comes to a building and hold `E`. Its card says whether it runs, and if not, why. It is only there to look at: a building has water and gas without one as well.

**Catch basin.** A concrete box of 680 kg. Lift it into a hole 80 cm deep, its grate level with the ground, and lay sewer pipe from its green outlet to a sewer main. Its card says whether it is connected.
Then it takes the water that stands around its grate, about 40 liters a second, down to 10 cm below the grate, and that water is gone. Not connected, it takes none. It changes the game's own water. If your version of the
game does not let it, it is only connected or not, and `mods/modloader.log` says why.

**Regulator station.** 900 kg, set on the ground between the gas main and the street. Gas pipe is joined to it at both of its yellow stubs. Which side the gas comes in does not matter, and gas works without a station as well.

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
pole when you click it. What you have set and laid for real is marked as built.

## What it does not do yet
Cut a cable: take the whole cable out in a splice box, or at the house. Slope for sewers. A service loop under a crossarm: it goes on a leg. The lid of the
handhole does not open to be seen. Sounds of its own, other than the van's.

## Your files
Pipes, cables and boxes are kept in `dirttown_utilities` in your Dirt Town profile (`%APPDATA%\Dirt Town\<number>`), one file for each save. Go back to an older save and the site is as it was then: what belongs to your last ten saves, and to one a day for a month, is in `kept` there, 200 MB at most. If the mod's items are missing for a while, or Lines & Power is, what hangs on them waits until they are back.

## For other mods
`sdk/utilities.h` lets your mod's buildings take data, water, sewer and gas. A `*.places.toml` file does it without code. See `docs/sdk.md`.

## Build
From WSL with the Visual Studio 2022 Build Tools: `./build.sh zip`, then `test/run.sh` for the tests. MIT license. What it is built with: `THIRD_PARTY.md`.
