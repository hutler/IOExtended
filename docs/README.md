# IOExtended documentation

Use the prebuilt Win64 plugin with Unreal Engine 5.8.4. The example project in this repository contains the SwitchLamp, SignalHall, FuseBox and PartitionDelivery maps. [Installation](../README.md#install-and-try-it) · [Установка на русском](../README.ru.md)

## Getting started

- **Build your first connection.** Add a component to your switch, declare an output and connect it to a lamp. The illustrated guides cover named groups, delays and the Signal Hall wiring. [English PDF](IOExtended-Guide-EN.pdf) · [Русский PDF](IOExtended-Guide-RU.pdf)
- **Build a level from scratch.** The 11-page Russian tutorial walks through an empty Blueprint project, two switchable lamps, a control lamp, a relay and a door. [Первый уровень с IOExtended (PDF)](IOExtended-Getting-Started-RU.pdf)

## Level logic

- **Configure the fuse-box puzzle.** Set up typed variables, compare two values, combine conditions and connect the result to a door. Includes the input and output names for every built-in actor. [Logic actors and variables](logic.md)
- **Debug in PIE.** Follow a rapid reset, a client request and a delivery that crosses a save and a cell load. [Trace walkthrough](trace.md) · [Logic and Trace field guide (PDF)](IOExtended-Logic-and-Trace-EN.pdf)

## Runtime integration

- **Multiplayer, SaveGame and World Partition.** Find the Blueprint calls for owned requests and save slots, build an endpoint index and run the runtime checks. [English](runtime.en.md) · [Русский](runtime.md)
- **Distribution.** Download the binary or source plugin and verify the checksum. [GitHub releases](https://github.com/hutler/IOExtended/releases)
