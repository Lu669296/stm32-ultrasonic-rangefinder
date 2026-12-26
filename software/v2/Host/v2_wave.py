"""Receive and inspect the Ultrasonic V2 serial waveform frame."""
from __future__ import annotations

import argparse
import csv
from dataclasses import dataclass
import json
import math
from pathlib import Path
import struct
import sys
import time
from typing import BinaryIO
import zlib

MAGIC = b"U2WF"
VERSION = 1
HEADER = struct.Struct("<4sBBBBIIihHHHBBH")
CRC = struct.Struct("<I")
MAX_SAMPLES = 4096
BAUD = 115_200
COMMANDS = {"wave": b"W", "inject": b"I"}


@dataclass(frozen=True)
class WaveFrame:
    mode: int
    range_status: int
    sequence: int
    sample_rate_hz: int
    first_sample_ns: int
    temperature_centi: int
    raw_capture_us: int
    tof_us: int
    temperature_valid: bool
    samples: tuple[int, ...]
    packet: bytes

    def time_us(self, index: int) -> float:
        return self.first_sample_ns / 1000 + index * 1_000_000 / self.sample_rate_hz


def _unpack_header(header: bytes) -> tuple:
    fields = HEADER.unpack(header)
    magic, version, length, mode, _, _, rate, _, _, _, _, count, valid, reserved, payload = fields
    if magic != MAGIC:
        raise ValueError("Wave frame magic mismatch")
    if version != VERSION or length != HEADER.size:
        raise ValueError(f"Unsupported wave frame version {version} or header size {length}")
    if count > MAX_SAMPLES:
        raise ValueError(f"Invalid sample count {count}")
    if payload != 2 * count:
        raise ValueError("Wave frame payload size does not match its sample count")
    if mode not in (0, 1, 2) or valid not in (0, 1) or reserved != 0 or rate == 0:
        raise ValueError("Invalid wave frame metadata")
    return fields


def decode_frame(packet: bytes) -> WaveFrame:
    """Validate and decode one complete frame from a byte string."""
    if len(packet) < HEADER.size + CRC.size:
        raise ValueError("Wave frame length is shorter than its header and CRC")
    (_, _, _, mode, status, sequence, rate, offset, temperature,
     raw_capture, tof, count, temp_valid, _, payload) = _unpack_header(packet[:HEADER.size])
    if len(packet) != HEADER.size + payload + CRC.size:
        raise ValueError("Wave frame length does not match its header")
    expected_crc = CRC.unpack_from(packet, HEADER.size + payload)[0]
    if zlib.crc32(packet[:-CRC.size]) != expected_crc:
        raise ValueError("Wave frame CRC mismatch")
    samples = struct.unpack_from(f"<{count}H", packet, HEADER.size)
    if any(value > 4095 for value in samples):
        raise ValueError("Wave frame contains a sample outside the 12-bit ADC range")
    return WaveFrame(mode, status, sequence, rate, offset, temperature,
                     raw_capture, tof, bool(temp_valid), samples, packet)


def _read_exact(stream: BinaryIO, size: int, deadline: float) -> bytes:
    data = bytearray()
    while len(data) < size:
        if time.monotonic() >= deadline:
            raise TimeoutError("Timed out before a complete wave frame arrived")
        chunk = stream.read(size - len(data))
        if chunk:
            data.extend(chunk)
        else:
            time.sleep(0.001)
    return bytes(data)


def read_frame(stream: BinaryIO, timeout_s: float = 3.0) -> WaveFrame:
    """Skip leading bytes before magic and receive one frame from a bounded reader."""
    if not math.isfinite(timeout_s) or timeout_s <= 0:
        raise ValueError("Receive timeout must be positive and finite")
    deadline = time.monotonic() + timeout_s
    prefix = _read_exact(stream, len(MAGIC), deadline)
    while prefix != MAGIC:
        prefix = prefix[1:] + _read_exact(stream, 1, deadline)
    header = prefix + _read_exact(stream, HEADER.size - len(prefix), deadline)
    payload = _unpack_header(header)[-1]
    return decode_frame(header + _read_exact(stream, payload + CRC.size, deadline))


def write_csv(frame: WaveFrame, path: Path) -> None:
    with path.open("w", encoding="utf-8", newline="") as file:
        writer = csv.writer(file)
        writer.writerow(["index", "time_us", "adc_code"])
        for index, code in enumerate(frame.samples):
            writer.writerow([index, f"{frame.time_us(index):.6f}", code])


