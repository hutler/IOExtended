# IOExtended runtime guide

[Install the plugin](../README.md) · [English PDF](IOExtended-Guide-EN.pdf) · [Русский](runtime.md)

## Multiplayer

- **Emit Output** runs gameplay connections on the server or in standalone. A client call returns 0.
- For player actions, use a replicated actor owned by that player. Declare an output in both **Outputs** and **Client Requestable Outputs**, then call **Request Owned Output**. The server reads recipients, inputs and values from its connection rows. Check interaction distance and gameplay permissions in your server logic.
- Replicate the recipient's durable state. RepNotify properties let late joiners see a receiver’s current state.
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

In **Tools → Test Automation**, run **IOExtended.Editor.PlaceActors** to check all 16 palette entries and their placement factories, **IOExtended.Editor.Connections** to check connections and undo/redo, and **IOExtended.Runtime.Delivery** to exercise runtime delivery. The example repositories include map-specific checks for client requests and a saved queue crossing a cell load. [Signal Hall network tests](https://github.com/hutler/IOExtended-SignalHall) · [PartitionDelivery streaming test](https://github.com/hutler/IOExtended-PartitionDelivery)
