# Architecture

## The C++ / Blueprint split

The project is built in two layers.

**C++ layer — the rules.** How much a fish is worth. When a tank goes bad. What "buy" means.
Written once, tested, and hard to break by accident.

**Blueprint layer — the presentation and the tuning.** Which mesh, which colour, how many
seconds, where the button sits. Changed in the editor in seconds, no compile.

Concretely, a C++ class in this project should be written so a Blueprint can subclass it and
customise it *without touching C++ again*. That means three habits:

### 1. Mark base classes `Abstract`

```cpp
UCLASS(Abstract, Blueprintable, BlueprintType)
class CTHULU_API UInventoryWidget : public UUserWidget
```

- `Abstract` — this class can never be placed or spawned directly. It exists to be inherited
  from. If you try to drag it into a level, the editor stops you. This is a *good* error: it
  means you meant to use the Blueprint child.
- `Blueprintable` — a Blueprint is allowed to use it as a parent class.
- `BlueprintType` — a variable of this type can exist inside a Blueprint graph.

### 2. Expose tuning values, don't hardcode them

```cpp
UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Inventory",
          meta = (ClampMin = "1", ToolTip = "How many item slots the bar shows."))
int32 SlotCount = 8;
```

The `= 8` is a *default*, not a decision. The Blueprint child can override it in the editor's
Details panel. `ClampMin` stops a nonsense value being typed in, and `ToolTip` explains it to
whoever is editing — including future-me.

Which specifier to use:

| Specifier | Means |
| --- | --- |
| `EditDefaultsOnly` | Edit on the Blueprint class (the "template"), same for every instance |
| `EditInstanceOnly` | Edit per placed actor in the level |
| `EditAnywhere` | Both |
| `BlueprintReadOnly` | Blueprint graphs can read it |
| `BlueprintReadWrite` | Blueprint graphs can read and change it |

Default to `EditDefaultsOnly, BlueprintReadOnly` and loosen only when there's a reason.
Read-only by default means the C++ stays in charge of the rule.

### 3. Give Blueprints hooks to react to

Three ways C++ and Blueprint talk to each other:

| Markup | Direction | Use it when |
| --- | --- | --- |
| `UFUNCTION(BlueprintCallable)` | BP calls C++ | The Blueprint wants to *do* something: "sell this fish" |
| `UFUNCTION(BlueprintImplementableEvent)` | C++ calls BP, no C++ body at all | Pure presentation: "play the sold animation" |
| `UFUNCTION(BlueprintNativeEvent)` | C++ calls BP, with a C++ default | There's sensible default behaviour a Blueprint may override |

`BlueprintImplementableEvent` is the workhorse for designer-facing hooks. C++ decides *when*
something happened; the Blueprint decides what it looks like:

```cpp
/** Fired after an item is added. Use this to play feedback — sound, animation, popup. */
UFUNCTION(BlueprintImplementableEvent, Category = "Inventory")
void OnItemAdded(int32 SlotIndex);
```

You declare it and never write a body — Unreal generates one. Calling `OnItemAdded(3)` from
C++ fires the event node in the Blueprint graph.

---

## Systems

### Inventory UI

- `Source/Cthulu/Public/InventoryWidget.h` — `UInventoryWidget`, an abstract `UUserWidget` base.
- Intended child: a widget Blueprint in `Content/Code/UI/`.

Currently a bare base class with no behaviour — the shape is set, the logic isn't written yet.
The previous `WInventoryBar` widget Blueprint was deleted in `20fa5b8` and needs rebuilding.

**Reparenting an existing widget Blueprint to a C++ class:** open the Blueprint → *File →
Reparent Blueprint* → pick the C++ class. Do this before adding much to the Blueprint; changing
the parent later can drop variables and break connections.

### Fish and tanks

The core of the game: fish living in tanks. Built in slices (see the
[devlog](devlog/2026-12-01.md) for the full plan). **Slices 1–2 are done:** fish spawn in a
tank and swim around it.

