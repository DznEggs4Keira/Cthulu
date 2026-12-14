# The Unreal C++ Primer

What all the strange-looking macros actually do. Unreal C++ is regular C++ plus a code
generator; almost everything confusing comes from that code generator.

## The big idea: reflection

Plain C++ throws away type information when it compiles. The compiled program has no idea a
class was ever called `UInventoryWidget` or that it had a field named `SlotCount`.

Unreal needs that information at runtime — to show properties in the Details panel, to save
them to disk, to let a Blueprint call a function, to garbage-collect objects safely.

So before the real compiler runs, **Unreal Header Tool (UHT)** scans your headers, finds the
macros, and writes a `.generated.h` / `.gen.cpp` pair describing your types. That generated
code is what makes the editor able to see your class at all.

This explains several rules that otherwise look arbitrary:

- `#include "MyClass.generated.h"` **must be the last include.** UHT assumes it.
- Every `UCLASS` needs `GENERATED_BODY()` on its first line — that's where the generated code
  gets pasted in.
- Adding a `UPROPERTY` requires a real compile, not just Live Coding.
- Generated files live in `Intermediate/`. Never edit them; they're rewritten every build.

## The prefixes

Unreal requires a one-letter prefix on every type, and it is load-bearing — UHT enforces it.

| Prefix | Means | Example |
| --- | --- | --- |
| `U` | A `UObject` — engine-managed, garbage-collected, but *not* placeable in a level | `UInventoryWidget` |
| `A` | An `AActor` — a `UObject` that can be placed in a level and has a position | `AFishTank` |
| `F` | A plain struct or class with no engine management. Ordinary C++ | `FVector`, `FString` |
| `E` | An enum | `EFishSpecies` |
| `T` | A template container | `TArray`, `TMap` |
| `I` | An interface | `IInteractable` |

Choosing between `U` and `A`: *does this thing exist somewhere in the world?* A fish tank
sitting in the level is an `AActor`. An inventory widget, a save-game object, a subsystem —
those are `UObject`s.

## The four macros

### `UCLASS(...)`

Registers the class with the engine. Common specifiers:

- `Blueprintable` — a Blueprint can inherit from this
- `BlueprintType` — this type can be a variable in a Blueprint graph
- `Abstract` — cannot be spawned directly; must be subclassed
- `meta = (DisplayName = "...")` — friendlier name in the editor's class picker

### `UPROPERTY(...)`

Registers a variable. Does three jobs, and the third is the one that bites:

1. Shows it in the Details panel (`EditAnywhere` and friends)
2. Exposes it to Blueprints (`BlueprintReadOnly` / `BlueprintReadWrite`)
3. **Tells the garbage collector this pointer is in use**

That third one matters enormously:

```cpp
UPROPERTY()
TObjectPtr<UInventoryWidget> Widget;   // safe — GC knows about it

UInventoryWidget* Widget;              // DANGER — GC may delete it, leaving a dangling pointer
```

An unmarked `UObject*` member is a crash waiting to happen. **Any pointer to a `UObject`
stored as a member variable gets a `UPROPERTY()`** — even an empty one with no specifiers.
That empty macro is doing real work.

`TObjectPtr<T>` is the modern spelling of `T*` for members. Behaves like a raw pointer; use
it for `UPROPERTY` members and plain `T*` for local variables and parameters.

### `UFUNCTION(...)`

