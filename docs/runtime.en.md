# IOExtended runtime guide

[Install the plugin](../README.md) · [English PDF](IOExtended-Guide-EN.pdf) · [Русский](runtime.md)

## Multiplayer

In Signal Hall, the player's switch action runs through their PlayerController. Its replicated IOExtended component exposes two allowed outputs, `Use` and `Restore`. The host accepts a request, runs the switch connections and changes the lamps and door on the server.

- **Emit Output** runs gameplay connections on the server or in standalone. A client call returns 0.
- For player actions, use a replicated actor owned by that player. Declare an output in both **Outputs** and **Client Requestable Outputs**, then call **Request Owned Output**. The server reads recipients, inputs and values from its connection rows. Check interaction distance and gameplay permissions in your server logic.
- Replicate the recipient's durable state. The demo uses RepNotify on `bLit` and `bOpen`. Late joiners see the current lighting and door position.
- For a one-shot effect, enable **Notify Remote Clients** on a replicated receiver and bind **On Remote Input**. Clients for which that actor is relevant at delivery receive the notification.

## SaveGame

Get **IOExtended World** using **Get World Subsystem** in Blueprint. Call **Save IO Slot** or **Load IO Slot** on the host with the same slot name and user index. Both return a success flag. Use **Capture IO Save** and **Restore IO Save** to integrate with a custom save flow.

| Saved data | Restored behavior |
| --- | --- |
| `MaxFires` | Each matching connection gets its used fire count back. One group send to twenty lamps consumes one use. A limit of zero permits unlimited sends. |
| Pending deliveries | Each accepted recipient retains the input, typed value and remaining game-time delay. Reloading a snapshot replaces the current queue. |
| Owner properties | Enable **Save Owner Properties** on the component class and mark the desired actor fields **SaveGame**. Use **On State Restored** to update light, material or animation. |

Snapshots are tied to the map and format version. Capture them between gameplay command handlers. Placed endpoints use actor and component identity. For a spawned recipient, assign a map-unique **Persistent ID** before play, for example with **Assign Persistent Id** in the construction script. Recreate it with the same ID when loading. Saving fails if the queue contains a spawned target without a stable ID.

## World Partition

![A signal waiting at a relay while an engineer approaches the distant cell](media/partition-engineers.png)

1. Enable streaming on the World Partition map. Add components and inputs to spatially loaded actors. Use **Target Name** for group membership.
2. Open **Window → IOExtended** and choose **Rebuild partition index**. Save the changed map packages and external actors. Rebuild whenever recipients, names or port signatures change, and before cooking the map.
3. Choose **Named group** or **Direct actor** on the connection. The editor shows loaded recipients and the number of indexed offline endpoints. Select a compatible input.
4. Emit the output. An indexed actor can accept a command before its cell has ever loaded. Delivery waits until its component is ready after natural streaming and the delay has elapsed.

Recipients are fixed at emission. A lamp added to the group later receives subsequent events. An unloaded target outside the index is skipped. Accepted offline deliveries survive SaveGame. The index represents placed spatial actors in the saved map.

## Verification

Run **IOExtended** under **Session Frontend → Automation**. The full demo project has five tests covering connections and undo/redo, addressing, typed values, cycles, and the SwitchLamp and SignalHall maps in PIE. An empty project with the prebuilt plugin has two tests, **IOExtended.Editor.Connections** and **IOExtended.Runtime.Delivery**.

Run PowerShell from the repository with the Win64 Development demo extracted. Change the demo directory to match your installation.

```powershell
$demo = 'C:/Games/SignalHall'
$game = Join-Path $demo 'IOExtendedDemo/Binaries/Win64/IOExtendedDemo.exe'
./Scripts/Test-Network.ps1 -Binary $game
& $game /Game/Maps/PartitionDelivery -IOPartitionProbe -nullrhi -unattended -nosound
```

The network script starts a listen server and a client, switches off the hall, connects a late joiner and restores the lights from that client. All three logs are written to **Saved/Network**. Both clients should finish with 20 lit lamps and a closed door.

The **PartitionDelivery** probe queues a direct and group command before the first cell load. It saves to disk, reopens the map, restores twice and checks the delay, fire limit and receipt count. It then verifies the lamp state across a second unload and reload. A passing run logs **IO_PARTITION PASS** and exits with code 0. For a rendered check with simulated input, pass `-IOPreviewDir=<absolute_directory>` to the demo.
