# NPC and Character Simulation

OUTLAND separates character rendering,
animation, behavior, navigation and
population simulation.

## Character Architecture

CharacterRegistry maintains character
definitions.

CharacterRenderer provides the visual
representation of characters.

AnimationController manages animation
actions, timing and gait progression.

SkeletalGait provides procedural
skeletal animation.

NpcSystem manages physical NPC actors.

NpcBehavior manages behavioral states.

## Behavioral States

The NPC state model includes:

- Idle
- Wander
- Alert
- Chase
- Attack
- Flee
- Dead

NPC behavior is configurable through
category-specific tuning.

## Animation

Animation actions include idle, walking,
running, attack and death.

Character animation uses compatible
model animation clips and procedural
skeletal poses where appropriate.

Ground speed contributes to gait
cadence and stride.

Shared model poses are managed to
prevent unwanted pose carryover.

## Pedestrian Navigation

NavGrid provides a lazily evaluated
2.5D navigation grid.

The default cell size is 0.5 metres.

Navigation considers walkable terrain,
building floors, stairs and other
standable surfaces.

Navigation cells are evaluated when
needed and cached.

PathFollower provides shared route
following and on-demand replanning.

Searches can return partial paths
when a complete route is unavailable.

Navigation caches must be cleared
when relevant world geometry changes.

## Actor Ownership

NpcSystem manages physical character
instances.

Civilian population schedules belong
to the life simulation subsystem.

Battle Royale bot logic belongs to
the game AI subsystem.

Physical character representation
and decision-making therefore have
distinct responsibilities.

## Source References

- [Character Systems](https://github.com/kayakcrasher/OUTLAND/tree/main/src/characters)
- [NPC System](https://github.com/kayakcrasher/OUTLAND/blob/main/include/outland/characters/NpcSystem.hpp)
- [Navigation Grid](https://github.com/kayakcrasher/OUTLAND/blob/main/include/outland/world/navigation/NavGrid.hpp)
