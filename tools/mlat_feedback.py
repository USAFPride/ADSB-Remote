#!/usr/bin/env python3
"""Read-only authenticated MLAT snapshot, one bounded request at a time.
Run on trusted LAN/VPN only. No Docker socket in a network-facing container.
"""
import argparse
import hmac
import json
import os
import re
import socketserver
import subprocess
import time

def classify(data, now_ms):
    if not isinstance(data, dict):
        return "unknown"
    stamp, expiry = data.get("time"), data.get("expiry")
    if type(stamp) is not int or type(expiry) is not int:
        return "unknown"
    if not stamp <= now_ms < expiry or now_ms - stamp > 30000:
        return "unknown"
    mlat = data.get("mlat", {})
    if not isinstance(mlat, dict):
        return "unknown"
    status, message = mlat.get("status"), str(mlat.get("message", "")).lower()
    if status == "green" and message == "multilateration synchronized":
        return "synchronized"
    if status == "red":
        return "disconnected"
    if status in ("yellow", "amber", "orange"):
        return "synchronizing"
    return "unknown"

def read_status(container):
    try:
        result = subprocess.run(["docker", "exec", container, "cat",
                                 "/run/piaware/status.json"],
                                capture_output=True, timeout=1, check=True)
        if len(result.stdout) > 16384:
            return "unknown"
        return classify(json.loads(result.stdout), time.time_ns() // 1000000)
    except (OSError, ValueError, subprocess.SubprocessError):
        return "unknown"

class Handler(socketserver.StreamRequestHandler):
    def handle(self):
        self.request.settimeout(1)
        try:
            data = self.rfile.readline(66)
            if not hmac.compare_digest(data, self.server.token + b"\n"):
                return
            self.wfile.write((read_status(self.server.container) + "\n").encode("ascii"))
        except OSError:
            pass

class FeedbackServer(socketserver.TCPServer):
    # Permit immediate restart after completed connections; not SO_REUSEPORT.
    allow_reuse_address = True


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--bind", required=True)
    parser.add_argument("--port", type=int, default=30016)
    parser.add_argument("--container", required=True)
    args = parser.parse_args()
    token = os.environ.get("ADSBIN_MLAT_TOKEN", "")
    if not re.fullmatch("[0-9a-f]{64}", token):
        parser.error("ADSBIN_MLAT_TOKEN must contain 64 lowercase hex characters")
    with FeedbackServer((args.bind, args.port), Handler) as server:
        server.token = token.encode("ascii")
        server.container = args.container
        server.serve_forever()

if __name__ == "__main__":
    main()
