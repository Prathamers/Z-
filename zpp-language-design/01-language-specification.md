# Z++ Language Specification v0.1

### *"Zero Gravity Plus Plus — The Language That Abolishes Friction"*

---

## Preamble

This document defines the conceptual specification for Z++, a next-generation, game-first programming language designed from the ground up to make real-time game development feel **weightless**. Every construct described herein exists to serve one principle: **the Antigravity Principle** — that game logic should float upward toward clarity, expressiveness, and joy, never dragged down by boilerplate, configuration, or accidental complexity.

Z++ is not an extension of any existing language. It is a clean-slate design born from the question:

> *"If we invented programming today, knowing that games are the most complex real-time software humans build — what would the language look like?"*

This specification describes the **what** and the **why** of every Z++ construct. It is a narrative document, not a formal grammar — because Z++ believes that **language design is storytelling**.

---

## 1. The World Block — Where Everything Begins

### Concept

Every Z++ program begins with a **World**. Not a `main()` function. Not a class with a static entry point. A **World**.

The World Block is the top-level construct of any Z++ program. It represents the entirety of the game's runtime universe — the space in which entities exist, systems execute, physics simulates, and events cascade. Declaring a World is a statement of intent: *"This is the universe I am building."*

### Philosophy

Traditional languages begin with procedures or objects. Z++ begins with **space**. A World is not a container — it is a **living environment**. When a developer opens a World Block, they are not writing a program; they are **defining the rules of a universe**.

### Structure

A World Block declares:

- **The name of the world** — a human-readable identifier that describes the game or level
- **World properties** — fundamental constants like simulation rate, render target, gravity default, and time scale
- **The entity population** — which entities exist at world-start
- **The active systems** — which systems are scheduled to run each frame
- **The event channels** — what event streams are available in this world
- **The physics profile** — the world's default physics behavior

### Lifecycle

When a Z++ runtime **launches** a World, the following sequence occurs:

1. **Anchor Phase** — The world's constants are locked in. Gravity, time scale, render dimensions are established.
2. **Populate Phase** — All declared entities are instantiated into the Float Zone memory arena.
3. **Wire Phase** — Systems are registered with the runtime scheduler. Event channels are opened.
4. **Pulse Phase** — The game loop begins its first tick. Systems execute. Physics simulates. The world is **alive**.

### Key Design Decision

The World Block is intentionally singular per executable context. A Z++ game runs **one World at a time**, though Worlds can **transition** to other Worlds (level changes, scene switches). This mirrors how game developers actually think: one level, one scene, one arena at a time.

Multiple Worlds can be **defined** in a project, but only one is **active**. This prevents the cognitive overhead of managing parallel runtime universes — a common pain point in traditional engines.

---

## 2. The Entity Declaration — Things That Exist

### Concept

An Entity in Z++ is **anything that exists in the World**. A player character. A bullet. A tree. A UI button. A sound emitter. An invisible trigger volume. If it has presence — spatial, logical, or temporal — it is an Entity.

### Philosophy

In traditional OOP languages, you create *objects* — abstract bundles of data and behavior defined by a *class*. In Z++, you declare *entities* — **things with identity and presence** defined by their *components*. The shift is not merely semantic. It is a fundamental reorientation:

- Objects are defined by **what they are** (inheritance hierarchy).
- Entities are defined by **what they have** (component composition).
- Objects **encapsulate** behavior.
- Entities **receive** behavior from Systems that observe them.

An Entity, by itself, is almost nothing — just an identity anchor in the World. It becomes meaningful through the Components attached to it and the Systems that act upon it.

### Declaration Style

Entity declarations in Z++ follow the principle of **progressive disclosure**:

- A bare entity declaration creates a named identity with no properties.
- Adding component attachments gives the entity data and characteristics.
- Adding behavior hints suggests which systems should prioritize this entity.
- Adding render layer assignments controls how and when the entity is drawn.
- Adding physics body definitions gives the entity physical presence in the simulation.

Each of these layers is **optional and additive**. A developer never writes more than they need.

### Entity Identity

Every Entity has:

- A **name** — human-readable, used in debugging and live inspection.
- A **tag set** — zero or more tags for filtering and querying (e.g., "enemy", "destructible", "boss").
- A **generation ID** — an internal runtime identifier used by the Float Zone memory model to track entity lifecycle without developer intervention.