Registers a function so Blueprints (or the network layer) can reach it. See
[architecture.md](architecture.md#3-give-blueprints-hooks-to-react-to) for
`BlueprintCallable` vs `BlueprintImplementableEvent` vs `BlueprintNativeEvent`.

`BlueprintPure` is worth knowing: a `BlueprintCallable` that has no side effects and just
returns a value. It appears in the graph without an execution pin — a getter.

### `GENERATED_BODY()`

The paste-point for generated code. First line inside the class, no semicolon. If you get a
wall of incomprehensible errors from a class you just wrote, check this is present and that
`.generated.h` is the last include.

## Types you'll use constantly

| Unreal | Standard C++ equivalent | Note |
| --- | --- | --- |
| `FString` | `std::string` | Mutable text. `TEXT("hello")` wraps literals |
| `FName` | — | Immutable, case-insensitive, super fast to compare. For identifiers |
| `FText` | — | User-facing text that can be translated. Use for anything on screen |
| `TArray<T>` | `std::vector<T>` | The default list |
| `TMap<K,V>` | `std::unordered_map` | Key-value |
| `int32` / `float` | `int` / `float` | Unreal prefers explicit widths |

Always wrap string literals in `TEXT(...)`. It handles wide-character encoding; without it
you get conversion warnings or mangled text.

## Where the memory rules differ from normal C++

You almost never write `new` or `delete`.

- **`UObject`s** are created with `NewObject<UMyThing>(Outer)` and destroyed by the garbage
  collector when nothing holds a `UPROPERTY` reference to them.
- **Actors** are created with `World->SpawnActor<AMyActor>(...)` and removed with `Destroy()`.
- **Plain `F` structs** follow ordinary C++ rules — put them on the stack, pass by const
  reference.

The GC runs on a timer and collects anything unreachable from a root. "Reachable" means
"referenced through a `UPROPERTY`." Hence the rule above.

## Modules and `Build.cs`

`Source/Cthulu/Cthulu.Build.cs` lists which engine modules we link against:

```csharp
PublicDependencyModuleNames.AddRange(new string[] {
    "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput" });
```

When you include an engine header and get `unresolved external symbol` at **link** time (not
compile time), the module isn't listed here. Add it and rebuild. Common additions:

| Want to use | Add |
| --- | --- |
| UMG widgets in C++ | `UMG` |
| Slate types directly | `Slate`, `SlateCore` |
| `AFunctionalTest` | `FunctionalTesting` |
| Gameplay Tags | `GameplayTags` |

Note `UMG` is currently only in `Cthulu.uproject`'s `AdditionalDependencies`, which affects
Blueprint tooling — not C++ linking. Writing C++ that touches `UUserWidget` beyond what
`Engine` provides means adding `"UMG"` to `Build.cs` too.

## Build vs. Live Coding

| Change | What to do |
| --- | --- |
| Edited a function body | Live Coding: `Ctrl+Alt+F11` in the editor. Seconds |
| Added/removed a `UPROPERTY`, `UFUNCTION`, or class | Close the editor, run a full build |
| Added a new `.h`/`.cpp` file | Close the editor, run a full build |
| Changed `Build.cs` or the `.uproject` | Full build; regenerate project files too |

Pushing Live Coding past what it supports gives strange errors or a crash on the next editor
launch. When something is inexplicable, close the editor and do a clean build before
debugging further.

## Structs, enums and Data Tables

**`USTRUCT(BlueprintType)`** marks a plain data bundle (`F` prefix) that the editor and
Blueprints understand. Members are public — a struct is data, not an object with rules.

**`UENUM(BlueprintType)`** on an `enum class Name : uint8` gives you a dropdown in the editor.
Levels save the enum's *number*, so never reorder the entries — add new ones at the end.

**Data Tables** are spreadsheets inside Unreal. A struct that inherits `FTableRowBase` defines
the columns (`FFishSpeciesRow`); the Data Table asset holds the rows. Each row has a **row
name** (an `FName`) that acts as its ID.

To point at one row, use **`FDataTableRowHandle`** — it stores "which table + which row
name". `Handle.GetRow<FFishSpeciesRow>(TEXT("who's asking"))` returns a pointer to the row, or
`nullptr` if it's missing. Add `meta=(RowType="/Script/Cthulu.FishSpeciesRow")` to the
`UPROPERTY` and the editor's picker only offers tables of that row type.

Data Table vs. Chooser Table: a Data Table *stores facts* (one row per fish). A Chooser Table
*makes a decision* from conditions ("if this and that, pick this result").

## Components

An actor is a container; **components** are the parts inside it — a mesh, a box, a camera, a
piece of behaviour. They're built in the actor's constructor:

```cpp
Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
Mesh->SetupAttachment(Root);   // hang it off another component
```

The `TEXT("Mesh")` name is the component's identity — Blueprints and saved levels find it by
that name, so don't rename it casually.

Components aren't only for optional extras. Splitting one actor's separate systems (movement,
age, hunger) into components keeps each in its own file with its own tests, its own Details
panel section, and its own tick rate. Every `ACharacter` carries a `CharacterMovementComponent`.

There are two kinds:
- **Scene components** (`USceneComponent` and children such as meshes and boxes) have a
  position, so they attach to each other in a tree (`SetupAttachment`).
- **Actor components** (`UActorComponent`) have no position. They aren't attached to
  anything; they just live on the actor and run logic. `UFishMovementComponent` is one.

A plain `USceneComponent` with nothing in it is still useful as a **pivot**: a handle you can
move, rotate or scale to affect everything under it. `AFish` has `Root → Pivot → Mesh`, and
turns the fish around by spinning `Pivot` 180° around the vertical axis. That leaves the
mesh's own settings alone.

**Trap: negative scale on a parent of a rotated child.** A common 2D trick is to flip a
sprite by scaling it to −1. In Unreal, transforms are stored as separate location / rotation
/ scale. When a parent is scaled negatively and its child is rotated, the combination can't
always be represented that way, so Unreal turns it into a different rotation. We tried it, and
the fish tumbled like a coin instead of mirroring. Prefer rotating, or put negative scale only
on the very last component in the chain.

## Ticking: running code every frame

`Tick(DeltaTime)` on an actor, or `TickComponent(DeltaTime, ...)` on a component, runs once
per frame. **`DeltaTime`** is the seconds since the last frame, about 0.016 at 60 fps. Always
multiply speeds by it (`Position += Velocity * DeltaTime`). Otherwise a fish swims twice as
fast on a 120 fps machine.

Ticking is opt-in, set in the constructor:

```cpp
PrimaryActorTick.bCanEverTick = false;      // on an actor
PrimaryComponentTick.bCanEverTick = true;   // on a component
```

An actor and its components tick **independently**. `AFish` doesn't tick, but its movement
component does. That's the point: only systems that need per-frame work pay for it.
Hundreds of ticking objects are fine; thousands doing heavy work each frame are where
performance goes.

Keep per-frame work light. `UFishMovementComponent` copies its species numbers once in
`BeginPlay` rather than looking them up in the Data Table every frame. It also only changes
the pivot's scale on frames where it actually changed.

## Moving and renaming assets: redirectors

Assets refer to each other by **path**, e.g. `/Game/Assets/Fish/Clownfish_Adult`. When you
move or rename an asset in the editor, Unreal leaves a hidden **redirector** at the old path,
saying "this moved over there". Anything still using the old path follows the redirector, so
nothing breaks.

Redirectors are meant to be temporary:
- **Fix Up Redirectors** (right-click a folder) updates everything that uses the old path, then
  deletes the redirectors.
- **Only assets on your machine get updated.** If a teammate's branch has assets you don't,
  their references stay pointed at the old path. If the redirector is gone too, they break.
  That's what happened in December when `Assets/Assets/` was flattened (see the
  [2026-12-07 devlog](devlog/2026-12-07.md)).

