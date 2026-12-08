"""Generates the 24-slot SurgeUI palette from the colours used in
TrePan and Discord Memory (Source/LookAndFeel.h)."""
import json
from PIL import Image, ImageDraw, ImageFont

SLOTS = [
    # name              hex        role
    ("base00", "0d0c0b", "Наиболее тёмный: глубокие тени, металл-ло, подложка под визуализаторы"),
    ("base01", "111110", "Фон окна плагина (bg)"),
    ("base02", "1a1917", "Панель/секция (panel)"),
    ("base03", "242220", "Приподнятая панель, карточка About (panelHi)"),
    ("base04", "35322e", "Граница-хайрлайн, сетка (stroke)"),
    ("base05", "8d867a", "Второстепенный текст, подписи (textDim)"),
    ("base06", "b6afa2", "Светлый металл: блики, кромки (metalHi)"),
    ("base07", "d9d2c5", "Основной текст (text)"),
    ("base08", "9e4a3a", "Предупреждение/ошибка: киноварь приглушённая (warn)"),
    ("base09", "9a705c", "Медь: Doppler, полифония (copper)"),
    ("base0A", "b9a06a", "Латунь: Tremolo, основной акцент (brass)"),
    ("base0B", "8d9899", "Сталь: Auto-Pan (steel)"),
    ("base0C", "3f6f6a", "Бирюза: включено/OK (trem, приглушённый камень)"),
    ("base0D", "3f5f80", "Лазурит: информация, шкала Beat (pan)"),
    ("base0E", "9c7440", "Сердолик: активная позиция (pol)"),
    ("base0F", "8e3f34", "Киноварь глубокая: запись, опасность"),
    # --- служебные производные ---
    ("base10", "1e1e1c", "Состояние hover для поверхностей"),
    ("base11", "2b2a27", "Состояние pressed / утопленная поверхность"),
    ("base12", "625e57", "Граница усиленная (на hover/фокусе)"),
    ("base13", "827d74", "Граница светлая, делители внутри панели"),
    ("base14", "cab88f", "Латунь светлая: верхняя кромка, блик"),
    ("base15", "4f6b52", "Малахит: OK / включено"),
    ("base16", "1a1917", "Тёмный текст поверх светлого металла"),
    ("base17", "000000", "Тень (использовать только с альфой, не рисовать в спрайтах)"),
    # --- материалы винтажного медицинского прибора ---
    ("base18", "2b2925", "Эмаль корпуса: тёплая, слегка желтоватая, матовая"),
    ("base19", "d9cdb2", "Кость пожелтевшая: гравированные надписи, риски, шкалы"),
    ("base1A", "8a6a52", "Патина медная: потёртые кромки, латунные детали"),
    ("base1B", "6f7f6a", "Патина зелёная (вердигри): окислы на меди и латуни"),
    ("base1C", "201f1c", "Гравировка: тёмный штрих внутри металла"),
    ("base1D", "7a4f3a", "Оксид/ржавчина: редкие пятна на стали"),
    # --- поверхности: кафель, кожа, дерево, минералы ---
    ("base1E", "b8b3a4", "Старый кафель: светлый, с трещинами в кракелюре"),
    ("base1F", "cfc9b8", "Кафель подсвеченный: блик по глазури"),
    ("base20", "8f8778", "Кафель в тени: шов, скол глазури"),
    ("base21", "6d5643", "Выделанная кожа: тёмная, тёплая, матовая"),
    ("base22", "8a6f56", "Кожа на свету: прошва, потёртый край"),
    ("base23", "3a2b20", "Кожа в тени: строчка, глубина"),
    ("base24", "2e241b", "Тёмное дерево: ровная поверхность без текстуры"),
    ("base25", "40332a", "Дерево на свету: кромка, фаска"),
    ("base26", "1f1813", "Дерево в тени: стык, паз"),
    ("base27", "46534f", "Нефрит/малахит: камень включённого состояния"),
    ("base28", "4a4a5e", "Дымчатый аметист: камень информации"),
    ("base29", "6a4a3a", "Бронза: потемневшая, с зелёным крапом"),
]

def hexrgb(h): return tuple(int(h[i:i+2], 16) for i in (0, 2, 4))

# --- palette.json ---------------------------------------------------------
data = {"name": "SurgeUI", "version": 2,
        "based_on": "TrePan 1.3.5 / Discord Memory 1.0.0 LookAndFeel.h",
        "slots": [{"slot": s, "hex": "#" + h, "rgb": list(hexrgb(h)), "role": r}
                  for s, h, r in SLOTS]}
json.dump(data, open("palette.json", "w"), ensure_ascii=False, indent=2)

# --- BASE16.md ------------------------------------------------------------
with open("BASE16.md", "w") as f:
    f.write("# SurgeUI — палитра, 24 слота (нумерация base16)\n\n")
    f.write("Источник: реальные цвета из `LookAndFeel.h` TrePan и Discord Memory.\n\n")
    f.write("| слот | hex | назначение |\n|---|---|---|\n")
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

img.save("palette-sheet.png")
print("ok", W, H, len(SLOTS))