### Entity Archetypes

Z++ supports **Archetypes** — reusable entity templates. An Archetype is not a class; it is a **blueprint**. When an entity is spawned from an Archetype, it receives copies of the Archetype's default components, which can then be individually overridden.

Archetypes can inherit from other Archetypes, but this is **composition-based inheritance**, not class-based. An Archetype that extends another simply **includes all its components and adds or overrides new ones**.

### Spawning and Despawning

Entities are **spawned** into a World — not instantiated. The vocabulary is deliberate. Spawning implies emergence into a living environment. Despawning implies removal from that environment. Both operations are **frame-safe**: an entity spawned mid-frame becomes active at the start of the next frame. An entity despawned mid-frame completes its current frame and is removed before the next.

This guarantees **deterministic behavior** — no entity appears or disappears mid-system-execution, preventing an entire category of bugs that plague traditional ECS implementations.

---

## 3. The Component Grammar — Data With Shape

### Concept

Components in Z++ are **pure data containers**. They hold the properties, attributes, and state that define what an Entity *has* and *is*. A Position component holds spatial coordinates. A Health component holds hit points. A Sprite component holds render data.

### Philosophy

The Component Grammar exists to make data declaration feel like **describing attributes in natural language**, not defining struct layouts. Z++ components are:

- **Lightweight** — declaring a component should feel like writing a sticky note, not a specification document.
- **Composable** — components can include other components, creating compound attributes without inheritance.
- **Self-documenting** — component names and field names should read like game design vocabulary.
- **Default-rich** — every field in a component should have a sensible default so that the most common use case requires zero configuration.

### Component Kinds

Z++ defines three kinds of components:

1. **Data Components** — Pure state holders. Position, Velocity, Health, Score. No behavior, no side effects.
2. **Marker Components** — Zero-size components that serve as flags. "IsPlayer", "IsFlying", "IsInvulnerable". They exist solely so that Systems can query for them.
3. **Resource Components** — Components that reference external assets. Textures, sound clips, animation data, shader programs. Resource Components are managed by the asset pipeline and are hot-reloadable.

### Composition Over Inheritance

Components in Z++ do **not** inherit from each other in the traditional sense. Instead, they use **embedding**: a component can embed another component, gaining all its fields as if they were its own, while remaining a distinct type in the ECS query system.

This means a `CharacterStats` component can embed `Health` and `Stamina` components, allowing Systems to query for `CharacterStats` **or** for `Health` specifically — both queries will match.

### Component Defaults

Every component field must specify a default value. This is enforced by the language because Z++ holds that **no entity should ever be in an undefined state**. If a developer spawns an entity with a Health component and does not specify hit points, the Health component's default provides a valid starting value.

This eliminates null-reference errors, uninitialized data bugs, and the defensive programming patterns they create.

---

## 4. The System Rhythm — Logic That Breathes

### Concept

Systems in Z++ are **functions that operate on entities matching specific component patterns, executed in rhythm with the game loop**. They are the heartbeat of every Z++ game.

### Philosophy

Traditional game code scatters logic across methods, callbacks, update functions, and event handlers. The developer must manually ensure that the right logic runs at the right time, in the right order, on the right data.

Z++ inverts this. Systems are declared with three properties:

1. **What they care about** — the component filter that selects which entities this system acts upon.
2. **When they execute** — the phase of the game loop in which they run (tick, fixed-tick, pre-render, post-render).
3. **What they do** — the transformation or logic applied to each matching entity.

The runtime handles scheduling, ordering, parallelization, and entity matching automatically. The developer writes **what**, not **when** or **how**.

### System Phases

Z++ defines five standard system phases, reflecting the real-time game loop:

1. **Pre-Tick** — Runs before the main simulation step. Used for input processing, network message ingestion, and preparation logic.
2. **Tick** — The primary simulation phase. Physics, AI, game logic, entity state mutations. Runs at a fixed timestep.
3. **Post-Tick** — Runs after simulation. Used for cleanup, event processing, and inter-system communication.
4. **Pre-Render** — Runs before rendering begins. Used for camera calculations, animation blending, visibility culling.
5. **Render** — The render submission phase. Systems in this phase prepare draw commands but do not mutate game state.

