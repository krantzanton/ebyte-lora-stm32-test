#!/usr/bin/env python3

import argparse
import serial
import time


def checksum_xor(data: bytes) -> int:
    check = 0
    for b in data:
        check ^= b
    return check


def decode_packet(pkt: bytes):
    """
    Packet format:
      byte 0: CAN ID low
      byte 1: CAN ID high
      byte 2: DLC
      byte 3..(3+dlc-1): data
      last byte: checksum over all previous bytes
    """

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
    received_checksum = pkt[-1]
    calculated_checksum = checksum_xor(pkt[:-1])

    return {
        "id": can_id,
        "dlc": dlc,
        "data": data,
        "checksum_ok": received_checksum == calculated_checksum,
        "rx_checksum": received_checksum,
        "calc_checksum": calculated_checksum,
    }


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--port", default="/dev/ttyUSB0")
    parser.add_argument("--baud", type=int, default=9600)
    parser.add_argument("--known-id", type=lambda x: int(x, 0), default=None)
    args = parser.parse_args()

    ser = serial.Serial(args.port, args.baud, timeout=0.1)

    print(f"Listening on {args.port} at {args.baud} baud")

    buf = bytearray()

    while True:
        chunk = ser.read(256)

        if chunk:
            buf.extend(chunk)

        # Try to parse from the buffer.
        # Since we do not have a sync byte, use a sliding-window resync approach.
        while len(buf) >= 4:
            can_id = buf[0] | (buf[1] << 8)
            dlc = buf[2]

            if dlc > 8:
                # Not a plausible packet start. Drop one byte and resync.
                buf.pop(0)
                continue

            if args.known_id is not None and can_id != args.known_id:
                # Not the ID we expect. Drop one byte and resync.
                buf.pop(0)
                continue

            pkt_len = 2 + 1 + dlc + 1

            if len(buf) < pkt_len:
                # Need more bytes.
                break

            pkt = bytes(buf[:pkt_len])
            decoded = decode_packet(pkt)

            if decoded is None:
                buf.pop(0)
                continue

            if not decoded["checksum_ok"]:
                # Bad checksum. Drop one byte and try to resync.
                print(
                    f"BAD checksum raw={pkt.hex(' ')} "
                    f"rx=0x{decoded['rx_checksum']:02X} "
                    f"calc=0x{decoded['calc_checksum']:02X}"
                )
                buf.pop(0)
                continue

            # Valid packet. Remove it from buffer.
            del buf[:pkt_len]

            data_hex = decoded["data"].hex(" ")

            print(
                f"{time.time():.3f} "
                f"id=0x{decoded['id']:03X} "
                f"dlc={decoded['dlc']} "
                f"data={data_hex}"
            )


if __name__ == "__main__":
    main()