Rules:
1. Move and rename **in the editor**, never in Explorer or with git. The editor fixes up
   references; Explorer doesn't.
2. Merge everyone's work **before** a big reorganisation, then reorganise, run Fix Up
   Redirectors, and commit that on its own.
3. Never rename a Data Table row or a C++ class a Blueprint inherits from casually. Those
   have no redirectors.

## Merge conflicts on binary assets

Git can't merge a `.uasset` or `.umap` — there's no way to combine two versions of a binary
file. With Git LFS, the file in git is a small text "pointer" to the real file. If a merge
conflicts, git writes its conflict markers (`<<<<<<<`, `=======`, `>>>>>>>`) into that pointer.
**Never commit it like that.** The file becomes text that Unreal can't open, and it disappears
from the Content Browser (that's what happened to `BP_PC`). Pick one whole version instead:

```
git checkout --ours   Content/Path/To/Asset.uasset   # keep yours
git checkout --theirs Content/Path/To/Asset.uasset   # keep theirs
```

Then open it in the editor to check it before committing. If both versions had changes you
need, redo one side's changes by hand in the editor. The best prevention is not editing the
same asset at the same time; the maps are LFS-lockable for that reason.

## Spawning actors, and deferred spawning

`World->SpawnActor<T>(Class, Transform)` creates an actor and immediately runs its
construction script and `BeginPlay`. Sometimes you need to hand the actor data *before*
`BeginPlay` — so it starts up complete. That's **deferred spawning**:

```cpp
AFish* Fish = World->SpawnActorDeferred<AFish>(FishClass, Transform, Owner);
Fish->InitializeFish(Species, this);   // give it its data first
Fish->FinishSpawning(Transform);       // now construction script + BeginPlay run
```

`TSubclassOf<AFish>` is a variable holding a *class* (not an instance) that must be `AFish`
or a child of it. It's how C++ is told "spawn the Blueprint version" without knowing its name.

## The Class Default Object (CDO)

For every class, Unreal builds one template instance from the constructor: the **CDO**.
Every spawned actor starts as a copy of it, and the values you set in a Blueprint's *Class
Defaults* are edits to the Blueprint's CDO. `GetDefault<AFish>()` returns it — handy in tests,
and it exists even for `Abstract` classes.

## Delegates: events you can subscribe to

A delegate is an event other code can listen to. Declaring one describes its shape:

```cpp
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnAquariumFishChanged, AAquarium*, Aquarium, AFish*, Fish);
```

- **DYNAMIC** — Blueprints can bind to it (it works through reflection, so it's a bit slower).
- **MULTICAST** — any number of listeners.
- Expose it with `UPROPERTY(BlueprintAssignable)` and it appears as a bindable event in
  Blueprint graphs.

Firing it: `OnFishAdded.Broadcast(this, NewFish);`. Listening from C++:
`OtherActor->OnDestroyed.AddDynamic(this, &AMyClass::HandleIt);` — the handler **must be a
`UFUNCTION()`**, because dynamic delegates find it by name. Forgetting `UFUNCTION()` compiles
fine and then fails at runtime with *"Unable to bind delegate"* — a classic trap.

## Materials: assets, instances, and dynamic instances

- A **Material** (`M_`) is the shader graph. Editing it means recompiling shaders.
- A **Material Instance** (`MI_`) is an asset that reuses a material's graph with different
  parameter values (textures, colours, numbers). No recompile. Made in the editor.
- A **Dynamic Material Instance** (MID) is the same idea created *at runtime* in code, owned
  by one mesh. Use it when each actor needs its own values — like each fish its own texture.

```cpp
UMaterialInstanceDynamic* Mat = Mesh->CreateAndSetMaterialInstanceDynamic(0); // slot 0
Mat->SetTextureParameterValue(TEXT("FishTexture"), Texture);
```

Why not just change the material? A material asset is **shared** by every mesh using it —
changing it changes all of them. The MID is a private copy.

Trap: setting a parameter name that doesn't exist in the material **silently does nothing**.
Names must match exactly. `AFish` checks first and logs a warning instead.

**Overlay materials.** Every mesh component has an *Overlay Material* (Details → Rendering,
hidden under the advanced arrow), and since UE 5.5 a per-slot version too. An overlay draws
the **whole mesh a second time**, on top, with that material. It's meant for effects like
outlines or a hit flash. It's also easy to fill by accident, and then you see two images
stacked with no error anywhere. A mesh *asset* can carry an overlay too, and
`GetOverlayMaterial()` returns either one.

## Passing things to functions: value, reference, pointer

Every parameter is handed over in one of three ways, and our code uses all three on purpose:

| Written as | What the function gets | Used for |
| --- | --- | --- |
| `FVector V` | its own **copy**; changes vanish when it returns | small things (`float`, `bool`); functions that return a new result, like `FishSteering::Step` |
| `const FVector& V` | the caller's **actual** variable, read-only | reading structs without copying them |
| `FVector& V` | the caller's actual variable, writable | "out" parameters that fill in the caller's variable (`GetSpeciesData(FFishSpeciesRow& OutSpecies)`), or things that must change (`FRandomStream&`, which advances as it's used) |
| `AFish* F` | a copy of an **address**, which still leads to the same object; can be `nullptr` | anything that might not exist, and every `UObject` |

- `&C` means "the address of `C`". `*Ptr` means "the thing at this address": it turns a
  pointer into the object, for example to pass it to a function that wants a reference
  (`FindLookProblems(*Mesh)`). `Ptr->X` is shorthand for `(*Ptr).X`.
- A pointer can be null, so **check it before using it**. A reference can't be null, so
  taking a `const T&` also tells callers "there must be one".
- The compiler checks rules, not intentions. Changing a by-value copy is legal and does
  nothing for the caller. A test catches that, and `const` turns your intention ("I won't
  change this") into a rule the compiler enforces.
- UE5's `FVector` is made of **doubles**. `TestEqual(TEXT("..."), V.X, 1.0f)` won't compile
  ("C2666: overloaded functions have similar conversions") because it mixes a double with a
  float. Write `1.0`, without the `f`.

## Logging

`UE_LOG(LogCthulu, Warning, TEXT("%s is full"), *GetName());` writes to *Window → Output
Log*. `LogCthulu` is our category (declared in `Public/CthuluLog.h` — include that to use it) — filter the Output Log by it.
`%s` needs an `FString` dereferenced with `*`; `%d` is an integer; `%.2f` a float.
Verbosity: `Log` (info), `Warning` (yellow), `Error` (red).

## When you're stuck

- **`unresolved external symbol`** → a missing module in `Build.cs`, or a declared-but-not-
  defined function.
- **Errors pointing at `.generated.h`** → the include isn't last, or `GENERATED_BODY()` is
  missing, or UHT choked on a macro above.
- **Editor crashes on load after a code change** → delete `Binaries/` and `Intermediate/` and
  rebuild. This fixes a genuinely surprising number of things and costs only build time.
- **Blueprint says a C++ parent is missing** → the module failed to compile, so the class
  doesn't exist. Fix the build error first; don't touch the Blueprint.
