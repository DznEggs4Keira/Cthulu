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