```
DT_FishSpecies (Data Table, rows of FFishSpeciesRow)
        │  "Goldfish" row: name, description, portrait, mesh, scale
        ▼
BP_Aquarium (child of AAquarium) ── on BeginPlay, for each StartingFish entry ──►  SpawnFish(row)
        │                                                                              │
        │  WaterVolume box = where the water is                                        ▼
        │  Capacity, WallMargin, TankType                                 BP_Fish (child of AFish)
        │                                                                  knows its species row
        └── keeps the list of fish, fires OnFishAdded / OnFishRemoved      and its aquarium
                                                                                   │
                                                          Movement (UFishMovementComponent)
                                                          ticks: rest → pick spot → swim → rest
```

| File | What it is |
| --- | --- |
| `Public/Fish/FishSpeciesRow.h` | `FFishSpeciesRow` — the columns of the species Data Table. One row per species; the **row name is the species' permanent ID**. `GetProblems()` lists anything missing. |
| `Public/Fish/TankType.h` | `ETankType` — Main / Mate / Sell. Never reorder (levels store the number). |
| `Public/Fish/Fish.h` | `AFish` — one fish. Holds its species (`FDataTableRowHandle`) and its tank. A hub: behaviours attach as components (movement now; age and hunger later). Components: `Root → Pivot → Mesh`, plus `Movement`. |
| `Public/Fish/FishMovementComponent.h` | `UFishMovementComponent` — the swimming "brain". Remembers resting/swimming, the target and velocity; calls `FishSteering` each frame; mirrors the card via `Pivot`. `SetMovementPaused` freezes it (for dragging, slice 4). |
| `Public/Fish/Aquarium.h` | `AAquarium` — water box, capacity, spawning, fish list, events. Also `FFishSpawnEntry` ("3 × Goldfish"). |
| `Public/Fish/AquariumRules.h` | Plain functions for tank rules. Today: how many fish fit. Later: transfer rules. |
| `Public/Fish/FishSteering.h` | Plain functions for fish maths: random point in the water, `Step` (one frame of "arrive" steering), `KeepInBox`, `UpdateFacing`. |
| `Public/Game/CthuluGameMode.h` | `ACthuluGameMode` — no player pawn; the view comes from a fixed camera. |

**Who owns what** (the question that decides where code goes):
- *What a species is* → the Data Table row.
- *What this particular fish is* → `AFish`.
- *Where the water is, how full the tank is* → `AAquarium`.
- *How this fish is moving right now* → its `Movement` component.
- *Which fish the player has selected* → the player controller (slice 3), not the tank.

**Setting it up in the editor.** Where they live: `Content/Data/DT_FishSpecies`, `Content/Blueprints/` (`BP_Fish`, `BP_Aquarium`, `BP_GM_Facility`), `Content/Assets/Fish/M_FishSprite`.

