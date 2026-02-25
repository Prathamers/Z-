# Z++ Standard Library Concept Map

### *"Every Module a Developer Could Dream Of — Organized by What Games Actually Need"*

---

## Overview

The Z++ Standard Library is organized not by computational concept (data structures, I/O, networking) but by **game development domain**. When a developer needs to solve a game problem, they reach for a module named after the problem, not after the computer science abstraction behind it.

The library is divided into **Domains** — top-level organizational units representing major areas of game development. Each Domain contains **Modules** — focused libraries providing specific functionality. Each Module contains **Constructs** — the actual types, systems, and utilities a developer uses.

---

## 🌐 Domain 1: WORLD

*Everything about defining, managing, and transitioning between game worlds.*

### Module: `world.core`
- World declaration and lifecycle management
- World properties (simulation rate, time scale, render dimensions)
- World transitions (fade, cut, crossfade between worlds/scenes)
- World serialization (save/load entire world states)
- World queries (enumerate all entities, filter by tag/component)

### Module: `world.time`
- Game clock (total elapsed time, frame delta time, fixed delta time)
- Time scaling (slow motion, fast forward, pause)
- Timers (one-shot and repeating, frame-accurate)
- Temporal interpolation utilities (lerp, slerp with time awareness)
- Frame counter and performance timing

### Module: `world.space`
- Coordinate systems (2D cartesian, 3D cartesian, polar, spherical)
- Spatial partitioning (quadtree, octree, spatial hashing — transparent to developer)
- Distance and intersection queries
- Ray casting and shape casting
- Spatial bounds (AABB, OBB, bounding sphere)

---

## 🧬 Domain 2: ENTITY

*Everything about creating, querying, and managing entities.*

### Module: `entity.core`
- Entity spawning and despawning
- Archetype definition and instantiation
- Entity tagging and tag queries
- Entity referencing (safe references with auto-invalidation)
- Entity grouping (named groups for batch operations)

### Module: `entity.hierarchy`
- Parent-child entity relationships
- Transform inheritance (child entities move with parent)
- Hierarchy traversal (walk up to root, iterate children)
- Hierarchy events (on attach, on detach, on reparent)

### Module: `entity.pool`
- Entity pooling for high-frequency spawn/despawn scenarios (bullets, particles, effects)
- Pool sizing and pre-warming
- Pool statistics for performance monitoring

---

## 🧩 Domain 3: COMPONENT

*Everything about declaring and managing components.*

### Module: `component.core`
- Component declaration syntax
- Component embedding (composition of components)
- Component defaults and validation
- Component change detection (mark components as changed for system filtering)

### Module: `component.transform`
- Position (vec2/vec3)
- Rotation (angle/quaternion)
- Scale (uniform/non-uniform)
- Transform matrix computation
- Local vs. world space conversions

### Module: `component.physics`
- Rigidbody (dynamic, kinematic, static)
- Collider shapes (circle, box, capsule, polygon, mesh)
- Surface materials (friction, restitution, density)
- Joints (spring, hinge, fixed, rope, slider)
- Force application (impulse, continuous force, torque)

### Module: `component.render`
- Sprite (2D image rendering with animation frame support)
- Mesh (3D geometry rendering)
- Material (shader + properties)
- Render layer assignment and ordering
- Visibility toggling
- Color tinting and opacity

### Module: `component.audio`
- Sound emitter (positional audio source)
- Sound listener (camera/player ear position)
- Audio clip reference
- Volume, pitch, and spatial falloff

### Module: `component.ai`
- Navigation agent (pathfinding-ready entity)
- Behavior tree node attachment
- Perception (sight cone, hearing radius, awareness)
- Blackboard (per-entity AI memory)

---

## ⚙️ Domain 4: SYSTEM

*Everything about declaring, scheduling, and managing systems.*

### Module: `system.core`
- System declaration and component query patterns
- System phase assignment (pre-tick, tick, post-tick, pre-render, render)
- System priority and ordering constraints
- System enable/disable at runtime
- System performance profiling hooks

### Module: `system.query`
- Component queries (required, optional, excluded)
- Change detection queries (changed-since-last-tick)
- Tag-based entity filtering
- Multi-query systems (systems that need multiple different entity sets)
- Query caching for repeated patterns

### Module: `system.scheduler`
- Automatic parallel scheduling based on component access analysis
- Dependency graph visualization
- Manual ordering overrides
- Fixed-timestep vs. variable-timestep system groups

---

## 🌀 Domain 5: PHYSICS

*Everything about physics simulation, beyond the component-level definitions.*

### Module: `physics.gravity`
- World default gravity
- Gravity Zones (directional, radial, zero-G, custom function)
- Gravity zone overlap blending
- Gravity zone transitions (smooth entry/exit)
- The antigravity declaration

