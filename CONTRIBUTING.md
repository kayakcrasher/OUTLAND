# Contributing to OUTLAND

Thank you for your interest in OUTLAND
and the Republic of Verda.

OUTLAND welcomes contributors from
different backgrounds and skill levels.

You do not need to be a programmer
to help build this world.

## Getting Started

- Read the README.
- Explore the OUTLAND Wiki.
- Familiarise yourself with the project.
- Choose an area that interests you.
- Open an issue to discuss your contribution.

Wiki:
https://github.com/kayakcrasher/OUTLAND/wiki

## Areas of Contribution

### Programming

OUTLAND uses C++20, raylib 6.x and CMake.

Contributions may include:

- Bug fixes.
- Performance improvements.
- Gameplay systems.
- Civilian simulation.
- Economic simulation.
- Platform compatibility.
- Automated tests.

Preserve the separation between
gameplay, rendering and platform code.

See docs/architecture/PROJECT_STRUCTURE.md.

### Art and 3D Assets

Artists can contribute:

- Buildings and architectural details.
- Furniture and household objects.
- Vehicles and machinery.
- Clothing and character assets.
- Vegetation and environmental props.

Assets should complement OUTLAND's
low-poly visual identity.

Keep mobile performance in mind.

Use original assets or assets with
clearly documented redistribution rights.

GLB is preferred for new 3D runtime assets.

Discuss large asset submissions before
adding them to the repository.

### Worldbuilding

Verda is an established fictional nation
with its own history and institutions.

Contributions may include:

- Local businesses.
- Cultural traditions.
- Characters and dialogue.
- Rural settlements.
- Architecture.
- Sporting culture.
- Historical proposals.

Read the Wiki and Canon Register before
proposing changes to established lore.

New historical claims and significant
changes to national canon require
maintainer approval.

Gameplay abstractions should not
automatically become historical canon.

### Esperanto

Esperanto is Verda's national language.

Language contributors can help with:

- Signage.
- Dialogue.
- Place names.
- Public notices.
- Translations.
- Grammar and spelling corrections.

Preserve Esperanto diacritics:
ĉ, ĝ, ĥ, ĵ, ŝ and ŭ.

See docs/esperanto-signage.md.

### Map Building

The Creative Builder allows contributors
to shape the island directly.

Possible contributions include:

- Residential neighbourhoods.
- Rural properties.
- Commercial buildings.
- Roads and public spaces.
- Environmental improvements.

Discuss major map changes first to
avoid conflicting world edits.

See docs/creative-builder.md.

### Audio and Music

Original music, ambient sounds and
sound effects are welcome.

Document the origin and permissions
of every submitted audio asset.

Do not submit copyrighted recordings
without appropriate permission.

### Testing

Playtesters are important contributors.

Useful bug reports include:

- Device and operating system.
- Game version or commit.
- Steps to reproduce the problem.
- Expected behaviour.
- Actual behaviour.
- Screenshots or logs when available.

## Development Workflow

1. Discuss the proposed change.
2. Fork the repository.
3. Create a focused development branch.
4. Implement the change.
5. Run relevant tests.
6. Update affected documentation.
7. Submit a pull request.

Keep contributions focused and
explain what changed and why.

Avoid unrelated formatting changes
or unnecessary dependencies.

## Building and Testing

Follow the build instructions
in the README.

```sh
cmake -S . -B build/dev-raylib6 -DOUTLAND_DEV_TOOLS=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build/dev-raylib6 -j2
ctest --test-dir build/dev-raylib6 --output-on-failure
```

New gameplay systems should include
appropriate automated tests.

Do not report tests as passing
unless they have actually been run.

## Documentation

Documentation should distinguish:

- Implemented features.
- Partially implemented features.
- Planned features.
- Known limitations.

Technical claims should reference
the relevant implementation.

Keep the Wiki and repository
documentation consistent.

## AI-Assisted Contributions

OUTLAND openly embraces AI-assisted development.
Artificial intelligence has played a significant
role in the creation of this project.

AI is welcome as a tool for learning, programming,
research, creativity and problem-solving.

However, AI assistance does not excuse poor quality,
lack of effort or a lack of creative direction.

### Contributor Responsibilities

Contributors using AI are expected to:

- Understand the work they submit.
- Review and verify generated code.
- Investigate and resolve introduced bugs.
- Run relevant tests.
- Respect existing architecture and established lore.
- Exercise independent judgement and creativity.
- Verify asset provenance and redistribution rights.
- Take responsibility for their contributions.

### Unacceptable Contributions

The following are not permitted:

- Unreviewed AI-generated code or assets.
- Careless mass-generated content.
- Submitting known bugs without disclosure.
- Fabricated test results or technical claims.
- Repeatedly generating patches without investigating
  the underlying problem.
- Generic content that disregards Verda's identity.
- Using AI as an excuse to avoid accountability.

Contributors are not expected to know everything.
Learning, asking questions and making mistakes
are natural parts of development.

However, contributors must demonstrate a genuine
effort to understand and resolve problems.

Incomplete work may be discussed openly in issues
or draft pull requests, provided its limitations
are clearly disclosed.

### Our Philosophy

AI should amplify human creativity, not replace it.

We value thoughtful design, experimentation,
persistence, originality and verified results.

The standard of a contribution is determined by
its quality, not by whether AI was used to create it.

Maintainers may reject contributions that fail
to meet these standards.

## Licensing and Asset Rights

Only submit material that you have
the right to contribute.

OUTLAND's repository licensing policy
is still being established.

Discuss contribution terms with the
maintainer before submitting substantial
code, artwork or audio.

Public repository access does not
automatically grant redistribution rights.

## Community Expectations

Treat other contributors with respect.

Constructive criticism, questions
and alternative ideas are welcome.

Harassment, personal attacks and
discrimination are not acceptable.

## Recognition

Contributions of every size are valued.

Programmers, artists, translators,
writers and playtesters all help
bring Verda to life.

---

There is a whole country to build.

**Bonvenon al Verda.**