### Parallel Execution

Systems that operate on **non-overlapping** component sets are automatically scheduled for parallel execution by the Z++ runtime. The developer does not write threading code. The runtime analyzes component access patterns at system registration time and builds an optimal execution graph.

If two systems both read and write the same component type, they are automatically serialized. If one reads what another writes, they are ordered by dependency. The developer can provide **priority hints** to influence order when the runtime cannot determine it automatically.

### System Queries

A System's component filter is called a **Query**. Queries are the language-level mechanism for expressing "give me all entities that have X, Y, and Z components." Queries support:

- **Required components** — entities must have all of these.
- **Optional components** — if present, the component data is available; if absent, a None value is provided.
- **Excluded components** — entities with any of these components are filtered out.
- **Changed-only filters** — only entities whose specified components changed since last tick are included.

Changed-only filters are a performance primitive. In a world with 10,000 entities, a system that only needs to process those whose Health changed this frame can filter down to 3 entities without the developer writing any change-tracking code.

---

## 5. Gravity Zones & Physics Primitives — Physics as Grammar

### Concept

Z++ does not delegate physics to an external library. Physics is part of the **type system** and the **world grammar**. Gravity, collision, friction, restitution, force fields — these are **language-level constructs**, as fundamental as numbers and strings.

### Philosophy

In every traditional game engine, physics is a separate subsystem. You create a "physics body," attach it to a "game object," configure it through an inspector or API calls, and hope that the physics simulation and your game logic stay in sync.

Z++ dissolves this boundary. A physics body is not something you **attach** to an entity — it is a **component** like any other. Gravity is not a global setting — it is a **zone** defined in world-space. Collision is not an event you **subscribe to** — it is a **relationship** that the language understands natively.

### Physics Primitives

Z++ provides the following physics primitives as built-in types:

- **Rigidbody** — A component that gives an entity mass, velocity, angular velocity, and responsiveness to forces. Comes in three flavors: Dynamic (fully simulated), Kinematic (script-driven with collision), and Static (immovable world geometry).
- **Collider** — A spatial shape used for collision detection. Built-in shapes include Circle, Box, Capsule, Polygon, and Mesh. Colliders can be **solid** (physically blocking) or **sensor** (trigger volumes).
- **ForceField** — A spatial region that applies continuous forces to entities within it. Gravity wells, wind zones, magnetic attractors — all are ForceFields with different force functions.
- **Surface** — A component that defines material properties: friction, restitution (bounciness), density. Surfaces are applied to Colliders to control contact behavior.
- **Joint** — A constraint that links two entities physically. Spring joints, hinge joints, fixed joints, rope joints — all are built-in.

### Gravity Zones

Gravity in Z++ is not a single global vector. It is defined by **Gravity Zones** — spatial regions within the World that define local gravitational behavior. This design choice directly reflects the Antigravity philosophy:

- A World can have a **default gravity** (e.g., downward at 9.8 units/s²).
- **Gravity Zones** override the default within their spatial bounds. A Gravity Zone can define: zero gravity, inverted gravity, radial gravity (toward a point), directional gravity (along any vector), or custom gravity functions.
- When an entity with a Rigidbody enters a Gravity Zone, the zone's gravity replaces the world default for that entity **smoothly**, with configurable transition duration.
- **Gravity Zones can overlap**. When they do, their effects are blended based on a priority and falloff system.

This is the heart of Z++'s antigravity identity. Gravity is not a constant — it is a **spatial property** that the developer sculpts like terrain.

### Collision Layers

Z++ manages collision filtering through **Collision Layers** — named groups that define which entities can collide with which. Unlike traditional bitmask-based layer systems, Z++ uses **named relationships**:

- Layers are named ("player", "enemy", "projectile", "environment", "pickup").
- Collision rules are defined as **pair relationships** ("player collides with environment," "projectile collides with enemy").
- Any pairing not explicitly defined is treated as **non-colliding** by default.

This makes collision configuration **readable** — a developer can scan the world's collision rules and understand them in plain language.

---

## 6. The Event Cascade — Signals Across the World

### Concept

