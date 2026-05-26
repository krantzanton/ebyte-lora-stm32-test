#!/usr/bin/env python3

import argparse
import sys
import time
from typing import Optional

import serial
import cantools


def checksum_xor(data: bytes) -> int:
    check = 0
    for b in data:
        check ^= b
    return check


def escape_measurement(value: str) -> str:
    return str(value).replace("\\", "\\\\").replace(" ", r"\ ").replace(",", r"\,")


def escape_tag(value: str) -> str:
    return (
        str(value)
        .replace("\\", "\\\\")
        .replace(" ", r"\ ")
        .replace(",", r"\,")
        .replace("=", r"\=")
    )


def escape_field_key(value: str) -> str:
    return (
        str(value)
        .replace("\\", "\\\\")
        .replace(" ", r"\ ")
        .replace(",", r"\,")
        .replace("=", r"\=")
    )


def influx_field_value(value) -> Optional[str]:
    if value is None:
        return None

    if isinstance(value, bool):
        return "true" if value else "false"

    if isinstance(value, int):
        return f"{value}i"

    if isinstance(value, float):
        return repr(value)

    # cantools may decode choices/enums as strings if decode_choices=True
    escaped = str(value).replace("\\", "\\\\").replace('"', r"\"")
    return f'"{escaped}"'


def signals_to_influx_line(
    message_name: str,
    can_id: int,
    signals: dict,
    timestamp_ns: int,
    measurement: str = "can_message",
) -> Optional[str]:
    fields = []

    for signal_name, value in signals.items():
        field_value = influx_field_value(value)
        if field_value is None:
            continue

        fields.append(f"{escape_field_key(signal_name)}={field_value}")

    if not fields:
        return None

    tags = (
        f"message={escape_tag(message_name)},"
        f"can_id=0x{can_id:X}"
    )

    return (
        f"{escape_measurement(measurement)},"
        f"{tags} "
        f"{','.join(fields)} "
        f"{timestamp_ns}"
    )


def decode_lora_packet(pkt: bytes):
    """
    Current packet format:

      byte 0: CAN ID low
      byte 1: CAN ID high
      byte 2: DLC
      byte 3..(3+dlc-1): data
      last byte: XOR checksum over all previous bytes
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
    rx_checksum = pkt[-1]
    calc_checksum = checksum_xor(pkt[:-1])

    if rx_checksum != calc_checksum:
        return None

    return can_id, data


def open_influx_writer(args):
    if not args.influx_url:
        return None, None

    try:
        from influxdb_client import InfluxDBClient, Point, WritePrecision
        from influxdb_client.client.write_api import SYNCHRONOUS
    except ImportError:
        print(
            "influxdb-client is not installed. Run: python3 -m pip install influxdb-client",
            file=sys.stderr,
        )
        sys.exit(1)

    if not args.influx_token or not args.influx_org or not args.influx_bucket:
        print(
            "When using --influx-url you must also provide "
            "--influx-token, --influx-org and --influx-bucket",
            file=sys.stderr,
        )
        sys.exit(1)

    client = InfluxDBClient(
        url=args.influx_url,
        token=args.influx_token,
        org=args.influx_org,
    )

    write_api = client.write_api(write_options=SYNCHRONOUS)

    return client, write_api


def main():
    parser = argparse.ArgumentParser(
        description="Receive LoRa CAN-like packets, decode with DBC, and output InfluxDB line protocol."
    )

    parser.add_argument("--port", default="/dev/ttyUSB0")
    parser.add_argument("--baud", type=int, default=9600)
    parser.add_argument("--dbc", required=True)

    parser.add_argument(
        "--known-id",
        type=lambda x: int(x, 0),
        default=None,
        help="Optional CAN ID filter/resync hint, e.g. 0x123",
    )

    parser.add_argument(
        "--measurement",
        default="can_message",
        help="InfluxDB measurement name",
    )

    parser.add_argument(
        "--decode-choices",
        action="store_true",
        help="Decode DBC choice values as strings instead of raw numbers",
    )

    parser.add_argument(
        "--print-raw",
        action="store_true",
        help="Also print raw packet bytes",
    )

    parser.add_argument(
        "--print-bad",
        action="store_true",
        help="Print packets that fail checksum/decode",
    )

    # Optional direct InfluxDB write
    parser.add_argument("--influx-url", default=None, help="Example: http://localhost:8086")
    parser.add_argument("--influx-token", default=None)
    parser.add_argument("--influx-org", default=None)
    parser.add_argument("--influx-bucket", default=None)

    args = parser.parse_args()

    db = cantools.database.load_file(args.dbc)

    ser = serial.Serial(args.port, args.baud, timeout=0.1)

    influx_client, write_api = open_influx_writer(args)

    print(f"Listening on {args.port} at {args.baud} baud", file=sys.stderr)
    print(f"Loaded DBC: {args.dbc}", file=sys.stderr)

    if write_api:
        print(
            f"Writing to InfluxDB: url={args.influx_url}, "
            f"org={args.influx_org}, bucket={args.influx_bucket}",
            file=sys.stderr,
        )
    else:
        print("Printing InfluxDB line protocol to stdout", file=sys.stderr)

    buf = bytearray()

    try:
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
                    if args.print_bad:
                        print(f"BAD_PACKET raw={pkt.hex(' ')}", file=sys.stderr)

                    # Drop one byte and try to resync
                    buf.pop(0)
                    continue

                # Valid packet, consume it
                del buf[:pkt_len]

                can_id, data = decoded_lora
                timestamp_ns = time.time_ns()

                if args.print_raw:
                    print(f"RAW id=0x{can_id:X} data={data.hex(' ')}", file=sys.stderr)

                try:
                    msg = db.get_message_by_frame_id(can_id)

                    signals = db.decode_message(
                        can_id,
                        bytes(data),
                        decode_choices=args.decode_choices,
                    )

                    line = signals_to_influx_line(
                        message_name=msg.name,
                        can_id=can_id,
                        signals=signals,
                        timestamp_ns=timestamp_ns,
                        measurement=args.measurement,
                    )

                    if line is None:
                        continue

                    if write_api:
                        write_api.write(
                            bucket=args.influx_bucket,
                            org=args.influx_org,
                            record=line,
                        )
                    else:
                        print(line)

                except KeyError:
                    print(
                        f"UNKNOWN id=0x{can_id:X} data={data.hex(' ')}",
                        file=sys.stderr,
                    )

                except Exception as e:
                    print(
                        f"DECODE_ERROR id=0x{can_id:X} "
                        f"data={data.hex(' ')} err={e}",
                        file=sys.stderr,
                    )

    except KeyboardInterrupt:
        print("\nStopping.", file=sys.stderr)

    finally:
        ser.close()

        if influx_client is not None:
            influx_client.close()


if __name__ == "__main__":
    main()
