# IOExtended documentation

[Install in Unreal Engine 5.8.4](../README.md#install) · [Установка на русском](../README.ru.md#установка)

## Plugin reference

- **Connections and ports.** Set up an I/O component, define inputs and outputs, and configure a connection on a placed actor. [Illustrated guide in English (PDF)](IOExtended-Guide-EN.pdf) · [Руководство на русском (PDF)](IOExtended-Guide-RU.pdf)
- **Logic and state.** Find the ports of all 16 built-in actors, the supported variable operations, and when a delayed connection samples its value. [Logic actors and variables](logic.md)
- **Runtime.** Configure client ownership, choose which state to save and build a World Partition endpoint index. [English](runtime.en.md) · [Русский](runtime.md)
- **Trace.** Read the history, inspect skip reasons and trace a signal across PIE worlds or a map reload. [Trace reference](trace.md)

## Tutorials in PDF

- [Operator reference / Справочник операторов (17 pages, English and Russian)](IOExtended-Operators.pdf) gives every built-in actor its own page, with setup, typed inputs, output conditions and a worked connection. The same text is available offline in **Window → IOExtended → Actor help**.

- [Place Actors, connections and Trace (English / русский, v0.4.3)](IOExtended-Editor-Workflow.pdf) shows how to preview an actor’s purpose and ports in the palette, how to recognize its viewport billboard, how to wire a switch and where to find the delivery receipt in PIE. [Watch the editor workflow](media/editor-workflow.gif)

- [Первый уровень с IOExtended (русский, 11 страниц)](IOExtended-Getting-Started-RU.pdf) walks through an empty Blueprint project, its first connection and a delayed relay.
- [Logic and Trace field guide (English)](IOExtended-Logic-and-Trace-EN.pdf) covers typed conditions and signal tracing with captured PIE sessions.

## Example projects

Each repository contains a runnable Unreal project, its map and a walkthrough. Install the plugin version named in that project’s README.

- [SwitchLamp](https://github.com/hutler/IOExtended-SwitchLamp) — address a single actor through a direct reference.
- [Signal Hall](https://github.com/hutler/IOExtended-SignalHall) — try named groups, delays and client-to-server routing.
- [FuseBox](https://github.com/hutler/IOExtended-FuseBox) — combine typed variables, a comparison and a boolean gate.
- [PartitionDelivery](https://github.com/hutler/IOExtended-PartitionDelivery) — follow a saved command into a streamed cell.

## Project

[Releases and checksums](https://github.com/hutler/IOExtended/releases) · [MIT license](../LICENSE) · [Artwork credits](media/ARTWORK.md)

IOExtended is an independent plugin. ActorIO and Joe Wintergreen’s writing informed its approach to level scripting. [ActorIO](https://github.com/HorizonGamesRoland/ActorIO) · [I/O systems for level scripting](https://www.joewintergreen.com/i-o-systems-for-level-scripting/)
