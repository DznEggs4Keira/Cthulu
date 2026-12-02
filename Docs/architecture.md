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
[devlog](devlog/2026-12-01.md) for the full plan). **Slice 1 is done:** fish spawn in a tank.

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
```

| File | What it is |
| --- | --- |
| `Public/Fish/FishSpeciesRow.h` | `FFishSpeciesRow` — the columns of the species Data Table. One row per species; the **row name is the species' permanent ID**. `GetProblems()` lists anything missing. |
| `Public/Fish/TankType.h` | `ETankType` — Main / Mate / Sell. Never reorder (levels store the number). |
| `Public/Fish/Fish.h` | `AFish` — one fish. Holds its species (`FDataTableRowHandle`) and its tank. A hub: behaviours (movement, age, hunger) will attach as components. |
| `Public/Fish/Aquarium.h` | `AAquarium` — water box, capacity, spawning, fish list, events. Also `FFishSpawnEntry` ("3 × Goldfish"). |
| `Public/Fish/AquariumRules.h` | Plain functions for tank rules. Today: how many fish fit. Later: transfer rules. |
| `Public/Fish/FishSteering.h` | Plain functions for fish maths. Today: random point in the water. Slice 2: steering. |
| `Public/Game/CthuluGameMode.h` | `ACthuluGameMode` — no player pawn; the view comes from a fixed camera. |

**Who owns what** (the question that decides where code goes):
- *What a species is* → the Data Table row.
- *What this particular fish is* → `AFish`.
- *Where the water is, how full the tank is* → `AAquarium`.
- *Which fish the player has selected* → the player controller (slice 3), not the tank.

**Setting it up in the editor.** Where they live: `Content/Data/DT_FishSpecies`, `Content/Blueprints/` (`BP_Fish`, `BP_Aquarium`, `BP_GM_Facility`), `Content/Assets/Assets/Fish/M_FishSprite`.

1. `DT_FishSpecies` — *Content Browser → right-click → Miscellaneous → Data Table →
   FishSpeciesRow*. Add a row per species: Display Name + Info Portrait is enough (the
   portrait is also used on the fish's body unless Swim Texture is set). Mesh is optional.
   Choose row names carefully: they're IDs.
2. `M_FishSprite` — see *Fish are 2D cards* below.
3. `BP_Fish` — Blueprint class, parent *Fish*. Select the **Mesh** component: Static Mesh =
   the engine's `Plane`, Material = `M_FishSprite`, and rotate it so the plane faces the
   actor's forward (red arrow, +X) — try Pitch 90 or -90 and check in the viewport.
4. `BP_Aquarium` — Blueprint class, parent *Aquarium*. In *Class Defaults* set **Fish Class**
   = `BP_Fish`. Add the tank mesh/glass as children of `WaterVolume`. Size the water with the
   box's **Box Extent**, not by scaling.
5. Place `BP_Aquarium` in `MMain` with its **red arrow (+X) pointing at the camera** — fish
   spawn facing the tank's forward. On the placed copy set **Tank Type** and fill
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
- **Two Sided** so a mirrored card (slice 2: fish turning around) is still visible.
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

**Known traps:**
- Renaming a Data Table row breaks every reference to it. Add a new row instead.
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
