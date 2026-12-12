# Code Overview

> This document provides an overview of the core classes and how they interact.

## Application

- `Main.cpp` holds the entry point for the game. It parses command-line arguments, initializes the libraries, creates the game window and starts the `Application`.
- The `Application` runs the game loop, receives window events, and passes input to the current `State` (e.g. `LobbyState`, `GameState`).

## Game

- The `GameState` is active while in-game. It holds the world, camera and player info, and processes `GameCommand`s each tick.
- `World` exposes tiles, passability and entities.
- `SpatialIndex` holds the entities, using spatial partitioning for efficient proximity-based access.
- `PlayerState` holds a player's race and resources.
- `PlayerContext` holds context relating to the local player (e.g. the current selection).
- `GameRenderer` renders the game.
- A `GameCommand` is a single instruction that can be applied deterministically.

### Entities

- An `Entity` represents an object in the game world. Subclasses include `Building`, `Decoration`, `Effect`, `Palisade`, `Projectile` and `Unit`.
- Entities are created by `EntityFactory`.
- Additional functionality is provided by `EntityComponent`s.
