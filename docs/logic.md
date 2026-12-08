# Logic actors and variables

## Place a logic actor

1. Enable IOExtended and open **Window → Place Actors** in the level editor. Select **IOExtended** in the category strip to see all 16 built-in actors. Hover over an actor in the list to see its purpose, typed inputs and outputs in the editor’s language (English or Russian). For **Case** and **Variables** the tooltip shows port patterns, since their names come from the placed instance.
2. Drag **I/O Relay**, **I/O Counter** or another entry into the level viewport. Select the placed instance to edit its settings in **Details**.
3. With the sender selected, open **Window → IOExtended → Outputs**. Choose **+ Add**, pick the output, set **Address** to **Direct actor**, then choose the target instance and its input. Use **Named group** to address multiple compatible actors. A signal-only input needs no parameter.

[Install the plugin](../README.md#install) · [Illustrated editor workflow (PDF)](IOExtended-Editor-Workflow.pdf)

![The native Place Actors palette with IOExtended selected, showing all sixteen logic actors.](media/place-actors.png)

Hovering over **I/O Variables** in that list opens this tooltip. The named ports appear after you add a variable to the instance’s **Definitions**.

![The Variables tooltip in Unreal Editor lists the generated write ports, the change signal and two ways to read a variable.](media/place-actors-hover.png)

[Runnable variable and gate example](https://github.com/hutler/IOExtended-FuseBox)

## Recognize actors in the viewport

Each entry in Place Actors has a distinct glyph. Drop it into a level and the same glyph appears as a camera-facing billboard at its origin. Blueprint subclasses inherit the icon of their built-in parent. Press **G** in the level viewport to toggle Game View and hide or show editor sprites. IOExtended creates these billboards only in editor worlds.

Teal marks signal flow, amber marks state and decisions, blue marks timers, motion and spawning, and pink marks level integration. The glyph identifies the individual actor even when two actors have the same accent. The port reference below shows the icon next to each actor’s name. [Open the icon legend](media/logic-actor-icons.png)

![Sixteen IOExtended actors placed in a level, each showing its own billboard in the Unreal Editor viewport.](media/logic-billboards.png)

## Variable ports and delivery

- **Set.name** takes the variable’s declared type. **Add.name** takes a matching Integer or Float. **Toggle.name** flips a Bool. **Changed.name** fires once when the stored value changes. For an Integer named `Fuses`, send `2` to `Set.Fuses`. If the value changes, `Changed.Fuses` fires. To send the new number with that signal, set the connection’s value source to the `Fuses` variable. In Blueprint, call **Get Variable** on that container with the name `Fuses` to read it.
- For a connection to a typed input, choose **Value source → Variable**. The picker offers matching variables on loaded containers. IOExtended samples the value when the row fires. A delayed or streamed delivery carries that sample, including through SaveGame.
- **Compare** reads both operands when its `Test` arrives. It supports numeric ordering across Integer and Float, plus equality and inequality for Bool and Name. **Boolean Gate** reads every configured Bool when tested. An unavailable container, incompatible operands or an empty gate produces a reason in Trace.
- The server executes changes. Clients can read the replicated current values. Select **Save** individually for persistent variables. A placed container has a stable endpoint identity. Give a runtime-spawned container a unique **Persistent ID** before play when using slots.
- Run **Build → Map Check** after renaming variables, changing their types or editing operands. Renaming a variable also changes its generated port names. Update connections that use the old name.

## Actor ports

Select an actor name below to open its full bilingual help. In Unreal, select a built-in actor or its Blueprint subclass and choose **Window → IOExtended → Actor help**. The installed plugin includes both languages for offline use. Each entry covers setup, inputs, outputs and a wiring example. [Download the operator reference (17-page PDF)](IOExtended-Operators.pdf)

![The Russian help page for Compare in the IOExtended editor panel. It explains its six comparison operations and how to wire a fuse count to a door.](media/operator-help.png)

**Signal flow**

- <img src="../Plugins/IOExtended/Resources/ActorIcons/IOExtendedRelay.png" width="24" height="24" alt=""> **[Relay](../Plugins/IOExtended/Resources/ActorHelp/IOExtendedRelay.md)** · `Trigger` emits `Then` when enabled. Control it with `Enable`, `Disable` or `Toggle`. Blueprint subclasses can override `Trigger`.
- <img src="../Plugins/IOExtended/Resources/ActorIcons/IOAuto.png" width="24" height="24" alt=""> **[Auto](../Plugins/IOExtended/Resources/ActorHelp/IOAuto.md)** · Emits `OnStart` on the next timer tick after BeginPlay.
- <img src="../Plugins/IOExtended/Resources/ActorIcons/IOGlobalEvent.png" width="24" height="24" alt=""> **[Global Event](../Plugins/IOExtended/Resources/ActorHelp/IOGlobalEvent.md)** · `Broadcast` emits `OnEvent` on loaded matching listeners in the same world, including the sender if it has the same event name.
- <img src="../Plugins/IOExtended/Resources/ActorIcons/IOCase.png" width="24" height="24" alt=""> **[Case](../Plugins/IOExtended/Resources/ActorHelp/IOCase.md)** · Declare named cases. `Select(Name)` emits the matching `Case.name` output or `Default`.

**State and decisions**

- <img src="../Plugins/IOExtended/Resources/ActorIcons/IOVariables.png" width="24" height="24" alt=""> **[Variables](../Plugins/IOExtended/Resources/ActorHelp/IOVariables.md)** · Named Bool, Integer, Float and Name values, with the generated ports described above.
- <img src="../Plugins/IOExtended/Resources/ActorIcons/IOCounter.png" width="24" height="24" alt=""> **[Counter](../Plugins/IOExtended/Resources/ActorHelp/IOCounter.md)** · `Increment`, `Decrement`, `Add(Integer)`, `Set(Integer)`, `Reset`. Emits `Changed` on change and `ReachedTarget` when the new count equals the target.
- <img src="../Plugins/IOExtended/Resources/ActorIcons/IOBranch.png" width="24" height="24" alt=""> **[Branch](../Plugins/IOExtended/Resources/ActorHelp/IOBranch.md)** · `Set(Bool)` and `Toggle` change the condition. `Test` and `SetAndTest(Bool)` emit `True` or `False`.
- <img src="../Plugins/IOExtended/Resources/ActorIcons/IOCompare.png" width="24" height="24" alt=""> **[Compare](../Plugins/IOExtended/Resources/ActorHelp/IOCompare.md)** · `Test` evaluates two operands and emits `True` or `False`.
- <img src="../Plugins/IOExtended/Resources/ActorIcons/IOBooleanGate.png" width="24" height="24" alt=""> **[Boolean Gate](../Plugins/IOExtended/Resources/ActorHelp/IOBooleanGate.md)** · `Test` evaluates **All** or **Any** configured Bool operands and emits `True` or `False`.

**Time, movement and spawning**

- <img src="../Plugins/IOExtended/Resources/ActorIcons/IOSignalTimer.png" width="24" height="24" alt=""> **[Timer](../Plugins/IOExtended/Resources/ActorHelp/IOSignalTimer.md)** · `Start`, `Restart`, `Stop`. Emits `Tick` after the configured interval, optionally repeating.
- <img src="../Plugins/IOExtended/Resources/ActorIcons/IOSignalTimeline.png" width="24" height="24" alt=""> **[Timeline](../Plugins/IOExtended/Resources/ActorHelp/IOSignalTimeline.md)** · `Play`, `Restart`, `Reverse`, `Stop`, `Seek(Float)`. Read the normalized **Position** and sampled curve **Value** on `Update`. `Finished` signals the end in either direction.
- <img src="../Plugins/IOExtended/Resources/ActorIcons/IOMover.png" width="24" height="24" alt=""> **[Mover](../Plugins/IOExtended/Resources/ActorHelp/IOMover.md)** · `Open`, `Close`, `Stop`. Moves itself or a movable target through a world-space offset over the configured duration. Emits `Opened` and `Closed`. For an external target, configure movement replication on that actor when clients need to see it.
- <img src="../Plugins/IOExtended/Resources/ActorIcons/IOSpawner.png" width="24" height="24" alt=""> **[Spawner](../Plugins/IOExtended/Resources/ActorHelp/IOSpawner.md)** · `Spawn` creates the configured actor class at the spawner transform and emits `Spawned` or `Failed`. **Last Spawned** exposes the created actor.

**Level integration**

- <img src="../Plugins/IOExtended/Resources/ActorIcons/IOLookTrigger.png" width="24" height="24" alt=""> **[Look Trigger](../Plugins/IOExtended/Resources/ActorHelp/IOLookTrigger.md)** · `Enable`, `Disable`. With a player inside the box and viewing the configured focus within the cone, emits `OnLook`. Emits `OnLost` when the last qualifying player stops looking. The server samples the box and viewing angle.
- <img src="../Plugins/IOExtended/Resources/ActorIcons/IODataLayer.png" width="24" height="24" alt=""> **[Data Layer](../Plugins/IOExtended/Resources/ActorHelp/IODataLayer.md)** · `Load`, `Activate`, `Unload` request a runtime state for the assigned Data Layer asset. `Requested` means the manager accepted the call. Trace shows the separate moment an indexed I/O recipient becomes ready. An unsuccessful request emits `Failed`.
- <img src="../Plugins/IOExtended/Resources/ActorIcons/IOConsoleCommand.png" width="24" height="24" alt=""> **[Console Command](../Plugins/IOExtended/Resources/ActorHelp/IOConsoleCommand.md)** · `Execute` runs the command authored on the actor through the engine and emits `Executed` or `Failed`. Available commands depend on the engine build.

[Documentation index](README.md) · [Multiplayer, saves and streaming](runtime.en.md)
