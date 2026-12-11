"""Generates the 24-slot SurgeUI palette from the colours used in
TrePan and Discord Memory (Source/LookAndFeel.h)."""
import json
import os

from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))

SLOTS = [
    # name              hex        role
    ("base00", "0d0c0b", "Darkest: deep shadows, low metal, backing under the visualisers"),
    ("base01", "111110", "Plugin window background (bg)"),
    ("base02", "1a1917", "Panel/section (panel)"),
    ("base03", "242220", "Raised panel, About card (panelHi)"),
    ("base04", "35322e", "Hairline border, grid (stroke)"),
    ("base05", "8d867a", "Secondary text, captions (textDim)"),
    ("base06", "b6afa2", "Light metal: highlights, edges (metalHi)"),
    ("base07", "d9d2c5", "Primary text (text)"),
    ("base08", "9e4a3a", "Warning/error: muted vermilion (warn)"),
    ("base09", "9a705c", "Copper: Doppler, polyphony (copper)"),
    ("base0A", "b9a06a", "Brass: Tremolo, primary accent (brass)"),
    ("base0B", "8d9899", "Steel: Auto-Pan (steel)"),
    ("base0C", "3f6f6a", "Turquoise: on/OK (trem, muted stone)"),
    ("base0D", "3f5f80", "Lapis: information, Beat scale (pan)"),
    ("base0E", "9c7440", "Carnelian: active position (pol)"),
    ("base0F", "8e3f34", "Deep vermilion: recording, danger"),
    # --- utility derivatives ---
    ("base10", "1e1e1c", "Hover state for surfaces"),
    ("base11", "2b2a27", "Pressed state / sunken surface"),
    ("base12", "625e57", "Strengthened border (on hover/focus)"),
    ("base13", "827d74", "Light border, dividers inside a panel"),
    ("base14", "cab88f", "Light brass: top edge, highlight"),
    ("base15", "4f6b52", "Malachite: OK / on"),
    ("base16", "1a1917", "Dark text over light metal"),
    ("base17", "000000", "Shadow (use with alpha only, never painted into sprites)"),
    # --- vintage medical instrument materials ---
    ("base18", "2b2925", "Case enamel: warm, slightly yellowish, matte"),
    ("base19", "d9cdb2", "Yellowed bone: engraved lettering, tick marks, scales"),
    ("base1A", "8a6a52", "Copper patina: worn edges, brass parts"),
    ("base1B", "6f7f6a", "Green patina (verdigris): oxides on copper and brass"),
    ("base1C", "201f1c", "Engraving: dark stroke inside metal"),
    ("base1D", "7a4f3a", "Oxide/rust: rare spots on steel"),
    # --- surfaces: tile, leather, wood, minerals ---
    ("base1E", "b8b3a4", "Old tile: light, with craquelure cracks"),
    ("base1F", "cfc9b8", "Lit tile: highlight along the glaze"),
    ("base20", "8f8778", "Tile in shadow: seam, chipped glaze"),
    ("base21", "6d5643", "Finished leather: dark, warm, matte"),
    ("base22", "8a6f56", "Leather in light: stitching, worn edge"),
    ("base23", "3a2b20", "Leather in shadow: seam line, depth"),
    ("base24", "2e241b", "Dark wood: even surface without grain"),
    ("base25", "40332a", "Wood in light: edge, bevel"),
    ("base26", "1f1813", "Wood in shadow: joint, groove"),
    ("base27", "46534f", "Jade/malachite: stone of the on state"),
    ("base28", "4a4a5e", "Smoky amethyst: stone of information"),
    ("base29", "6a4a3a", "Bronze: darkened, with green speckles"),
]

def hexrgb(h): return tuple(int(h[i:i+2], 16) for i in (0, 2, 4))

# --- palette.json ---------------------------------------------------------
data = {"name": "SurgeUI", "version": 2,
        "based_on": "TrePan 1.3.5 / Discord Memory 1.0.0 LookAndFeel.h",
        "slots": [{"slot": s, "hex": "#" + h, "rgb": list(hexrgb(h)), "role": r}
                  for s, h, r in SLOTS]}
json.dump(data, open(os.path.join(HERE, "palette.json"), "w"),
          ensure_ascii=False, indent=2)

# --- BASE16.md ------------------------------------------------------------
with open(os.path.join(HERE, "BASE16.md"), "w") as f:
    f.write(f"# SurgeUI palette, {len(SLOTS)} slots (base16 naming)\n\n")
    f.write("Source: the real colours from `LookAndFeel.h` in TrePan and Discord Memory.\n\n")
    f.write("| slot | hex | role |\n|---|---|---|\n")
    for s, h, r in SLOTS:
        f.write(f"| `{s}` | `#{h}` | {r} |\n")

# --- palette-sheet.png ----------------------------------------------------
COLS, CELL_W, CELL_H = 4, 300, 118
rows = (len(SLOTS) + COLS - 1) // COLS
W, H = COLS * CELL_W, rows * CELL_H + 96
img = Image.new("RGB", (W, H), (13, 12, 11))
d = ImageDraw.Draw(img)
try:
    font = ImageFont.truetype("/usr/share/fonts/dejavu/DejaVuSans.ttf", 15)
    small = ImageFont.truetype("/usr/share/fonts/dejavu/DejaVuSans.ttf", 12)
    big = ImageFont.truetype("/usr/share/fonts/dejavu/DejaVuSans-Bold.ttf", 26)
except OSError:
    font = small = big = ImageFont.load_default()

d.text((16, 20), "SurgeUI palette", font=big, fill=(217, 210, 197))
d.text((16, 58), "%d slots: base16 naming + vintage medical materials" % len(SLOTS),
       font=small, fill=(141, 134, 122))

for i, (s, h, r) in enumerate(SLOTS):
    x = (i % COLS) * CELL_W + 12
    y = (i // COLS) * CELL_H + 86
    rgb = hexrgb(h)
    d.rounded_rectangle([x, y, x + 78, y + 78], radius=6, fill=rgb,
                        outline=(53, 50, 46), width=1)
    lum = 0.299*rgb[0] + 0.587*rgb[1] + 0.114*rgb[2]
    d.text((x + 90, y + 6), s, font=font, fill=(217, 210, 197))
    d.text((x + 90, y + 26), "#" + h, font=small, fill=(141, 134, 122))
    words, line, yy = r.split(), "", y + 46
    for w in words:
        t = (line + " " + w).strip()
        if d.textlength(t, font=small) > CELL_W - 108:
            d.text((x + 90, yy), line, font=small, fill=(182, 175, 162)); yy += 15; line = w
        else:
            line = t
    d.text((x + 90, yy), line, font=small, fill=(182, 175, 162))

img.save(os.path.join(HERE, "palette-sheet.png"))
print("ok", W, H, len(SLOTS))
