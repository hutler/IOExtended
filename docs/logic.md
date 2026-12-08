# Logic actors and variables

Place the following actors from **Place Actors**. Select the sender and edit its outputs in **Window → IOExtended**. A row can address one actor or every compatible member of a named group. A blank parameter means the input takes a signal only. [Install the plugin](../README.md#install-and-try-it)

## Play the wired example

Open `/Game/Maps/FuseBox` in the demo project and start PIE. Press **E** three times with the power off. The HUD shows three fuses and the door remains closed. Press **R** to enable power and open the door. Press **R** again to cut power and close it. **F5 / F9** save and load the host’s puzzle slot. Stop PIE and select the placed **FuseBox**, **Enough fuses** and **Power interlock** actors to inspect the connections.

![Fuse Box running in PIE after installing three fuses and switching on power](media/fuse-box-open.png)

## Make a fuse box

1. Place **I/O Variables**, label it `FuseBox`, and add three **Definitions**. Use `Fuses` (Integer, 0), `Required` (Integer, 3) and `PowerOn` (Bool, false). Turn on **Save** for `Fuses` and `PowerOn`. For a World Partition level, clear **Is Spatially Loaded** on this actor if the logic needs to read it throughout the map.
2. Connect the pickup’s output to `FuseBox.Add.Fuses`. Select **Literal** and enter **1**. Connect the power switch to `FuseBox.Toggle.PowerOn`. The container exposes these ports as soon as the definitions are configured.
3. Place **I/O Compare**. Set **Operation** to **Greater Or Equal**. Enable **Use Variable** on both operands and point them at `FuseBox.Fuses` and `FuseBox.Required`. Connect both `Changed.Fuses` and `Changed.PowerOn` to its `Test` input so either change reevaluates the door.
4. Connect the comparison’s `True` output to `Test` on an **I/O Boolean Gate**. Choose **All** and add `FuseBox.PowerOn` as a variable condition. To add another interlock, give it its own Bool condition and connect its change event to the comparison. **Any** allows one true condition to pass.
5. Connect the gate’s `True` output to the Signal Hall door’s `SetOpen` input with literal **true**. For a custom door, declare a Bool input and bind **On Value Received** to its movement logic. The wiring above latches the door open. To make it close when the requirement ceases to hold, wire the `False` outputs of the comparison and gate to `SetOpen(false)`.
6. Insert three fuses with power off. The door stays closed. Toggle power and the door opens. In **Trace**, select the `Changed` event showing `Fuses: 2 → 3` and the `Evaluated` events for the comparison and gate. The automated version builds its actors when **IOExtended.PIE.LogicPuzzle** starts in Signal Hall.

## Variable ports and delivery

- **Set.name** takes the variable’s declared type. **Add.name** takes a matching Integer or Float. **Toggle.name** flips a Bool. **Changed.name** fires once when the stored value changes. Use **Get Variable** to read the current typed value from Blueprint.
- For a connection to a typed input, choose **Value source → Variable**. The picker offers matching variables on loaded containers. IOExtended samples the value when the row fires. A delayed or streamed delivery carries that sample, including through SaveGame.
- **Compare** reads both operands when its `Test` arrives. It supports numeric ordering across Integer and Float, plus equality and inequality for Bool and Name. **Boolean Gate** reads every configured Bool when tested. An unavailable container, incompatible operands or an empty gate produces a reason in Trace.
- The server executes changes. Clients can read the replicated current values. Select **Save** individually for persistent variables. A placed container has a stable endpoint identity. Give a runtime-spawned container a unique **Persistent ID** before play when using slots.
- Run **Build → Map Check** after renaming variables, changing their types or editing operands. Renaming a variable also changes its generated port names. Update connections that use the old name.

## Actor ports

**Signal flow**

- **Relay** · `Trigger` emits `Then` when enabled. Control it with `Enable`, `Disable` or `Toggle`. Blueprint subclasses can override `Trigger`.
- **Auto** · Emits `OnStart` on the next timer tick after BeginPlay.
- **Global Event** · `Broadcast` emits `OnEvent` on loaded matching listeners in the same world, including the sender if it has the same event name.
- **Case** · Declare named cases. `Select(Name)` emits the matching `Case.name` output or `Default`.

**State and decisions**

- **Variables** · Named Bool, Integer, Float and Name values, with the generated ports described above.
- **Counter** · `Increment`, `Decrement`, `Add(Integer)`, `Set(Integer)`, `Reset`. Emits `Changed` on change and `ReachedTarget` when the new count equals the target.
- **Branch** · `Set(Bool)` and `Toggle` change the condition. `Test` and `SetAndTest(Bool)` emit `True` or `False`.
- **Compare** · `Test` evaluates two operands and emits `True` or `False`.
- **Boolean Gate** · `Test` evaluates **All** or **Any** configured Bool operands and emits `True` or `False`.

**Time, movement and spawning**

- **Timer** · `Start`, `Restart`, `Stop`. Emits `Tick` after the configured interval, optionally repeating.
- **Timeline** · `Play`, `Restart`, `Reverse`, `Stop`, `Seek(Float)`. Read the normalized **Position** and sampled curve **Value** on `Update`. `Finished` signals the end in either direction.
- **Mover** · `Open`, `Close`, `Stop`. Moves itself or a movable target through a world-space offset over the configured duration. Emits `Opened` and `Closed`. For an external target, configure movement replication on that actor when clients need to see it.
- **Spawner** · `Spawn` creates the configured actor class at the spawner transform and emits `Spawned` or `Failed`. **Last Spawned** exposes the created actor.

**Level integration**

- **Look Trigger** · `Enable`, `Disable`. With a player inside the box and viewing the configured focus within the cone, emits `OnLook`. Emits `OnLost` when the last qualifying player stops looking. The server samples the box and viewing angle.
- **Data Layer** · `Load`, `Activate`, `Unload` request a runtime state for the assigned Data Layer asset. `Requested` means the manager accepted the call. Trace shows the separate moment an indexed I/O recipient becomes ready. An unsuccessful request emits `Failed`.
- **Console Command** · `Execute` runs the command authored on the actor through the engine and emits `Executed` or `Failed`. Available commands depend on the engine build.

[Documentation index](README.md) · [Multiplayer, saves and streaming](runtime.en.md)
