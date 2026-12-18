#!/usr/bin/env python3
"""Generate a standards-compliant QR code as a standalone SVG file.
Uses the vendored pure-Python qrcode package; no pip install or Pillow needed.
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, os.pardir, "third_party"))

import qrcode
from qrcode.image.svg import SvgPathFillImage


def main():
    if len(sys.argv) not in (3, 4):
        print("Usage: generate_qr.py <payload|@textfile> <output.svg> [--quiet]", file=sys.stderr)
        return 2
    payload, output = sys.argv[1], sys.argv[2]
    if payload.startswith("@"):
        # "@path" means: read the text from this UTF-8 file (safe for any characters)
        with open(payload[1:], "r", encoding="utf-8") as handle:
            payload = handle.read()
    quiet = len(sys.argv) == 4 and sys.argv[3] == "--quiet"
    os.makedirs(os.path.dirname(os.path.abspath(output)), exist_ok=True)
    qr = qrcode.QRCode(
        version=None,
        error_correction=qrcode.constants.ERROR_CORRECT_M,
        box_size=10,
        border=4,
    )
    qr.add_data(payload)
    qr.make(fit=True)
    image = qr.make_image(image_factory=SvgPathFillImage)
    image.save(output)
    if not quiet:
        print("\nScan this QR code with your phone:\n")
        matrix = qr.get_matrix()
        if len(matrix) % 2:
            matrix.append([False] * len(matrix[0]))
        # Two matrix rows per console line (half-block characters) keeps the
        # code small enough for a normal console window.
        for top, bottom in zip(matrix[0::2], matrix[1::2]):
            print("".join("\u2588" if t and b else "\u2580" if t else "\u2584" if b else " "
                          for t, b in zip(top, bottom)))
        print("\nQR image saved to: " + os.path.abspath(output))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
