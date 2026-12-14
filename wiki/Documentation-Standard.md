# OUTLAND Documentation Standard

The OUTLAND source repository is the
authoritative source of technical truth.

https://github.com/kayakcrasher/OUTLAND

## Audit Requirements

Before documenting a system:

1. Identify the source commit.
2. Inspect implementation files.
3. Inspect relevant interfaces.
4. Trace runtime integration.
5. Review associated tests.
6. Identify dependencies and limitations.
7. Include direct source references.

Never assume functionality from a
filename or function declaration alone.

## Implementation Status

Use the following classifications:

- Implemented: supported by source.
- Verified: behavior confirmed by tests.
- Partial: incomplete implementation.
- Planned: proposed future functionality.
- Unverified: insufficient evidence.

Do not claim tests passed unless
test results are available.

## Worldbuilding

Established Verdan canon must be
preserved.

Distinguish fictional national history
from implemented gameplay systems.

New lore requires explicit approval.

## AI-Assisted Development

AI collaborators should consult this
Wiki and the current source repository
before proposing architectural changes.

The Wiki provides orientation.
The current source code takes priority
when documentation becomes outdated.

Reuse existing systems wherever possible.

Avoid duplicate implementations.

Document architectural changes alongside
their implementation.

## Development Philosophy

Build incrementally.
Test continuously.
Preserve working systems.
Commit verified checkpoints.
Document what actually exists.

