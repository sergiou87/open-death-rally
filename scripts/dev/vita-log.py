#!/usr/bin/env python3
"""Receive PS Vita diagnostic UDP logs; run only on a trusted development LAN."""

import argparse
import ipaddress
import socket
import sys


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--bind", type=ipaddress.IPv4Address, default="0.0.0.0",
                        help="local interface address (default: all IPv4 interfaces)")
    parser.add_argument("--port", type=int, default=18194,
                        help="UDP port to listen on (default: 18194)")
    args = parser.parse_args()
    try:
        with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as connection:
            connection.bind((str(args.bind), args.port))
            print(f"Listening for PS Vita logs on {args.bind}:{args.port}/UDP; Ctrl+C stops.",
                  file=sys.stderr, flush=True)
            while True:
                data, _ = connection.recvfrom(65535)
                sys.stdout.buffer.write(data)
                sys.stdout.buffer.flush()
    except KeyboardInterrupt:
        return 0
    except OSError as error:
        print(f"Vita log receiver failed: {error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