Events in Z++ are **named signals that propagate through the World**, carrying data from a source to any number of listeners. They are the nervous system of a Z++ game — enabling entities, systems, and the runtime itself to communicate without tight coupling.

### Philosophy

Traditional event systems require developers to: define an event type, create a dispatcher, register listeners, manage listener lifetimes, and handle the ordering of event processing manually. Z++ collapses all of this into a **single, language-level construct**: the Event Cascade.

An Event Cascade is a **river of signals** flowing through the World. Events are **fired** into the cascade. Systems and entities **observe** the cascade for events they care about. The runtime manages ordering, filtering, and lifetime automatically.

### Event Declaration

An Event is declared with:

- A **name** — human-readable, descriptive of what happened ("PlayerDied", "CoinCollected", "LevelComplete").
- A **payload** — the data carried by the event. This is defined as a lightweight component-like structure.
- A **priority** — an optional integer that influences processing order. Higher-priority events are delivered first.
- A **scope** — whether the event is **world-wide** (all listeners receive it) or **targeted** (only specific entities or systems receive it).

### Event Observation

Systems and entities observe events using **filters**:

- **By type** — observe all events of a given type.
- **By source** — observe events fired by a specific entity or system.
- **By tag** — observe events fired by entities with matching tags.
- **By payload predicate** — observe only events whose payload data matches a condition.

### Event Timing

Events fired during a system's execution are not delivered immediately. They are **queued** and delivered at the end of the current system phase. This prevents cascading re-entry bugs and ensures deterministic event ordering.

However, Z++ provides an **immediate mode** for events that must be processed within the same frame — with the explicit understanding that this bypasses determinism guarantees. The developer must opt into immediate mode deliberately, signaling that they understand the tradeoffs.

### The Cascade Model

Why "Cascade"? Because events in Z++ can **trigger other events**. A "PlayerDied" event might cause a "GameOver" event, which causes a "SaveHighScore" event. Z++ tracks these chains as **cascades** and provides debugging tools to visualize the full cascade path — solving the classic "event spaghetti" problem.

---

## 7. State Machines as First-Class Citizens

### Concept

A State Machine in Z++ is a **language-level construct** for modeling the discrete behavioral states of any game element. Characters, enemies, doors, UI panels, game modes — anything with distinct modes of operation uses a Z++ State Machine.

### Philosophy

State machines are one of the most common patterns in game development, yet traditional languages provide no native support. Developers implement them with enums and switch statements, or abstract state classes with transition managers, or external FSM libraries. All of these approaches add friction.

Z++ treats state machines as **fundamental**. Declaring a state machine should feel as natural as declaring a variable. Defining states should feel like writing a character's behavior script. Transitioning between states should feel like narrating a story.

### State Machine Structure

A Z++ State Machine consists of:

- **States** — named behavioral modes, each with its own entry logic, exit logic, and per-tick logic.
- **Transitions** — named connections between states, each with a **guard condition** (when can this transition fire?) and an optional **transition action** (what happens during the transition?).
- **The current state** — which state the machine is currently in.
- **History** — an optional stack of previous states for undo/backtrack behavior.

### State Lifecycle

Each state has three lifecycle hooks:

1. **On Enter** — executed once when the machine transitions **into** this state. Used for initialization, animation triggers, sound effects.
2. **On Tick** — executed every frame while the machine **remains** in this state. Used for continuous behavior.
3. **On Exit** — executed once when the machine transitions **out of** this state. Used for cleanup, state reset.

### Transition Guards

Transitions are not unconditional jumps. Each transition has a **guard** — a condition that must be true for the transition to fire. Guards can reference:

- Component data on the entity that owns the state machine.
- World-level state (game time, score, global flags).
- Event receipt (a transition fires when a specific event is observed).
- Timer expiration (a transition fires after the machine has been in the current state for N seconds).

### Hierarchical State Machines

Z++ supports **nested state machines** — a state can contain a sub-state machine. This enables hierarchical behavior modeling:

- A character's top-level states might be "Alive" and "Dead."
- The "Alive" state contains a sub-machine with states like "Idle", "Running", "Jumping", "Attacking."
- The "Attacking" state contains a further sub-machine with "WindUp", "Strike", "Recover."

