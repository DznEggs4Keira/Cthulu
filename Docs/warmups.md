# Warm-ups

Every dev session starts with a short warm-up before the real work. Claude picks a topic from
something this project uses or has run into, walks through it in **our own code**, and then
sets one small exercise (about 10–20 minutes). The point is to build confidence and keep in
touch with C++ syntax, Unreal quirks, debugging and good coding habits.

**Kinds of exercise** (they rotate):
- **Debug it.** Claude plants a bug on a throwaway branch. You find it from the symptom (a
  build error, a failing test, odd behaviour in game), explain it, and fix it.
- **Write a slice.** A small piece of real-looking code (a function, a test, a property),
  written by you with guidance.
- **Concept drill.** A short by-hand exercise to make a fundamental click: predict what a
  snippet does, trace a pointer, spot what the garbage collector would do.

**Rule:** exercise code never ends up in `dev` by accident. Warm-ups happen on a
`warmup/YYYY-MM-DD` branch (or in a scratch test) and are thrown away afterwards, unless
we decide to keep something on purpose.

**Topic ideas**, drawn from what the project has used so far. They're picked at random and
not repeated until the list is used up. New ones get added as the project grows.

- Pointers vs references vs values (`AFish*`, `const FVector&`, `FVector`)
- `UPROPERTY` and the garbage collector: why `TObjectPtr` members need it
- `const` correctness (`const` methods, `const` parameters)
- Headers vs `.cpp`, forward declarations, include order, `CTHULU_API`
- `UCLASS` specifiers: `Abstract`, `Blueprintable`, `BlueprintType`
- `UPROPERTY` specifiers: `EditDefaultsOnly` vs `EditAnywhere`, `BlueprintReadOnly`, `meta`
- The Class Default Object (CDO) and constructors vs `BeginPlay`
- Components: `CreateDefaultSubobject`, attachment, scene vs actor components
- Ticking and `DeltaTime`
- Transforms: world vs local space, `TransformPosition` / `InverseTransformPosition`
- Vectors: dot product, normalising, `GetClampedToMaxSize`
- Delegates: declaring, `AddDynamic`, `Broadcast`
- Deferred spawning
- Data Tables and `FDataTableRowHandle`
- Materials and Dynamic Material Instances
- Logging with `UE_LOG` and reading the Output Log
- Writing an automation test; reading a failing one
- Reading a compiler error (C1083, unresolved externals, UHT errors)
- Namespaces of plain functions vs member functions
- `enum class` and `UENUM`
- Random streams and seeds
- Redirectors and moving assets; binary merge conflicts

## Log

| Date | Topic | Exercise | Notes |
| --- | --- | --- | --- |
| 2026-12-14 | Pointers vs references vs values | Concept drill: write `AddTenByValue/Reference/Pointer`, predict `X` after each, run a test | Function bodies (incl. null check) right first time. Predictions missed: by value → 0 (the function changed a copy), by pointer → 10 (the *address* is copied, but it still leads to the caller's variable). Bonus: the compiler checks rules, not intent; tests and `const` are how you catch "does nothing". Side lesson: C2666 ambiguous overload. UE5 `FVector` is `double`, so `TestEqual(double, float)` won't compile. |
