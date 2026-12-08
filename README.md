![Signal Hall engineers at the switchboard](docs/media/signal-engineers.png)

# IOExtended

Wire actors together in the Unreal level editor. A single switch in Signal Hall turns off twenty amber lamps and starts a relay. The door opens 0.6 seconds later. Each connection has an input, a recipient, a value, a delay and an optional fire limit.

**Unreal Engine 5.8.4 · Windows x64 · v0.4.0 · MIT**

[Download the prebuilt plugin](https://github.com/hutler/IOExtended/releases/download/v0.4.0/IOExtended-0.4.0-UE5.8.4-Win64.zip) · [Documentation](docs/README.md) · [Русская версия](README.ru.md)

![Signal Hall in play. E extinguishes the amber lamps, the blue control light stays lit, then the relay opens the door.](docs/media/signal-hall-relay.gif)

## Install and try it

1. Close the editor. Extract the Win64 ZIP into the `Plugins` folder next to your `.uproject`. The descriptor should be at `YourProject/Plugins/IOExtended/IOExtended.uplugin`.
2. Open the project in UE 5.8.4. Add an **IOExtended Component** to a Blueprint or place an **I/O Relay** in your level. Select the actor and open **Window → IOExtended**.
3. To explore the wired example, open this repository’s `IOExtendedDemo.uproject` and play **SignalHall**. Press **E** to operate the switch, **R** to reset, **F5 / F9** to save and load on the host. A standalone build of the original hall is also available. [Windows demo](https://github.com/hutler/IOExtended/releases/download/v0.2.0/SignalHall-0.2.0-Win64.zip)

The plugin ZIP contains the runtime and editor modules. The example maps live in the demo project. [Plugin source ZIP](https://github.com/hutler/IOExtended/releases/download/v0.4.0/IOExtended-0.4.0-Source.zip) · [Release and checksums](https://github.com/hutler/IOExtended/releases/tag/v0.4.0)

## Build a puzzle with variables

Place **I/O Variables** in the level. Give it an integer called `Fuses` and a boolean called `PowerOn`. A pickup calls `Add.Fuses(1)`. **I/O Compare** checks the required count and **I/O Boolean Gate** checks the power. Connect the gate’s `True` output to the door’s `SetOpen(true)`. Open `/Game/Maps/FuseBox` in the demo project to try it. Press **E** three times to install fuses, then **R** to switch on the power and open the door. Press **R** again to cut power and close it. [Build the fuse-box puzzle and explore all 16 actors](docs/logic.md)

![FuseBox in Play In Editor. Three presses of E bring the fuse count from zero to three. The door stays closed until R switches on power, then slides open.](docs/media/fuse-box.gif)

## Follow a signal through PIE

Open **Window → IOExtended Trace**. Press **E**, then **R** before the relay delay expires. Select the last `SetOpen(true)` delivery to see which press opened the door. The same panel follows an owned client request onto the server and a pending delivery from a save slot to a newly streamed lamp. [Trace walkthroughs and PIE captures](docs/trace.md)

## Guides

- **First connection** · Wire a switch, two lamps and a delayed door. [Illustrated guide in English (PDF)](docs/IOExtended-Guide-EN.pdf) · [Практикум на русском (PDF)](docs/IOExtended-Getting-Started-RU.pdf)
- **Variables and debugging** · Reproduce the fuse puzzle, network request and streamed delivery. [Field guide (PDF)](docs/IOExtended-Logic-and-Trace-EN.pdf)
- **Runtime integration** · Configure multiplayer ownership, save slots and World Partition endpoints. [English](docs/runtime.en.md) · [Русский](docs/runtime.md)

IOExtended is an independent plugin inspired by ActorIO and Joe Wintergreen’s work on level scripting. Original project code and documentation are MIT licensed. Unreal Engine is licensed separately by Epic Games. [ActorIO](https://github.com/HorizonGamesRoland/ActorIO) · [Joe Wintergreen’s article](https://www.joewintergreen.com/i-o-systems-for-level-scripting/) · [MIT license](LICENSE)