### Module: `physics.collision`
- Collision layer definitions and pair rules
- Collision events (on enter, on stay, on exit)
- Collision response configuration (bounce, slide, stop, trigger-only)
- Continuous collision detection (fast-moving object tunneling prevention)
- Contact point data (position, normal, penetration depth)

### Module: `physics.simulation`
- Simulation timestep configuration
- Velocity and position integration methods
- Constraint solver iterations
- Sleep/wake thresholds for inactive bodies
- Deterministic simulation mode (fixed-point math, ordered execution)

### Module: `physics.raycasting`
- Single ray cast
- Shape cast (ray with thickness)
- Multi-hit ray cast (penetrating rays)
- Ray cast filtering by collision layer
- Ray cast debug visualization

---

## 📡 Domain 6: EVENT

*Everything about the Event Cascade system.*

### Module: `event.core`
- Event declaration (name, payload, priority, scope)
- Event firing (world-wide, targeted, immediate)
- Event observation (by type, source, tag, predicate)
- Event cascade tracking and debugging

### Module: `event.standard`
- Built-in game events: collision enter/exit, entity spawned/despawned, world enter/exit, input received, timer expired, state changed
- Standard UI events: button pressed, slider changed, focus gained/lost
- Standard lifecycle events: world start, world pause, world resume, world end

### Module: `event.network`
- Networked event replication
- Event authority (server-authoritative, client-predicted)
- Event compression and batching
- Latency compensation for event timing

---

## 🔄 Domain 7: STATE

*Everything about state machines.*

### Module: `state.machine`
- State machine declaration
- State definition with on-enter, on-tick, on-exit lifecycle
- Transition declaration with guard conditions
- Hierarchical (nested) state machines
- Parallel state machines (multiple independent state machines per entity)

### Module: `state.animation`
- Animation state machine integration
- Animation blending between states
- Animation events (trigger events at specific animation frames)
- Animation layering (upper body, lower body, face)

### Module: `state.game`
- Game-level state machine (menu, loading, playing, paused, game-over)
- State persistence across world transitions
- State serialization for save/load

---

## 🎮 Domain 8: INPUT

*Everything about player input.*

### Module: `input.core`
- Input action mapping (abstract actions, not raw keys)
- Action binding (keyboard, gamepad, mouse, touch)
- Input state queries (pressed, held, released, axis value)
- Input buffering (frame-perfect input with configurable buffer window)
- Dead zone configuration for analog inputs

### Module: `input.gesture`
- Touch gesture recognition (tap, swipe, pinch, rotate)
- Gesture customization (distance thresholds, timing windows)
- Multi-touch tracking

### Module: `input.replay`
- Input recording and playback
- Deterministic replay for testing and debugging
- Input sequence macro definition

---

## 🖼️ Domain 9: RENDER

*Everything about visual presentation.*

### Module: `render.camera`
- Camera entity setup (orthographic, perspective)
- Camera following (smooth follow, dead zone follow, track-ahead)
- Camera shake (trauma-based, parametric)
- Camera zones (regions that trigger camera behavior changes)
- Split-screen and picture-in-picture

### Module: `render.particle`
- Particle emitter declaration
- Emission shapes (point, circle, cone, box, mesh surface)
- Particle properties over lifetime (size, color, velocity, rotation)
- Particle collision with world geometry
- GPU-accelerated particle systems

### Module: `render.ui`
- Game UI layout system (anchored, flex, grid)
- UI components (label, button, slider, progress bar, list, panel)
- UI animation (transitions, tweens, staggered reveals)
- UI styling (themes, color palettes, fonts)
- UI event handling (click, hover, drag, scroll)

### Module: `render.vfx`
- Screen-space effects (bloom, vignette, color grading, motion blur)
- Entity-space effects (outlines, glows, distortion fields)
- Transition effects (fade, wipe, dissolve, pixelate)
- Light and shadow (2D lights, 3D lights, shadow casting)

### Module: `render.text`
- Text rendering (bitmap fonts, signed distance field fonts)
- Rich text (inline colors, sizes, icons, links)
- Localization-aware text (string tables, pluralization, RTL support)
- Typewriter effect (progressive text reveal with per-character timing)

---

## 🔊 Domain 10: AUDIO

*Everything about sound and music.*

### Module: `audio.core`
- Sound playback (play, stop, pause, resume, fade)
- 3D positional audio (distance falloff, Doppler effect, occlusion)
- Audio bus/mixer system (master, music, SFX, voice, ambient)
- Audio priorities (what plays when too many sounds overlap)

### Module: `audio.music`
- Music track management (play, crossfade, layer)
- Dynamic music (adaptive layers that respond to game state)
- Beat synchronization (game events synced to music beats)
- Music intensity system (calm, action, boss — with smooth transitions)