Hierarchical state machines are the standard pattern for complex character AI and animation state management in AAA games. Z++ makes them a **native construct**.

---

## 8. The Float Zone Memory Model

### Concept

The Float Zone is Z++'s novel approach to memory management for real-time games. It replaces both manual memory management (C/C++) and garbage collection (C#/Java) with a **game-loop-aware arena allocation system** that eliminates frame-time spikes while requiring zero developer intervention.

### Philosophy

Memory management is the silent killer of game performance. Manual memory management creates bugs — dangling pointers, double frees, use-after-free. Garbage collection creates unpredictable pauses — the dreaded GC spike that drops your frame rate from 60fps to 15fps for 200 milliseconds.

Z++ observes that game memory has a unique property: **it follows the rhythm of the game loop**. Entities are spawned and despawned. Components are added and removed. Systems allocate temporary data structures that exist for one frame. This rhythm is **predictable** — and a memory model designed around it can avoid both manual management and GC pauses.

### How Float Zone Works

The Float Zone is a set of **memory arenas** managed by the Z++ runtime:

1. **Entity Arena** — Stores entity identity data and component lookups. Allocated in large blocks, entities are slotted into pre-allocated positions. When an entity is despawned, its slot is returned to a **freelist** — never directly freed.

2. **Component Arena** — Each component type gets its own contiguous memory arena. This ensures that Systems iterating over components of a given type access memory **linearly**, maximizing CPU cache performance. Components are packed tightly; despawned entity components leave **holes** that are compacted during a designated **drift phase** between frames.

3. **Frame Arena** — A temporary arena that is **reset entirely at the end of each frame**. Systems use the Frame Arena for per-frame calculations, temporary collections, and intermediate results. Because the entire arena is reset at once (a single pointer reset), there is zero per-allocation cost and zero fragmentation.

4. **Persistent Arena** — For data that must survive across frames but is not tied to entities. Saved game state, accumulated statistics, loaded asset metadata. This arena uses a traditional allocator but is isolated from the frame-sensitive arenas.

### Drift Phase

Between frames, the Float Zone performs a **Drift Phase** — a brief, bounded compaction step that:

- Reclaims slots in the Entity Arena freelist.
- Compacts holes in Component Arenas, maintaining linear memory layout.
- Resets the Frame Arena pointer to zero.
- Updates any entity/component references invalidated by compaction (using a **redirect table** that maps old positions to new positions transparently).

The Drift Phase has a **time budget** configurable by the developer. If compaction would exceed this budget, it is deferred to the next frame. This guarantees that the Drift Phase **never causes a frame spike** — it does only as much work as the frame budget allows.

### Entity Destruction Mid-Frame

When an entity is despawned during a frame, it is **not immediately removed**. Instead:

1. The entity is **marked for removal** — a single flag flip.
2. Systems executing in the current frame continue to see and process the entity normally.
3. At the end of the frame, during the Drift Phase, the entity's components are moved to a **ghost pool** — a temporary holding area.
4. At the start of the next frame, the ghost pool is cleared, and the entity's memory is truly reclaimed.

This two-phase destruction guarantees that **no system ever encounters a partly-destroyed entity**, eliminating an entire class of ECS bugs.

### Developer Visibility

The Float Zone is **invisible** during normal development. Developers spawn entities, attach components, and let systems run — they never think about arenas, compaction, or freelists.

However, Z++ provides a **Float Zone Inspector** in Debug Dimension mode (see Section 10) that visualizes:

- Arena usage and fragmentation.
- Entity count and component memory density.
- Frame Arena high-water marks.
- Drift Phase time consumption per frame.

This gives performance-conscious developers **full insight** without imposing cognitive overhead on everyone.

---

## 9. Live Injection & Hot Reload

### Concept

Z++ treats the running game as a **live environment** that can be modified without stopping. Systems can be redefined. Components can be restructured. Entity behaviors can be rewritten — all while the game continues running.

### Philosophy

The traditional develop-compile-run-test cycle is one of the heaviest gravitational forces acting on game developers. A 30-second compile time means a 30-second interruption to creative flow. Multiply by hundreds of iterations per day, and you lose **hours** to waiting.