1. `DT_FishSpecies` — *Content Browser → right-click → Miscellaneous → Data Table →
   FishSpeciesRow*. Add a row per species: Display Name + Info Portrait is enough (the
   portrait is also used on the fish's body unless Swim Texture is set). Mesh is optional.
   Choose row names carefully: they're IDs.
2. `M_FishSprite` — see *Fish are 2D cards* below.
3. `BP_Fish` — Blueprint class, parent *Fish*. Select the **Mesh** component: Static Mesh =
   the engine's `Plane`, Material = `M_FishSprite`, and rotate it so that, **as seen through
   the tank camera**, the plane faces you and the fish appears upright. The Mesh's X axis then
   points to screen-right; swimming uses that to know which way is "right". Leave **Pivot**
   at its default transform.
4. `BP_Aquarium` — Blueprint class, parent *Aquarium*. In *Class Defaults* set **Fish Class**
   = `BP_Fish`. Add the tank mesh/glass as children of `WaterVolume`. Size the water with the
   box's **Box Extent**, not by scaling.
5. Place `BP_Aquarium` in `MMain` facing its camera. Fish spawn with the tank's rotation, so
   if you rotate a tank, re-check the plane in `BP_Fish` (step 3). On the placed copy set **Tank Type** and fill
   **Starting Fish** (pick `DT_FishSpecies` + a row, and a count).
6. `BP_GM_Facility` (in `Content/Blueprints/`) — Blueprint class, parent *Cthulu Game Mode*.
   In `MMain`'s *World Settings → GameMode Override* pick it.
7. Put a `CameraActor` facing the tank and set *Auto Activate for Player* = **Player 0**.

If no fish appear on Play, open *Window → Output Log* and filter for `LogCthulu` — the
aquarium says exactly why (no Fish Class, unknown row, row missing a mesh, tank full).

#### Fish are 2D cards

Each fish's body is a flat plane with one shared material, `M_FishSprite`. When a fish
spawns, `AFish` gives the plane a **Dynamic Material Instance** (its own private copy of
the material) and sets its `FishTexture` parameter to the species' texture. One material
serves every species; a new fish is still just a new table row. (Paper2D was considered and
rejected: it needs a plugin plus a Sprite asset per texture, and is legacy tech in UE5.)

Building `M_FishSprite`:
1. New Material. In its Details: **Blend Mode = Masked**, **Two Sided = on**.
2. Add a *Texture Sample*, right-click → *Convert to Parameter*, name it exactly
   **`FishTexture`** (must match *Texture Parameter Name* on `BP_Fish`). Give it any fish
   texture as a default so the preview isn't empty.
3. RGB → base colour (with Substrate on, that's the *Diffuse Albedo* pin of the Substrate
   Slab node). A (alpha) → **Opacity Mask** on the output node.

Why these settings:
- **Masked, not Translucent.** Each pixel is fully shown or fully cut out using the alpha.
  The fish sit behind translucent glass, and translucent-behind-translucent sorts badly
  (fish flicker and pop through each other). Masked sorts correctly and is cheaper.
- **Two Sided** so a mirrored card (a fish turning around) is still visible.
- **Lit** (default) so the tank lighting and Lumen affect the fish. If they look too dark,
  add some of the texture into Emissive rather than switching to Unlit.

Fish textures:
- **Same canvas size for every species** (e.g. 512×512, transparent padding). The card is
  square; a consistent canvas keeps proportions, and `MeshScale` sets the size.
- Must have an **alpha channel** (PNG/TGA with transparency) for the cut-out.
- Leave the texture group at default — **not "UI"**. UI textures have no mipmaps, and
  without mipmaps a small fish shimmers. The info panel widget is fine with default
  settings too.

If a fish shows up grey or blank, check the Output Log for `LogCthulu`: `AFish` warns if the
material has no parameter called `FishTexture`.

If a fish shows **two pictures on top of each other** (usually the default fish over the
species texture), the Mesh has an **Overlay Material** set. This happened twice while building
slice 2. An overlay draws the whole mesh a *second* time with that material, and only slot 0
gets the species texture, so the overlay copy keeps the default picture. Clear it in
`BP_Fish` → select *Mesh* → Details → *Rendering* (expand the advanced ▾ arrow) → *Overlay
Material* (or *Material Slots Overlay Material*). `AFish::FindLookProblems` checks for both
when a fish spawns and logs a `LogCthulu` warning that names the material. It warns rather
than clearing the overlay, so a mistake is never hidden. A deliberate overlay added at runtime
(for example, a selection highlight later) is set after spawning, so it doesn't trip the check.

#### How fish swim

Each fish loops: **rest** (a random time between the species' `MinRestTime` and
`MaxRestTime`) → **pick a random spot** in the water → **swim there** → rest again. A new
fish starts with a short random rest (up to `MaxStartDelay`), so a full tank doesn't set
off in unison.

The swimming is "arrive" steering, in `FishSteering::Step`:
- The fish wants to go at `SwimSpeed`, straight at the target.
- Near the target it wants to go slower — `√(2 × Acceleration × distance)`, the fastest speed
  it can still brake from in time (the same maths as a car's stopping distance). So it eases
  in, with nothing extra to tune.
- Its velocity can only change by `Acceleration` per second. That one limit makes it speed
  up gradually, brake gradually, and swing round turns in curves. **Low acceleration = lazy,
  floaty fish with wide turns; high = darting.**
- If a frame would carry it past the target, it lands exactly on it instead.

All of this happens in the **tank's local space** — a box centred on (0,0,0) — and the
result is converted to world space. `KeepInBox` stops a fish swinging wide into the glass.

**Facing.** "Right on screen" is taken from the card itself: the **Mesh's X axis**, as you
laid the plane out in `BP_Fish`. You already line the card up to look right through the
camera, so it knows which way is right, however the tank is rotated in the level. When a
fish's sideways speed along that axis passes `FacingThreshold`, it turns: the `Pivot` spins
around the vertical axis from 0° to 180° over `TurnDuration` seconds. At 180° the camera sees
the back of the card, which the Two Sided material draws mirrored, so the fish now points
the other way. The dead zone stops a fish swimming straight up from flickering.

Why the `Pivot`? Two jobs, two components. `Mesh` holds *how the card is laid out* (your
rotation in `BP_Fish`; code never touches it). `Pivot` holds *which way the fish is facing
right now* (code-owned). Turning the Mesh directly would mean fighting your setup every turn.
This is the common "visual root" pattern.

> **Trap we hit:** the first version mirrored the fish by scaling `Pivot` to −1 on Y. Unreal
> stores a transform as separate location / rotation / scale, and a negative scale on a parent
> whose child is rotated can't always be combined exactly. Unreal re-expressed it as a
> different rotation, and the fish tumbled like a coin instead of mirroring. Rotating has no
> such problem. It also assumed the tank's Y axis was "sideways", which wasn't true in `MMain`.
> Hence the rule now comes from the card, and is tested in `FishFaceTheWayTheySwim`.

**Tuning** — where each knob lives:

| Knob | Where | What it does |
| --- | --- | --- |
| Swim Speed, Acceleration, Min/Max Rest Time | `DT_FishSpecies` row (*Swimming*) | Per-species personality |
| Facing Threshold, Turn Duration, Max Start Delay | `BP_Fish` → select **Movement** | Same for every fish |
| Texture Faces Right | `BP_Fish` → **Movement** | On = fish art is drawn facing right (the convention). Flip it if every fish swims backwards |
| Wall Margin | placed `BP_Aquarium` | How far fish stay from the glass |

Speeds are in the water volume's *unscaled* units — another reason to size tanks with Box
Extent, not scale. A tank that is thin along the camera direction (the Y extent in `MMain`) keeps fish from swimming toward and away from
the camera, which flat cards don't show well.

**Known traps:**
- Renaming a Data Table row breaks every reference to it. Add a new row instead.
- Don't move or scale `Pivot` in `BP_Fish`. The movement component overwrites its scale.
- The Data Table holds hard references, so loading it loads every fish mesh and portrait.
  Fine for dozens of species; revisit (soft references) if it grows to hundreds.

### CRT camera-feed monitors

The facility is watched through in-world CRT screens, each showing a live feed of a fish tank.

The chain, for each monitor:

```
SceneCaptureComponent2D in MMain   →   RT_Tank*.uasset   →   M_Tank*.uasset   →   monitor mesh
   (a camera that renders               (a Render Target:      (samples the RT and     (the screen
    to a texture instead of              a texture the         adds scanlines /         in the
    to the screen)                       engine writes to      digital static)          level)
                                         every frame)
```

Assets in `Content/Materials/Monitors/`:

| Render target | Material | Feed |
| --- | --- | --- |
| `RT_TankMain` | `M_TankMain` | Main tank |
| `RT_TankSell` | `M_TankSell` | Sell tank |
| `RT_TankExtra` | `M_TankExtra` | Extra tank |
| `RT_TankMate` | *(none yet)* | Mate tank — render target exists, material missing |

**To add a monitor:** create an `RT_` render target, create an `M_` material that samples it,
place a `SceneCaptureComponent2D` in `MMain` with its *Texture Target* set to the new render
target, and apply the material to the screen mesh.

**Cost warning:** every scene capture renders the world an extra time, every frame. Four
monitors ≈ five full renders per frame. If the framerate falls off a cliff, this is the first
place to look. The fix is to lower each render target's resolution, or set the capture to
update only when the monitor is actually visible.

---

## Project-wide settings worth knowing

In `Config/DefaultEngine.ini`, chosen deliberately — don't "fix" them without a reason:

- **Static lighting is off**; Lumen provides dynamic GI and reflections. Never bake lightmaps.
- **Substrate** materials are enabled — the newer, more flexible material system.
- **Ray tracing** and **virtual shadow maps** are on. DX12 / Shader Model 6 required.
- `L_MainMenu_Art` (the main menu) is both the game default map and the editor startup map.
  `MMain` is the facility level the Play button loads.
- `ActiveGameNameRedirects` maps the old `TP_Blank` template name to `/Script/Cthulu`. Leave
  those lines alone or older assets stop loading.
