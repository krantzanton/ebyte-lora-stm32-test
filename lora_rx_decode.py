#!/usr/bin/env python3

import argparse
import serial
import time
import cantools


def checksum_xor(data: bytes) -> int:
    check = 0
    for b in data:
        check ^= b
    return check


def decode_lora_packet(pkt: bytes):
    if len(pkt) < 4:
        return None

    can_id = pkt[0] | (pkt[1] << 8)
    dlc = pkt[2]

    if dlc > 8:
        return None

    expected_len = 2 + 1 + dlc + 1
    if len(pkt) != expected_len:
        return None

    data = pkt[3:3 + dlc]
    rx_checksum = pkt[-1]
    calc_checksum = checksum_xor(pkt[:-1])

    if rx_checksum != calc_checksum:
        return None

    return can_id, data


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--port", default="/dev/ttyUSB0")
    parser.add_argument("--baud", type=int, default=9600)
    parser.add_argument("--dbc", required=True)
    parser.add_argument("--known-id", type=lambda x: int(x, 0), default=None)
    args = parser.parse_args()

    db = cantools.database.load_file(args.dbc)
    ser = serial.Serial(args.port, args.baud, timeout=0.1)

    print(f"Listening on {args.port} at {args.baud} baud")
    print(f"Loaded DBC: {args.dbc}")

    buf = bytearray()

    while True:
        chunk = ser.read(256)
        if chunk:
            buf.extend(chunk)

        while len(buf) >= 4:
            can_id = buf[0] | (buf[1] << 8)
            dlc = buf[2]

            if dlc > 8:
                buf.pop(0)
                continue

            if args.known_id is not None and can_id != args.known_id:
                buf.pop(0)
                continue

            pkt_len = 2 + 1 + dlc + 1

            if len(buf) < pkt_len:
                break

            pkt = bytes(buf[:pkt_len])
            decoded_lora = decode_lora_packet(pkt)

            if decoded_lora is None:
                print(f"BAD packet: {pkt.hex(' ')}")
                buf.pop(0)
                continue

            del buf[:pkt_len]

            can_id, data = decoded_lora

            try:
                msg = db.get_message_by_frame_id(can_id)
                signals = db.decode_message(can_id, data)

                print(
                    f"{time.time():.3f} "
                    f"{msg.name} "
                    f"id=0x{can_id:X} "
                    f"{signals}"
                )

            except KeyError:
                print(
                    f"{time.time():.3f} "
                    f"UNKNOWN id=0x{can_id:X} "
                    f"data={data.hex(' ')}"
                )

            except Exception as e:
                print(
                    f"{time.time():.3f} "
                    f"DECODE_ERROR id=0x{can_id:X} "
                    f"data={data.hex(' ')} "
                    f"err={e}"
                )


if __name__ == "__main__":
    main()
