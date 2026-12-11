# SurgeUI — working rules

## Idea cards

The `ideas/` directory holds the user's and the assistant's private notes and
is listed in `.gitignore`.

**Before any UI work (header, panels, plates, themes, layout editor, demo),
read `ideas/_index.md`.** This is a rule, not a preference: conversation turns
get compacted, cards do not. That is exactly why ideas were lost before.

Order of work:
1. `ideas/_index.md` — a table: id, idea, state, area.
2. Read the cards that belong to the task (by `area` and `state`).
3. If the idea is implemented and the user approved it — `state: done`, append
   `## Result` (commit, files) and move it to `ideas/archive/`.
4. Update `_index.md` after any state change.

**For every "where do the ideas stand" question the index is rebuilt from the
files**, never retold from memory: cards may have changed since the last read,
and a stale index already hid two ideas once (0014, 0015).

## Creating new cards

The assistant creates a card **rarely and only for a substantial thought**: a
change of approach, a constraint, a discovered discrepancy, an idea that would
otherwise be lost. Not for trivia such as "rename a variable".

Numbering is the next free id in the index. The format follows the existing
cards: a YAML header (`id`, `title`, `state`, `opened`, `from`, `area`) and the
sections `## Idea`, `## Assessment`, `## Attempts`, `## Open questions`,
`## Result`.

`from: user` marks the user's thought, `from: assistant` marks mine. The
distinction matters: the user must see which idea is theirs and which is my
retelling.

## Plugin identity (mandatory for every plugin built on SurgeUI)

A regulation agreed with the user (ideas 0016, 0017). It is applied in every
plugin, not only in the demo:

1. **Header.** On the left, before the name, the plugin's logo. One source:
   `themes/<theme>/icons/logo` (png/svg); if the file is missing, `Logo::draw`
   paints a procedural mark. Sized by the height of the title row, aspect
   preserved, a fixed gap to the text. The title block loses the logo's width so
   it never runs into the presets.
2. **About.** The same logo at the top, the name below it in the theme's large
   size (`font("title", 30)`), then the usual lines: description, version,
   framework, author, link, plugin-specific extra lines.
3. One and the same mark in the header and in About: no second image is drawn.

## Build and verification

- CMake: `/home/omega9/.local/bin/cmake`, not the system `/usr/bin/cmake`.
- Demo: `./build/SurgeUIDemo_artefacts/Release/SurgeUIDemo`.
- Do **not** take screenshots or run `hyprctl` against the user's live session:
  last time that brought Hyprland down. Verify with logs and reasoning.
