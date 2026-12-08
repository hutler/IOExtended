# Trace a signal in Play In Editor

Open **Window → IOExtended Trace**. The **World** column identifies the PIE world and its network role. **Session** measures elapsed time on the editor process clock, so a client request and server deliveries can be read in sequence. Search by a port, actor, chain number, GUID or reason. Select a row to inspect the route and highlight its path in the viewport. **Open connection** selects the original row where it is available. The process keeps the most recent 4,096 events.

## Signal Hall · quick E then R

1. Play `/Game/Maps/SignalHall` and press **E**. All twenty amber lamps go dark. Press **R** within 0.6 seconds.
2. The lights return and the reset closes the door. When the original delay expires, the relay opens the door.
3. Select the last `SetOpen(true)`. Its chain leads back to the original press. Select `SetOpen(false)` to see the separate reset chain. The blue control lamp stays lit throughout.

![Trace after the quick E then R sequence in Signal Hall](media/trace-rapid-reset.png)

[Rapid reset in the scene (GIF)](media/trace-rapid-reset.gif)

## Signal Hall · client to server

Use **Play As Listen Server**, **2 players** and **Run Under One Process** in the editor play settings. Press **E** in the client window. Filter Trace for `Use`, select **Request sent** on the client and follow its chain. **Server received** identifies the owned RPC. The server then delivers `Press`, fans out `TurnOff` to twenty lamps and opens the door via the relay. The replicated lamp and door states are visible in the client window.

![Trace tab captured from a listen server and client running Signal Hall](media/trace-network.png)

The **IOExtended.PIE.TraceClientServer** test checks a shared origin on the two worlds, twenty server deliveries and the result observed by the client. A combined history is available when both worlds run in the same editor process. Each separate process keeps its own Trace history.

## PartitionDelivery · save while the lamp is unloaded

1. Open `/Game/Maps/PartitionDelivery`. The probe starts four kilometres from the spatial lamp. Emit the probe’s `Once` output. The partition index resolves the recipient and Trace records **Waiting**.
2. Save an I/O slot on the host. **Saved** confirms the slot write. Reopen the map in the same play session, then load the slot. Trace records **Restored** and **Waiting** for the same delivery.
3. Move the streaming source to the lamp. **Cell ready** marks endpoint registration and **Delivered** marks the single `TurnOff`. Select either event to find the delivery GUID and use it to filter the full history.

![Trace showing a pending delivery saved to disk, restored into a fresh world and delivered after the cell loaded](media/trace-partition.png)

Run **IOExtended.PIE.TraceSavedCell** to drive this exact sequence, including the map travel, real disk save and streaming-source move. The test removes its temporary save slot when done.

## Run the examples

In the demo project open **Tools → Test Automation** and search for `IOExtended.PIE`, or enter `Automation RunTests IOExtended.PIE` in the Output Log. **TraceRapidReset**, **TraceClientServer**, **TraceSavedCell** and **LogicPuzzle** cover these walkthroughs. The demo project supplies the maps and tests.

**Skipped** explains rejected routes, including fire limits, missing or incompatible inputs and unavailable variables. **Changed** records a variable’s old and new values. **Evaluated** records the boolean outcome of a branch, comparison or gate. Select **Freeze** to hold the displayed history while play continues.

[Documentation index](README.md) · [Logic actors and variables](logic.md)
