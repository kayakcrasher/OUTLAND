# Campaign Architecture

## Source Audit

Repository: kayakcrasher/OUTLAND

Audited commit:
64ecd988d513a0a0f218ff3f84b9e65b4e14df9f

Status: implementation inspected.
Runtime integration inspected.
Campaign unit tests located but not
executed or individually audited.

## Overview

Campaign uses the internal Explore
game mode.

Narrative progression is separate
from general session management.

## Components

| Component | Responsibility |
| --- | --- |
| Campaign.cpp | Story and state serialization |
| Chapters.cpp | Chapter progression |
| Phone.cpp | Telephone events |
| ModeSession | General session lifecycle |
| Renderer | Runtime integration |
| CampaignState | Persistent narrative state |

## Narrative Stages

The campaign serializer recognizes
the following story stages:

- Arrival
- PortTalk
- ToTruck
- Ride
- HomeTalk
- Free

The opening narrative follows the
player returning to Verda and meeting
Uncle Ron at Porto Luma.

The introductory story leads into
open-ended island gameplay.

## Chapter Progression

| Chapter | Title | Reward |
| --- | --- | --- |
| 1 | Bonvenon hejmen | 1500 kr |
| 2 | La vivo | 5000 kr |
| 3 | Nomo sur Verda | 15000 kr |
| 4 | La fino de la vojo | 50000 kr |

Chapter goals consume progress data
from existing gameplay systems.

Completed goals are retained through
persistent goal identifiers.

A chapter completes when all of its
required goals have been satisfied.

The chapter update returns completion
information, reward amounts and
associated narrative dialogue.

The final chapter varies according
to the player's selected career path.

## Campaign Persistence

CampaignState uses a text-based
key-value serialization format.

Persisted fields include:

- Narrative stage
- Player position and orientation
- Play time and save timestamp
- Location description
- Story reaction flags
- Telephone topics
- Race statistics
- Street event progress
- Completed goal identifiers

The parser validates recognized stages
and finite position coordinates.

Campaign state is distinct from other
persistent gameplay subsystem data.

## Runtime Integration

Renderer.cpp integrates the campaign
with the interactive game loop.

Inspected integration points include:

- Campaign state serialization
- Campaign state parsing
- Story initialization
- Story updates
- Chapter progress restoration
- Chapter progression updates
- Telephone event updates

## Test Inventory

The repository contains dedicated
campaign unit tests:

- test_campaign.cpp
- test_chapters.cpp
- test_phone.cpp

Their presence does not establish
that the current build passes them.

## Development Guidelines

Preserve existing story identifiers.

Reuse existing gameplay progress
rather than duplicating statistics.

Maintain compatibility with saved
campaign state when extending it.

Keep narrative progression separate
from general session lifecycle.

## Source References

- [Campaign.cpp](https://github.com/kayakcrasher/OUTLAND/blob/64ecd988d513a0a0f218ff3f84b9e65b4e14df9f/src/game/campaign/Campaign.cpp)
- [Chapters.cpp](https://github.com/kayakcrasher/OUTLAND/blob/64ecd988d513a0a0f218ff3f84b9e65b4e14df9f/src/game/campaign/Chapters.cpp)
- [Renderer.cpp](https://github.com/kayakcrasher/OUTLAND/blob/64ecd988d513a0a0f218ff3f84b9e65b4e14df9f/src/engine/render/Renderer.cpp)
- [Campaign Tests](https://github.com/kayakcrasher/OUTLAND/tree/64ecd988d513a0a0f218ff3f84b9e65b4e14df9f/tests/unit/campaign)
- [Campaign Guide](https://github.com/kayakcrasher/OUTLAND/blob/64ecd988d513a0a0f218ff3f84b9e65b4e14df9f/docs/campaign.md)
- [[Game Modes|Game-Modes]]
