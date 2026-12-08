# Trace in Play In Editor

Open **Window → IOExtended Trace** or choose **Trace** from the connection editor. The panel retains up to 4,096 recent events in the editor process. Stop PIE to inspect the last session. Choose **Freeze** to hold the displayed snapshot while play continues.

## Follow one connection

1. Filter by actor, port, chain number or reason. Select a delivery to see its route and the recipients of a group send.
2. Follow the **Chain** number back through nested outputs and delayed inputs. Select **Open connection** to return to the originating editor row when available.
3. With the chain selected, look in the viewport for its highlighted paths. The selected delivery’s details include a receipt prefix that can be used as a filter for an individual recipient.

In the SwitchLamp recording, pressing **E** produces two rows on one chain. Select **Delivered** to see `Switch.OnPressed → Lamp - linked.TurnOff` and the recipient’s receipt. The control lamp stays lit. [Watch the editor workflow](media/editor-workflow.gif)

## Read the history

- **Output**, **Scheduled** and **Delivered** mark an emission, a timed delivery and the eventual input call. **Skipped** gives the reason a route stopped, such as a fire limit, a missing port or an incompatible value.
- **Changed** records a variable’s old and new values. **Evaluated** records the boolean outcome of a branch, comparison or gate.
- **Request sent** on the client and **Server received** on the server share a chain for an owned request. **World** identifies each PIE instance and role. **Session** uses a common editor-process clock. Enable **Run Under One Process** to see both sides in one history.
- **Waiting** identifies a pending delivery to an indexed endpoint. **Saved** confirms the slot write. **Restored** follows the slot load. **Cell ready** and **Delivered** mark the streamed recipient becoming available and receiving its command. Follow the same receipt across these stages.

For recorded sessions and runnable examples, see the dedicated project guides. [Client requests and delayed signals](https://github.com/hutler/IOExtended-SignalHall) · [Variable changes](https://github.com/hutler/IOExtended-FuseBox) · [Save, reload and streamed delivery](https://github.com/hutler/IOExtended-PartitionDelivery)

[Documentation index](README.md)
