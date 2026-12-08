![IOExtended for Unreal Engine. An output on one actor connects to an input on another.](docs/media/ioextended-banner.png)

**IOExtended** lets level designers wire actors together in the Unreal Editor. Put an I/O component on a Blueprint, declare its ports, then configure recipients, values and timing on each placed instance.

**Unreal Engine 5.8.4 · Windows x64 · v0.4.0 · MIT**

[Download the prebuilt plugin](https://github.com/hutler/IOExtended/releases/download/v0.4.0/IOExtended-0.4.0-UE5.8.4-Win64.zip) · [Documentation](docs/README.md) · [Русский](README.ru.md)

## Features

- **Actor connections.** Send an output to a specific actor or a named group. Choose the input, supply a typed value, and set a delay or a fire limit on each row.
- **Editor tools.** Edit outgoing connections, inspect incoming ones and jump to their source. Map Check catches missing ports and incompatible values.
- **Logic and variables.** Place any of 16 built-in actors, including Relay, Counter, Compare, Boolean Gate, Timer and Mover. Store Bool, Integer, Float and Name variables and read them from connections. [Actor and port reference](docs/logic.md)
- **Multiplayer.** A client can request an allowed output on an actor it owns. The server resolves the recipients and runs the connections. [Network setup](docs/runtime.en.md#multiplayer)
- **SaveGame and World Partition.** Save fire counts, remaining delays and opted-in state. Queue a signal for an indexed actor in an unloaded cell and deliver it when its endpoint becomes ready. [Runtime guide](docs/runtime.en.md)
- **Trace in PIE.** Follow a signal chain, see why a delivery was skipped and highlight its path in the level. Inspect variable changes, client-to-server requests and deliveries restored from disk. [Trace reference](docs/trace.md)

## Install

1. Close the editor and extract the Win64 plugin ZIP into the `Plugins` folder next to your `.uproject`. The resulting path should be `YourProject/Plugins/IOExtended/IOExtended.uplugin`.
2. Open the project in UE 5.8.4, add **IOExtended Component** to a Blueprint and declare an output or input under **Ports**. Select a placed instance and open **Window → IOExtended** to edit its connections.

The prebuilt plugin runs in Blueprint projects without compiling C++. [Source plugin and checksums](https://github.com/hutler/IOExtended/releases/tag/v0.4.0) · [Illustrated guide (PDF)](docs/IOExtended-Guide-EN.pdf) · [Example projects](docs/README.md#example-projects) · [MIT license](LICENSE)