def write_svg(frame: WaveFrame, path: Path) -> None:
    left, top, width, height = 74, 46, 880, 328
    first = frame.time_us(0)
    last = frame.time_us(len(frame.samples) - 1) if len(frame.samples) >= 2 else first
    elements = [
        '<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 1000 446"'
        ' font-family="sans-serif" font-size="13" fill="#17223b">',
        '<rect width="1000" height="446" fill="white"/>',
        f'<text x="74" y="25" font-size="18">ADC waveform, frame {frame.sequence}</text>',
        f'<rect x="{left}" y="{top}" width="{width}" height="{height}" fill="#f6f8fb" stroke="#8d9bb2"/>',
    ]

    def x_for(value: float) -> float:
        return left + width * (value - first) / (last - first) if last > first else left + width / 2

    def y_for(code: int) -> float:
        return top + height * (4095 - code) / 4095

    for code in (0, 1024, 2048, 3072, 4095):
        y = y_for(code)
        elements.append(f'<path d="M{left} {y:.2f} h{width}" stroke="#d8dfea"/>')
        elements.append(f'<text x="{left - 10}" y="{y + 4:.2f}" text-anchor="end">{code}</text>')

    if len(frame.samples) >= 2 and first < 0 < last:
        x = x_for(0)
        elements.append(f'<path d="M{x:.2f} {top} v{height}" stroke="#bb3e45" stroke-dasharray="5 4"/>')

    if frame.samples:
        labels = (first, (first + last) / 2, last) if last > first else (first,)
        for value in labels:
            elements.append(f'<text x="{x_for(value):.2f}" y="397" text-anchor="middle">{value:g}</text>')
        points = " ".join(f"{x_for(frame.time_us(i)):.2f},{y_for(code):.2f}"
                          for i, code in enumerate(frame.samples))
        if len(frame.samples) == 1:
            elements.append(f'<circle cx="{x_for(first):.2f}" cy="{y_for(frame.samples[0]):.2f}"'
                            ' r="3" fill="#155fb1"/>')
        else:
            elements.append(f'<polyline points="{points}" fill="none" stroke="#155fb1" stroke-width="1.4"/>')
    else:
        elements.append('<text x="510" y="224" text-anchor="middle">No ADC samples in this frame</text>')

    elements.extend([
        '<text x="514" y="428" text-anchor="middle">ADC trigger time relative to PA8 first rise (us)</text>',
        '<text x="20" y="210" text-anchor="middle" transform="rotate(-90 20 210)">12-bit ADC code</text>',
        '</svg>',
    ])
    path.write_text("\n".join(elements), encoding="utf-8")


def capture(port: str, mode: str, timeout_s: float) -> WaveFrame:
    if not math.isfinite(timeout_s) or timeout_s <= 0:
        raise ValueError("Receive timeout must be positive and finite")
    try:
        import serial
    except ImportError as error:
        raise RuntimeError("Serial capture needs pyserial. Offline decode uses only Python.") from error
    with serial.Serial(port, BAUD, timeout=0.05, write_timeout=1) as link:
        link.reset_input_buffer()
        link.write(COMMANDS[mode])
        frame = read_frame(link, timeout_s)
    if frame.mode != {"wave": 0, "inject": 2}[mode]:
        raise ValueError(f"Received mode {frame.mode} for a {mode} request")
    return frame


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    subparsers = parser.add_subparsers(dest="command", required=True)
    offline = subparsers.add_parser("decode", help="validate a saved binary frame")
    offline.add_argument("input", type=Path)
    live = subparsers.add_parser("capture", help="request one frame from a 3.3 V USB UART")
    live.add_argument("--port", required=True)
    live.add_argument("--mode", choices=COMMANDS, default="wave")
    live.add_argument("--timeout", type=float, default=3.0)
    live.add_argument("--raw", type=Path, help="save the validated binary frame for later decoding")
    for command in (offline, live):
        command.add_argument("--csv", type=Path)
        command.add_argument("--svg", type=Path)
    args = parser.parse_args(argv)

    try:
        if args.command == "capture":
            frame = capture(args.port, args.mode, args.timeout)
            if args.raw is not None:
                args.raw.write_bytes(frame.packet)
        else:
            frame = decode_frame(args.input.read_bytes())
        if args.csv is not None:
            write_csv(frame, args.csv)
        if args.svg is not None:
            write_svg(frame, args.svg)
    except (OSError, RuntimeError, ValueError) as error:
        print(f"wave: {error}", file=sys.stderr)
        return 1

    summary = {
        "sequence": frame.sequence,
        "mode": frame.mode,
        "range_status": frame.range_status,
        "sample_rate_hz": frame.sample_rate_hz,
        "first_sample_ns": frame.first_sample_ns,
        "temperature_centi": frame.temperature_centi,
        "temperature_valid": frame.temperature_valid,
        "raw_capture_us": frame.raw_capture_us,
        "tof_us": frame.tof_us,
        "sample_count": len(frame.samples),
        "adc_min": min(frame.samples, default=None),
        "adc_max": max(frame.samples, default=None),
    }
    print(json.dumps(summary, indent=2))
    return 0


if __name__ == "__main__":
    sys.exit(main())