Z++ abolishes this. The language runtime supports **live injection** — the ability to modify game logic, data definitions, and system behavior while the game is running. This is not merely hot-reloading assets (textures, sounds) — it is **hot-reloading logic**.

### What Can Be Live-Injected

Z++ categorizes runtime modifiability into three tiers:

**Tier 1 — Always Live** (no restrictions):
- Component field values (tweaking numbers, colors, positions)
- System logic (redefining what a system does each tick)
- Event observers (adding or removing event listeners)
- State machine states and transitions
- Physics properties (gravity, friction, restitution)

**Tier 2 — Live With Caution** (requires confirmation):
- Component structure changes (adding/removing fields from a component type)
- Entity archetype changes (modifying the template affects future spawns, not existing entities)
- System scheduling changes (reordering system execution)
- World properties (simulation rate, time scale)

**Tier 3 — Restart Required** (structural changes):
- World topology changes (adding/removing entire worlds)
- Render pipeline configuration
- Platform target changes
- Memory arena sizing

### The Injection Protocol

When a developer modifies a Z++ source file while the game is running:

1. The **File Watcher** detects the change.
2. The **Incremental Compiler** recompiles only the affected construct (system, component, entity archetype).
3. The **Injection Bridge** packages the compiled change as an **injection payload**.
4. At the next safe point (between system phases), the runtime **swaps** the old construct for the new one.
5. A **confirmation pulse** is sent to the developer's IDE, indicating successful injection.

If the injection would cause a type mismatch (e.g., a component field was removed that a running system depends on), the runtime **rejects the injection** and logs a clear error — the game continues running with the old code.

### Live Console

Z++ provides a **Live Console** — a REPL-like interface that connects to the running game. From the console, a developer can:

- Query entity states ("show me all entities tagged 'enemy' with Health below 50")
- Modify component values in real-time ("set player's speed to 200")
- Fire events manually ("fire PlayerDied event")
- Spawn/despawn entities
- Enable/disable systems
- Trigger state machine transitions

The Live Console is the developer's direct line to the living world.

---

## 10. The Debug Dimension

### Concept

The Debug Dimension is Z++'s native debugging philosophy. It is not a breakpoint-based debugger — it is a **parallel view of the game world** designed for real-time inspection, visualization, and diagnosis.

### Philosophy

Traditional debuggers are built for sequential programs. You set a breakpoint. The program stops. You inspect variables. You step forward. This model is **hostile** to real-time games, where stopping execution means stopping physics, animation, AI, networking, and rendering — destroying the very behavior you're trying to observe.

Z++ provides the **Debug Dimension** — a diagnostic layer that exists **alongside** the game, not instead of it. The game keeps running. The developer watches.

### What the Debug Dimension Shows

When activated, the Debug Dimension provides:

- **Entity Overlay** — Every entity in the world is visualized with its name, tags, and component summary. Invisible entities (triggers, spawn points, event emitters) become visible.
- **Physics Wireframe** — All colliders, force fields, gravity zones, and joints are drawn as wireframe overlays on the game view.
- **System Timeline** — A real-time visualization of system execution order, duration, and dependencies. The developer can see which systems are bottlenecks.
- **Event Stream** — A live feed of all events being fired, with source, payload, and cascade chains visible.
- **State Machine Inspector** — For any selected entity, a visual representation of its state machine(s), showing current state, available transitions, and transition history.
- **Float Zone Dashboard** — Memory arena usage, entity counts, component density, and Drift Phase performance.
- **Frame Budget Bar** — A per-frame breakdown showing how much of the frame budget is consumed by each system phase.

### Temporal Inspection

The Debug Dimension supports **temporal inspection** — the ability to look **backward** in time:

- **Frame History** — The last N frames of world state are buffered, allowing the developer to scrub backward and see exactly what happened.
- **Event Replay** — Event cascades can be replayed step by step to understand causal chains.
- **State Rewind** — Entity state can be rewound to previous values to identify when and why a bug occurred.

This is Z++'s equivalent of a breakpoint: instead of stopping time, you **navigate** time.

### Dimensional Tagging

Developers can attach **debug tags** to any construct — entities, systems, events, components — that are only visible in the Debug Dimension. These tags serve as **annotations for future debugging** and are stripped entirely from release builds.

