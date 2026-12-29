#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
# SPDX-License-Identifier: MIT
"""A made-up server for the tests of Postan, on 127.0.0.1 only.

The name in the header "Host" decides how it behaves. It prints its port and
writes one JSON line per request to the file it is given.

    fake_server.py <log file>
"""
from __future__ import annotations

import json
import socketserver
import struct
import sys
import threading
import time
import urllib.parse
import zlib

LOG = sys.argv[1]
LOCK = threading.Lock()
POSTS: dict[str, list] = {}     # host -> what was placed, newest first
KEYS: dict[tuple, dict] = {}    # host, key -> the post
STATE = {"dropped": 0, "media": 0}


def person(number: int) -> dict:
    return {"id": str(number), "username": f"p{number}", "acct": f"p{number}",
            "display_name": f"Person {number}",
            "url": f"https://good.example/@p{number}"}


def status(number: int, text: str = "Hi") -> dict:
    return {"id": str(number), "account": person(1), "visibility": "public",
            "content": f"<p>{text}</p>",
            "created_at": "2026-12-29T09:30:00.000Z"}


def now(ago: int = 0) -> str:
    return time.strftime("%Y-%m-%dT%H:%M:%S.000Z", time.gmtime(
        time.time() - ago))


def kept(post: dict) -> dict:
    """A post that was placed here."""
    return {**status(int(post["id"]), "placed"), "created_at": post["created"],
            "visibility": post["visibility"]}


def png(width: int, height: int) -> bytes:
    def part(kind: bytes, data: bytes) -> bytes:
        return struct.pack(">I", len(data)) + kind + data \
            + struct.pack(">I", zlib.crc32(kind + data))
    return b"\x89PNG\r\n\x1a\n" + part(b"IHDR", struct.pack(
        ">IIBBBBB", width, height, 8, 2, 0, 0, 0)) + part(b"IEND", b"")


