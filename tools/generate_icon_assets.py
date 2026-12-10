from pathlib import Path

from PIL import Image, ImageDraw, ImageFont


ROOT = Path(__file__).resolve().parents[1]
WEATHER_DIR = ROOT / "assets" / "icons" / "weather-raster"
WIFI_FONT = ROOT / "assets" / "icons" / "wifi" / "DejaVuSansMono-wifi-ramp.ttf"
INFO_IMAGE = ROOT / "assets" / "icons" / "info.png"
NOTIFICATION_IMAGE = ROOT / "assets" / "icons" / "notification-2645897.png"
OUTPUT = ROOT / "IconAssets.h"

ICON_SIZE = 48
BG = (8, 8, 8)


def rgb565(red: int, green: int, blue: int) -> int:
    return ((red & 0xF8) << 8) | ((green & 0xFC) << 3) | (blue >> 3)


def format_values(values, per_line=16):
    lines = []
    for offset in range(0, len(values), per_line):
        row = values[offset : offset + per_line]
        lines.append("  " + ", ".join(str(value) for value in row) + ",")
    return "\n".join(lines)


def pack_mask(values, width):
    packed = []
    for row_start in range(0, len(values), width):
        row = values[row_start : row_start + width]
        for offset in range(0, width, 8):
            byte = 0
            for bit in range(8):
                if offset + bit < width and row[offset + bit]:
                    byte |= 0x80 >> bit
            packed.append(byte)
    return packed


def render_weather(name):
    image = Image.open(WEATHER_DIR / f"weather-{name}.png").convert("RGBA")
    bitmap = []
    mask = []
    for red, green, blue, alpha in image.getdata():
        if alpha < 8:
            bitmap.append(rgb565(*BG))
            mask.append(False)
            continue
        blend = alpha / 255.0
        red = round(red * blend + BG[0] * (1.0 - blend))
        green = round(green * blend + BG[1] * (1.0 - blend))
        blue = round(blue * blend + BG[2] * (1.0 - blend))
        bitmap.append(rgb565(red, green, blue))
        mask.append(True)
    return bitmap, pack_mask(mask, ICON_SIZE)


def render_info():
    image = Image.open(INFO_IMAGE).convert("L").resize((32, 32), Image.Resampling.LANCZOS)
    return list(255 - value for value in image.getdata())


def render_notification():
    image = Image.open(NOTIFICATION_IMAGE).convert("RGBA").resize((32, 32), Image.Resampling.LANCZOS)
    mask = []
    for red, green, blue, alpha in image.getdata():
        luminance = round(red * 0.2126 + green * 0.7152 + blue * 0.0722)
        mask.append(round(alpha * (255 - luminance) / 255))
    return mask


def render_wifi():
    image_font = ImageFont.truetype(WIFI_FONT, 32)
    masks = []
    for codepoint in range(0xE0D5, 0xE0DB):
        image = Image.new("L", (32, 32), 0)
        draw = ImageDraw.Draw(image)
        glyph = chr(codepoint)
        left, top, right, bottom = draw.textbbox((0, 0), glyph, font=image_font)
        x = (32 - (right - left)) // 2 - left
        y = (32 - (bottom - top)) // 2 - top
        draw.text((x, y), glyph, font=image_font, fill=255)
        masks.extend(image.getdata())
    return masks


def write_array(name, values, c_type, per_line=16, progmem=True):
    suffix = " PROGMEM" if progmem else ""
    return f"const {c_type} {name}[]{suffix} = {{\n{format_values(values, per_line)}\n}};\n"


weather_names = [
    "sunny",
    "partly_cloudy",
    "cloudy",
    "drizzle",
    "heavy_rain",
    "heavy_snow",
    "strong_thunderstorms",
    "windy",
]

parts = [
    "#ifndef RELOGIO_ICON_ASSETS_H",
    "#define RELOGIO_ICON_ASSETS_H",
    "",
    "#include <Arduino.h>",
    "",
    "const uint8_t WEATHER_ICON_SIZE = 48;",
    "const uint8_t WEATHER_ICON_MASK_BYTES = 48 * 48 / 8;",
    "",
]

for name in weather_names:
    bitmap, mask = render_weather(name)
    parts.append(write_array(f"weather_{name}", bitmap, "uint16_t", 12))
    parts.append(write_array(f"weather_{name}_mask", mask, "uint8_t", 24))

parts.append(write_array("info_icon_alpha", render_info(), "uint8_t", 16))
parts.append(write_array("notification_icon_alpha", render_notification(), "uint8_t", 16))
parts.append(write_array("wifi_ramp_alpha", render_wifi(), "uint8_t", 16))
parts.append("#endif")
parts.append("")
OUTPUT.write_text("\n".join(parts), encoding="utf-8", newline="\n")
print(f"generated {OUTPUT} ({OUTPUT.stat().st_size} bytes)")