Debug tags can also trigger **debug actions**: logging messages, highlighting entities, pausing the Debug Dimension's timeline, or capturing a snapshot of world state.

---

## 11. The Antigravity Declaration — Breaking the Rules

### Concept

The **Antigravity Declaration** is Z++'s signature construct — an optional block that, when activated, inverts the fundamental rules of the Z++ world. It is equal parts design philosophy statement, debugging tool, and creative gameplay mechanic.

### What It Does

When an Antigravity Declaration is placed within a World Block and activated:

1. **Physics Inversion** — All physics constants are inverted. Gravity reverses. Friction becomes acceleration. Restitution exceeds 1.0, causing objects to gain energy on each bounce. Colliders become repulsors.

2. **Event Reversal** — The Event Cascade processes events in **reverse priority order**. Low-priority events fire first. This stress-tests event handling robustness and creates surreal gameplay moments.

3. **Memory Drift Mode** — The Float Zone enters "drift mode": entity lifetime is temporarily decoupled from the normal spawn/despawn cycle. Despawned entities linger. Newly spawned entities enter in a "ghost" state. This tests memory model resilience.

4. **Time Dilation** — The game loop's time scale fluctuates sinusoidally, creating a dreamlike temporal effect. Systems experience variable delta-time, stress-testing frame-rate independence.

### Why It Exists

The Antigravity Declaration is **not a gimmick**. It serves three purposes:

1. **Design Confidence** — A language that can invert its own rules has **deep understanding** of those rules. The Antigravity Declaration demonstrates that Z++ physics, events, and memory are not hardcoded behaviors but **parameterized systems** that the developer controls fully.

2. **Robustness Testing** — Activating antigravity is a one-line stress test. If a game survives antigravity mode without crashing, its systems are well-designed, its event handling is priority-agnostic, and its memory model is resilient.

3. **Creative Gameplay** — Some games **want** inverted physics, reversed events, or temporal distortion as a mechanic. The Antigravity Declaration makes these mechanics **trivial to implement** — they're built into the language.

### The Signature Moment

Every Z++ developer, at some point in their first project, will activate antigravity and watch their carefully crafted world turn upside down. This is the Z++ Signature Moment — the instant they realize they're not just writing code in another language. They're in a universe where the rules are theirs to define, bend, and break.

That moment is why Z++ exists.

---

## Appendix A — Type System Overview

Z++ uses a **hybrid type system** designed for game development ergonomics:

- **Numeric Types** — `int`, `float`, `fixed` (fixed-point for deterministic simulation). Numeric literals default to `float` in physics contexts and `int` in logical contexts.
- **Vector Types** — `vec2`, `vec3`, `vec4` are built-in types with full operator support. Not library types — language types.
- **Color Type** — `color` is a built-in type supporting RGB, RGBA, HSL, and hex representation.
- **Angle Type** — `angle` is a built-in type that normalizes automatically and supports degree/radian interop transparently.
- **Range Type** — `range` represents a numeric interval: useful for random generation, clamping, and interpolation.
- **Entity Reference** — A safe reference to another entity, automatically invalidated when the referenced entity is despawned (no dangling references).
- **Optional** — Any type can be optional, representing "this value may or may not exist." This replaces null with an explicit, type-safe construct.

---

## Appendix B — Concurrency Model

Z++ does **not** expose threads, mutexes, or async/await to the developer. Instead:

- Systems are **automatically parallelized** by the runtime based on component access analysis.
- The developer can add **ordering constraints** between systems when needed.
- Background tasks (asset loading, save/load, network) run on **worker fibers** managed by the runtime, communicating with the main game loop through events.
- The developer never writes concurrent code. The runtime is concurrent; the developer is sequential.

---

## Appendix C — Platform Targets

Z++ compiles to a platform-agnostic intermediate representation that is then compiled to native code for each target. Supported targets include:

- Desktop (Windows, macOS, Linux)
- Mobile (iOS, Android)
- Console (via platform-specific backend modules)
- Web (via WebAssembly compilation)
- XR (VR and AR headsets)

A Z++ game is written once. Target selection is a **deployment decision**, not a development decision.

---

*End of Z++ Language Specification v0.1*
*Document authored under the Antigravity Principle — may these words float ever upward.*
