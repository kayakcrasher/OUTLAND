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
| ArrivalUI.cpp | Character screen of a new game |
| Campaign.cpp | Story and state serialization |
| Chapters.cpp | Chapter progression |
| Phone.cpp | Telephone events |
| Life.cpp | Life ledger: pillars, stages, career milestones, payday |
| ModeSession | General session lifecycle |
| Renderer | Runtime integration |
| CampaignState | Persistent narrative state |

## Narrative Stages

The campaign serializer recognizes
the following story stages:

- Arrival
- Waking
- Free

A new game opens on the character
screen (ArrivalUI.cpp): a name and
a look.

The opening narrative follows the
player, shipwrecked and without
memory, on the quay at Fora Haveno,
where the towboat's skipper offers
a house and a pickup on loan.

Slots saved in the middle of the
earlier opening at Porto Luma
(PortTalk, ToTruck, Ride, HomeTalk)
restart at Arrival. Slots past it
continue in Free and keep Ron's house.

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
A player on no path finishes it on
honest work, homes and earnings.

## Campaign Persistence

CampaignState uses a text-based
key-value serialization format.

Persisted fields include:

- Narrative stage
- Player position and orientation
- Play time and save timestamp
- Location description
- Player name and appearance
- Lodging, Ron's room and the loaned pickup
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

## Life Ledger

Life.cpp reads the same Progress
snapshot as the chapters. It keeps
no statistics of its own.

It provides five life pillars, a life
stage, per-career milestones paid
once, and a daily payday at 07:00
island time.

Milestones and stages reached are
saved in the campaign's goal list
with a `life_` prefix. Chapter
restoration ignores those ids.

Slots saved before the ledger existed
catch up quietly: milestones already
met are recorded without payment.

See docs/life.md.

## Test Inventory

The repository contains dedicated
campaign unit tests:

- test_arrival.cpp (`outland_arrival_tests`)
- test_campaign.cpp
- test_chapters.cpp
- test_phone.cpp
- test_life.cpp (`outland_life_ledger_tests`)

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
