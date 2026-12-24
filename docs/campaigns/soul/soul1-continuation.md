# SOUL I continuation

Working notes for whoever picks the campaign up. Branch
`claude/project-thread-3t2bsm`. The [report](soul1.md) has the design.

## Decided

- A character is a **package**: a folder, or the same folder as a ZIP file with
  the ending `.soul`. `soul.json` names it and carries the format's version.
  Definitions are JSON, pictures PNG with a palette, sounds WAV.
- **Byward** reads and checks packages and runs move programs. It knows no
  game. **Absolute Zero** has the extractor for Mortal Kombat Trilogy, the
  builder that turns a package into the game's own tables and pictures, and the
  steps a move can take in this game.
- A move program is compiled when its package is loaded. Its whole state is a
  few words in the stack frame of the guest process that runs it, so it goes away with
  the process, works for any number of fighters and stays part of the machine's memory.
- A program never waits inside a host call. It names the game function to call
  next, and a small loop that is the same for every character calls it. This works on host
  stacks and in the interpreter alone.
- The compiled moves of Entropy I are the behavioral reference: same input tape, same
  positions, health, ice, sounds and pictures.

## State

Design settled, nothing in the build yet.