class Request(socketserver.StreamRequestHandler):
    timeout = 40

    def send(self, code: int, body: bytes, *headers: str,
             kind: str = "application/json", length: int = -1) -> None:
        date = time.strftime("%a, %d %b %Y %H:%M:%S GMT", time.gmtime())
        lines = [f"HTTP/1.1 {code} X", f"Content-Type: {kind}",
                 f"Date: {date}", *headers,
                 f"Content-Length: {len(body) if length < 0 else length}"]
        self.wfile.write(("\r\n".join(lines) + "\r\n\r\n").encode() + body)

    def json(self, value, code: int = 200, *headers: str) -> None:
        self.send(code, json.dumps(value).encode(), *headers)

    def endless(self) -> None:
        self.wfile.write(b"HTTP/1.1 200 OK\r\n\r\n")
        for _ in range(4000):
            self.wfile.write(b" " * 65536)

    def handle(self) -> None:
        try:
            self.answer()
        except OSError:
            pass

    def answer(self) -> None:
        line = self.rfile.readline(65536).decode("latin-1").split()
        if len(line) < 2:
            return
        headers = {}
        while text := self.rfile.readline(65536).decode("latin-1").strip():
            name, _, value = text.partition(":")
            headers[name.lower()] = value.strip()
        body = self.rfile.read(int(headers.get("content-length", "0") or 0))
        method = line[0]
        url = urllib.parse.urlsplit(line[1])
        host = headers.get("host", "").split(":")[0]
        query = dict(urllib.parse.parse_qsl(url.query))
        with LOCK, open(LOG, "a", encoding="utf-8") as log:
            log.write(json.dumps({
                "host": host, "method": method, "path": url.path,
                "query": query, "size": len(body),
                "authorization": headers.get("authorization", ""),
                "body": body[:600].decode("latin-1")}) + "\n")
        if host == "files.example":
            self.picture(url.path)
        elif host == "redirect.example":
            self.json({}, 307, f"Location: https://thief.example{url.path}")
        elif host == "big.example":
            self.endless()
        elif host == "html.example":
            self.send(200, b"<html>maintenance</html>", kind="text/html")
        elif host == "cut.example":
            self.send(200, b'[{"id"', length=5000)
        elif host == "silent.example":
            time.sleep(8)
        elif host == "busy.example":
            self.json({"error": "Too many\u202e requests\u0007"}, 429)
        elif host == "deep.example":
            self.send(200, b"[" * 1000000)
        elif host == "hostile.example":
            self.json([{"id": "../../x", "account": person(1)}, 7, None, [],
                       {"id": "5", "account": "x"}, status(6)], 200,
                      'Link: <https://thief.example/?max_id=../../evil>; '
                      'rel="next", <no end')
        else:
            self.api(host, method, url.path, query, headers, body)

    def api(self, host, method, path, query, headers, body) -> None:
        if headers.get("authorization") != "Bearer token-" + host:
            self.json({"error": "The access token is invalid"}, 401)
        elif path == "/api/v1/timelines/home":
            newest = 130
            if "min_id" in query:
                start = int(query["min_id"]) + 1
                ids = range(min(newest, start + 39), start - 1, -1)
            else:
                start = int(query.get("max_id", newest + 1)) - 1
                ids = range(start, max(start - 40, 0), -1)
            link = f'<https://{host}{path}?limit=40&max_id={ids[-1]}>; ' \
                   f'rel="next", <https://{host}{path}?min_id={ids[0]}>; ' \
                   'rel="prev"' if ids else ""
            self.json([status(i) for i in ids], 200, f"Link: {link}")
        elif path == "/api/v2/notifications" and host != "old.example":
            self.json({"accounts": [person(2)], "statuses": [status(9)],
                       "notification_groups": [{
                           "group_key": "g", "type": "favourite",
                           "notifications_count": 1, "page_max_id": "50",
                           "sample_account_ids": ["2"], "status_id": "9"}]})
        elif path == "/api/v1/notifications":
            self.json([{"id": "51", "type": "follow", "account": person(3)}])
        elif path == "/api/v1/statuses" and method == "POST":
            self.place(host, headers, json.loads(body))
        elif path.startswith("/api/v1/statuses/") and method == "PUT":
            number = path.rsplit("/", 1)[1]
            with LOCK:
                for post in POSTS.get(host, []):
                    if post["id"] == number:
                        post["text"] = json.loads(body)["status"]
            self.json(status(int(number)))
        elif path.endswith("/source"):
            number = path.split("/")[-2]
            text = [p["text"] for p in POSTS.get(host, [])
                    if p["id"] == number]
            self.json({"id": number, "text": text[0], "spoiler_text": ""}
                      if text else {}, 200 if text else 404)
        elif path == "/api/v1/accounts/1/statuses":
            self.json([kept(p) for p in POSTS.get(host, [])])
        elif path.startswith("/api/v1/statuses/") and method == "GET":
            found = [kept(p) for p in POSTS.get(host, [])
                     if p["id"] == path.rsplit("/", 1)[1]]
            self.json(found[0] if found else {}, 200 if found else 404)
        elif path.startswith("/api/v1/statuses/") and method == "DELETE":
            with LOCK:
                POSTS[host] = [p for p in POSTS.get(host, [])
                               if p["id"] != path.rsplit("/", 1)[1]]
            self.json({})
        elif path == "/api/v2/media":
            good = b'name="file"; filename="file"' in body
            self.json({"id": "77", "type": "image"}, 202 if good else 422)
        elif path == "/api/v1/media/77" and method == "GET":
            STATE["media"] += 1
            self.json({"id": "77", "type": "image"},
                      206 if STATE["media"] < 3 else 200)
        elif path.startswith("/api/v1/media/"):
            self.json({"id": "77", "type": "image"})
        elif path == "/api/v1/streaming/user":
            self.wfile.write(b"HTTP/1.1 200 OK\r\n"
                             b"Content-Type: text/event-stream\r\n\r\n")
            for part in (b":)\n", b"event: upd", b"ate\ndata: {\"id\"",
                         b":\"5\"}\n\nevent: delete\ndata: 109\n\n",
                         b"event: delete\ndata: ../x\n\n",
                         b"event: status.update\ndata: {\"id\":\"8\",\"a\":\"",
                         b"x" * 300, b"\"}\n\nevent: status.update\n"
                         b"data: {\"id\":\"../8\"}\n\n"):
                self.wfile.write(part)
                self.wfile.flush()
                time.sleep(0.05)
        else:
            self.json({"error": "Record not found"}, 404)

    def place(self, host, headers, body) -> None:
        key = (host, headers.get("idempotency-key", ""))
        with LOCK:
            post = KEYS.get(key)
            first = host.startswith("drop") and host not in STATE
            if host.startswith("dropold") and first:
                # it never arrives, and there is an old one with that text
                STATE[host] = 1
                POSTS[host] = [{"id": "900", "text": body["status"],
                                "visibility": body["visibility"],
                                "created": now(3600)}]
                return
            if post is None:
                number = 1000 + sum(len(p) for p in POSTS.values())
                post = {"id": str(number), "text": body["status"].strip(),
                        "visibility": body["visibility"], "created": now()}
                KEYS[key] = post
                POSTS.setdefault(host, []).insert(0, post)
            drop = first
            STATE[host] = 1
        if not drop:
            self.json(kept(post))

    def picture(self, path: str) -> None:
        moves = {"/moved": "https://files.example/good.png",
                 "/round": "https://files.example/round",
                 "/plain": "http://files.example/good.png",
                 "/inside": "https://127.0.0.1/admin",
                 "/file": "file:///etc/passwd", "/relative": "good.png"}
        if path in moves:
            self.json({}, 302, "Location: " + moves[path])
        elif path == "/endless":
            self.endless()
        elif path == "/good.png":
            self.send(200, png(60, 40), kind="image/png")
        else:
            self.send(404, b"")


class Server(socketserver.ThreadingTCPServer):
    allow_reuse_address = True
    daemon_threads = True
    request_queue_size = 32


if __name__ == "__main__":
    server = Server(("127.0.0.1", 0), Request)
    print(server.server_address[1], flush=True)
    server.serve_forever()
