"""Use the existing home font at the display's native resolution."""
from art import font, out, Image, ImageDraw
face = font(18, False)
with (out / "glyphs.h").open("w") as f:
    print("static const unsigned char alpha[127][624]={", file=f)
    widths = []
    for n in range(32, 127):
        glyph = Image.new("L", (24, 26))
        pen = ImageDraw.Draw(glyph)
        pen.text((0, 13), chr(n), fill=255, font=face, anchor="lm")
        widths.append(round(face.getlength(chr(n))))
        print(f"[{n}]={{" + ",".join(map(str, glyph.tobytes())) + "},", file=f)
    print("};\nstatic const unsigned char advance[127]={[32]=" +
          ",".join(map(str, widths)) + "};", file=f)