### Module: `audio.ambient`
- Ambient sound zones (regions with associated ambient audio)
- Environmental audio (reverb zones, muffling zones)
- Random ambient events (bird calls, wind gusts, distant thunder)

---

## 🌍 Domain 11: PROCEDURAL

*Everything about procedural generation.*

### Module: `procedural.noise`
- Perlin noise, simplex noise, Worley noise
- Fractal noise (octaves, lacunarity, persistence)
- 1D, 2D, 3D noise generation
- Noise-based terrain, texture, and pattern generation

### Module: `procedural.dungeon`
- Room-and-corridor generation algorithms
- BSP tree dungeon layout
- Wave Function Collapse for tile-based generation
- Dungeon connectivity validation
- Lock-and-key puzzle generation

### Module: `procedural.loot`
- Weighted random selection
- Rarity tiers and drop tables
- Seeded random generation (reproducible runs)
- Pity system / pseudo-random distribution (guaranteed drops after N failures)

### Module: `procedural.name`
- Name generation from phonetic rules
- Markov chain text generation
- Culture-themed name packs
- Unique name guarantee within a world

---

## 🌐 Domain 12: NETWORK

*Everything about multiplayer and networked games.*

### Module: `network.core`
- Client-server architecture support
- Peer-to-peer architecture support
- Connection management (connect, disconnect, reconnect)
- Serialization and deserialization of game state

### Module: `network.sync`
- Entity replication (server-to-client entity mirroring)
- Component sync rules (which components replicate, at what frequency)
- State interpolation and extrapolation
- Lag compensation (rollback, server reconciliation)
- Client-side prediction

### Module: `network.lobby`
- Lobby creation and discovery
- Matchmaking (skill-based, region-based, custom criteria)
- Session management
- Player identity and authentication hooks

---

## 🛠️ Domain 13: DEBUG

*Everything about the Debug Dimension.*

### Module: `debug.dimension`
- Debug Dimension activation and deactivation
- Entity overlay visualization
- Physics wireframe rendering
- Event stream display
- Float Zone dashboard

### Module: `debug.inspect`
- Entity inspector (select and view all components)
- Component value editing in real-time
- State machine visualizer
- System execution timeline

### Module: `debug.temporal`
- Frame history recording and scrubbing
- State rewind and replay
- Event cascade replay
- Performance timeline with bottleneck highlighting

### Module: `debug.log`
- Categorized logging (info, warn, error, game, physics, network)
- Log filtering by category, entity, system
- On-screen log overlay
- Log persistence to file

---

## 📦 Domain 14: ASSET

*Everything about loading and managing game assets.*

### Module: `asset.loader`
- Asynchronous asset loading (never blocks the main thread)
- Asset dependency resolution
- Loading progress tracking and callbacks
- Asset hot-reloading during development

### Module: `asset.bundle`
- Asset bundling for distribution
- Bundle compression
- Streaming bundle loading (load assets on demand)
- Platform-specific asset variants

### Module: `asset.cache`
- Asset memory management
- LRU cache with configurable capacity
- Asset reference counting
- Manual cache eviction controls

---

## 💾 Domain 15: PERSIST

*Everything about saving and loading game state.*

### Module: `persist.save`
- World state serialization
- Selective entity saving (save only tagged entities)
- Save versioning and migration
- Multiple save slot management
- Auto-save with configurable triggers

### Module: `persist.settings`
- Player preferences (display, audio, controls)
- Platform-appropriate storage location
- Settings validation and defaults
- Settings change events

---

## 🧮 Domain 16: MATH

*Foundational math utilities, game-tuned.*

### Module: `math.core`
- Vector operations (vec2, vec3, vec4)
- Matrix operations (mat3, mat4)
- Quaternion operations
- Fixed-point arithmetic for deterministic simulation

### Module: `math.interpolation`
- Linear interpolation (lerp)
- Spherical interpolation (slerp)
- Cubic interpolation (Hermite, Catmull-Rom)
- Easing functions (full suite: ease-in, ease-out, ease-in-out for quad, cubic, quart, quint, sine, expo, circ, elastic, back, bounce)
- Bezier curves and paths

### Module: `math.random`
- Seeded RNG for reproducible runs
- Weighted random selection
- Gaussian random distribution
- Random point in shape (circle, sphere, rectangle, triangle)
- Shuffle algorithms

### Module: `math.geometry`
- Shape intersection tests
- Point-in-polygon testing
- Convex hull computation
- Voronoi diagram generation
- Delaunay triangulation

---

*End of Z++ Standard Library Concept Map*
*Sixteen domains. Hundreds of modules. Zero unnecessary abstractions.*
*Every module named after a game problem, not a computer science concept.*
