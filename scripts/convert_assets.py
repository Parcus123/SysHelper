#!/usr/bin/env python3
"""
convert_assets.py
Reads binary files and prints C-style unsigned char[] arrays to stdout.
Usage: python convert_assets.py [files...]
If no args: converts all .jpg and .wav files in the current directory.
"""
import sys, os, glob, re

def convert_file(filepath):
    with open(filepath, "rb") as f:
        data = f.read()
    base = os.path.splitext(os.path.basename(filepath))[0]
    safe = re.sub(r'[^a-zA-Z0-9_]', '_', base)
    size = len(data)
    lines = []
    for i in range(0, len(data), 16):
        chunk = data[i:i+16]
        hex_parts = [f"0x{b:02X}" for b in chunk]
        line = ", ".join(hex_parts)
        if i + 16 < len(data):
            line += ","
        lines.append(f"        {line}")
    output = f"const unsigned char {safe}_data[] = {{\n"
    output += "\n".join(lines) + "\n"
    output += f"}};\n"
    output += f"const unsigned int {safe}_size = {size};\n\n"
    return output

def main():
    files = sys.argv[1:] if sys.argv[1:] else glob.glob("*.jpg") + glob.glob("*.png") + glob.glob("*.wav") + glob.glob("*.mp3")
    if not files:
        print("No input files found.", file=sys.stderr)
        sys.exit(1)
    for f in files:
        if os.path.exists(f):
            print(convert_file(f), end="")
        else:
            print(f"Warning: {f} not found, skipping.", file=sys.stderr)

if __name__ == "__main__":
    main()
