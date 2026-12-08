# Logic actors and variables

## Place a logic actor

1. Enable IOExtended and open **Window → Place Actors** in the level editor. Select **IOExtended** in the category strip to see all 16 built-in actors. If the strip shows icons only, hover to read their names.
2. Drag **I/O Relay**, **I/O Counter** or another entry into the level viewport. Select the placed instance to edit its settings in **Details**.
3. With the sender selected, open **Window → IOExtended → Outputs**. Choose **+ Add**, pick the output, set **Address** to **Direct actor**, then choose the target instance and its input. Use **Named group** to address multiple compatible actors. A signal-only input needs no parameter.

[Install the plugin](../README.md#install) · [Illustrated editor workflow (PDF)](IOExtended-Editor-Workflow.pdf)

![The native Place Actors palette with IOExtended selected, showing all sixteen logic actors.](media/place-actors.png)

[Runnable variable and gate example](https://github.com/hutler/IOExtended-FuseBox)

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
