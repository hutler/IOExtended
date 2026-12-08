# IOExtended

Wire actors together in an Unreal Engine level. A switch can turn off twenty lights with one connection, then trigger a relay to open a door 0.6 seconds later. Designers choose the recipients, inputs and timing in the level editor.

**Unreal Engine 5.8.4 · Windows x64 · v0.3.0**

[Download the prebuilt plugin](https://github.com/hutler/IOExtended/releases/download/v0.3.0/IOExtended-0.3.0-UE5.8.4-Win64.zip) · [English guide (PDF)](docs/IOExtended-Guide-EN.pdf) · [Русская версия](README.ru.md)

![Pressing E turns off all twenty amber lamps. The door stays closed during the 0.6-second relay delay, then slides open. The blue control lamp stays lit.](docs/media/signal-hall-relay.gif)

## Install in a Blueprint project

1. Close the editor. Download the **prebuilt plugin** above and extract it into the `Plugins` folder next to your `.uproject` file. Create the folder if needed.
2. The resulting path should be `MyProject/Plugins/IOExtended/IOExtended.uplugin`.
3. Open the project in UE 5.8.4 and choose **Window → IOExtended**. Select a level actor that has an **IOExtended Component** to see its connections.

The Win64 archive was tested in an empty Blueprint project with C++ compilation disabled. For a C++ build, the [source plugin](https://github.com/hutler/IOExtended/releases/download/v0.3.0/IOExtended-0.3.0-Source.zip) is also available.

To build the switch, lamps and delayed door in your own Blueprint project, follow the [step-by-step tutorial (PDF, in Russian)](docs/IOExtended-Getting-Started-RU.pdf).

## Try Signal Hall

[Download the standalone Windows demo](https://github.com/hutler/IOExtended/releases/download/v0.2.0/SignalHall-0.2.0-Win64.zip), extract the whole archive and launch `SignalHall/IOExtendedDemo.exe`. To inspect the setup in the editor, open this repository’s `IOExtendedDemo.uproject` and press **Play**.

| Before pressing E | After pressing E |
| --- | --- |
| ![Twenty amber lamps lit, door closed](docs/media/hall-on.png) | ![Hall dark, blue control lamp lit, door open](docs/media/hall-off.png) |

**E** turns off the twenty amber lamps. The blue control lamp stays lit, and a relay opens the door after **0.6 seconds**. **R** restores the lights and closes the door. **F5 / F9** save and load the host’s state.

## Trace a delayed signal in PIE

Open **Window → IOExtended Trace** or click **Trace** in IOExtended. In the Signal Hall map, press **E** and then **R** within the relay’s 0.6-second delay. All twenty lamps come back on, and the door opens a moment later.

![Trace shows the reset delivering SetOpen(false) and the original press delivering SetOpen(true) after the timer.](docs/media/trace-rapid-reset.png)

Select the last `Relay.Then → Door.SetOpen(true)` delivery. Its chain number takes you back to the original press. The viewport highlights the recorded switch-to-lamp and switch-to-relay paths in teal and the nested relay-to-door path in amber. **Open connection** selects the source row in the level. Select a group delivery to see its recipients.

![Three frames from the rapid E then R test in Signal Hall, ending with all twenty lamps lit and the door open.](docs/media/trace-rapid-reset.gif)

Trace keeps up to 4,096 recent events in the editor process. The history remains available after stopping PIE until the next session. **Freeze** holds the displayed snapshot while gameplay continues. Filter by actor, port, chain number or reason. **Skipped** explains rejected deliveries, including spent fire limits, missing ports and parameter type mismatches. **Waiting** identifies a delivery held for a streamed endpoint.

## Wire your first switch

1. Add an **IOExtended Component** to a switch Blueprint. Declare `OnPressed` in **Outputs** and call **Emit Output** with that name when the player uses the switch.
2. Add the component to a lamp. Declare `TurnOff` in **Inputs**, bind **On Input Received** to turn off its light, and give the placed lamp a **Target Name** of `Hall.Lights`.
3. Select the switch. In **Window → IOExtended → Outputs**, choose **+ Add** and set the row to `OnPressed → Named group → Hall.Lights → TurnOff`. Duplicate the lamp to add another member. Use **Direct actor** for a single instance.

![The Outputs panel showing the switch connected to the Hall.Lights group](docs/media/connections.png)

## Runtime features

| Feature | What it gives a level designer |
| --- | --- |
| **I/O Relay** | Place a relay and connect `Trigger → Then`. Set delays and fire limits on its outgoing connections, or override `Trigger` in a Blueprint subclass. |
| **Multiplayer** | A player can request an allowed output on an owned actor. The server executes the connections. Replicated properties give late joiners the current lamp and door states. |
| **SaveGame** | Restore per-connection fire counts, pending deliveries, remaining delay and opted-in actor properties. |
| **World Partition** | Build a map index and send to a group or direct actor while its cell is unloaded. Delivery waits until the recipient is ready. |

The illustrated guide includes the complete Signal Hall wiring, Blueprint setup, multiplayer ownership, save slots, World Partition indexing and the commands used to test the release. [Read online](docs/runtime.en.md) · [English PDF](docs/IOExtended-Guide-EN.pdf) · [Русский PDF](docs/IOExtended-Guide-RU.pdf) · [Release files and checksums](https://github.com/hutler/IOExtended/releases/tag/v0.3.0)

![Two engineers operating the Signal Hall switchboard](docs/media/signal-engineers.png)

IOExtended is an independent plugin inspired by [ActorIO](https://github.com/HorizonGamesRoland/ActorIO) and [Joe Wintergreen’s article on I/O systems for level scripting](https://www.joewintergreen.com/i-o-systems-for-level-scripting/). The original project and documentation are distributed under the [MIT license](LICENSE). Unreal Engine is licensed separately by Epic Games.
