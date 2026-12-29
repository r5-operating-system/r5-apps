#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 R5 Operating System Contributors
# SPDX-License-Identifier: MIT
"""A made-up Mastodon server, to look at Postan in QEMU without a real one.

It listens on 127.0.0.1 of the build computer only. QEMU's own network shows
that to the guest as 10.0.2.2. It has a certificate of its own, made anew at
every start; the guest trusts it only in the program that is told to.

    demo_server.py            starts it and prints what to do in the guest
    demo_server.py --plain    without TLS, on a free port, for test-net.sh

Everybody and everything in it is made up. The code to sign in is "demo".
"""
from __future__ import annotations

import datetime
import http.server
import json
import pathlib
import re
import ssl
import struct
import subprocess
import sys
import tempfile
import threading
import time
import urllib.parse
import zlib

NAME = "mast.test"
PORT = 8443
CERTIFICATE_PORT = 8080
CODE = "demo"
NEW_POST = 30           # seconds
LOCK = threading.RLock()
START = time.time()


def when(minutes: float) -> str:
    then = datetime.datetime.fromtimestamp(START - minutes * 60,
                                           datetime.timezone.utc)
    return then.strftime("%Y-%m-%dT%H:%M:%S.000Z")


def png(width: int, height: int, color: tuple) -> bytes:
    def part(kind: bytes, data: bytes) -> bytes:
        return struct.pack(">I", len(data)) + kind + data \
            + struct.pack(">I", zlib.crc32(kind + data))
    rows = b"".join(
        b"\0" + bytes(min(255, part_of + 60 * y // height)
                      for _ in range(width) for part_of in color)
        for y in range(height))
    return b"\x89PNG\r\n\x1a\n" + part(b"IHDR", struct.pack(
        ">IIBBBBB", width, height, 8, 2, 0, 0, 0)) \
        + part(b"IDAT", zlib.compress(rows)) + part(b"IEND", b"")


PICTURES = {"wide": png(640, 360, (40, 110, 190)),
            "tall": png(300, 480, (190, 110, 40)),
            "small": png(120, 120, (60, 150, 80)),
            # says that it is far too large, and has nothing in it
            "huge": png(8, 8, (0, 0, 0))[:16]
            + struct.pack(">II", 60000, 60000) + b"\x08\x02\0\0\0" + b"\0" * 40,
            "broken": b"\x89PNG\r\n\x1a\n this is no picture"}
for index, tint in enumerate(((200, 90, 90), (90, 160, 90), (90, 90, 200),
                              (190, 150, 60), (150, 90, 180)), 1):
    PICTURES[f"p{index}"] = png(96, 96, tint)


class World:
    """What the server knows. Its own address is BASE + a path."""

    def __init__(self) -> None:
        self.people: dict[str, dict] = {}
        self.posts: dict[str, dict] = {}
        self.home: list[str] = []
        self.relations: dict[str, dict] = {}
        self.keys: dict[str, str] = {}
        self.media: dict[str, dict] = {}
        self.next = 1000
        self.read_up_to = "2"
        self.message_unread = True
        for number, name, about in (
                (1, "Robin Demo", "This is you."),
                (2, "Ada Example", 'Writes about <a href="https://'
                 'www.example.org/a">old computers</a>.'),
                (3, "Sam Sample", "Bakes bread. <br>Asks questions."),
                (4, "A person with a very long name that does not fit "
                 "anywhere in the window", "Long."),
                (5, "Kim \u202eobot\u202c <b>Bold</b>", "Tries things.")):
            user = ("robin", "ada", "sam", "longname", "kim")[number - 1]
            self.people[str(number)] = {
                "id": str(number), "username": user, "acct": user,
                "display_name": name, "note": f"<p>{about}</p>",
                "url": f"BASE/@{user}", "avatar_static": f"BASE/p{number}.png",
                "avatar": f"BASE/p{number}.png",
                "header": "BASE/wide.png", "header_static": "BASE/wide.png",
                "locked": number == 3, "bot": number == 5,
                "followers_count": number * 1234, "following_count": 12,
                "statuses_count": 80, "created_at": when(600000),
                "fields": [{"name": "Website", "value": '<a href="https://'
                            'www.example.org/">www.example.org</a>'}]}
            self.relations[str(number)] = {
                "id": str(number), "following": number in (2, 3),
                "followed_by": number in (2, 5), "requested": False,
                "muting": False, "blocking": False}
        self.fill()

    def add(self, author: int, text: str, minutes: float, home=True,
            **more) -> str:
        with LOCK:
            self.next += 1
            number = str(self.next)
            self.posts[number] = {
                "id": number, "account": str(author), "content": text,
                "created_at": when(minutes), "visibility": "public",
                "url": f"BASE/@x/{number}", "uri": f"BASE/@x/{number}",
                "replies_count": 0, "reblogs_count": 0, "favourites_count": 0,
                "favourited": False, "reblogged": False, "bookmarked": False,
                "language": "en", "sensitive": False, "spoiler_text": "",
                "quote_approval": {"current_user": "automatic"}, **more}
            parent = self.posts.get(more.get("in_reply_to_id") or "")
            if parent is not None:
                parent["replies_count"] += 1
            if home:
                self.home.insert(0, number)
            return number

    def fill(self) -> None:
        for i in range(90, 0, -1):
            self.add(2 + i % 2, f"<p>An older post, number {i}.</p>",
                     300 + i * 20, favourites_count=i)
        media = {"id": "1", "type": "image", "meta": {"small": {
            "width": 640, "height": 360}}, "description": "Blue, made up"}

        def image(name, width=640, height=360, **more) -> dict:
            return {**media, "url": f"BASE/{name}.png",
                    "preview_url": f"BASE/{name}.png", "meta": {"small": {
                        "width": width, "height": height}}, **more}
        self.add(5, "<p>" + "longwordwithoutaspace" * 30 + "</p>", 200)
        self.add(5, '<p>Tags that do nothing: <script>alert(1)</script>'
                 '<img src=x onerror=alert(1)><style>*{}</style>'
                 '<a href="javascript:alert(1)">no link</a> '
                 '<a href="file:///etc/passwd">no link either</a></p>', 180)
        self.add(5, "<p>A broken picture and one that says it is "
                 "enormous.</p>", 160, media_attachments=[
                     image("broken"), image("huge")])
        self.add(4, "<p>" + "A long text goes on for many lines. " * 30
                 + "</p>", 140)
        self.add(3, "<p>What is inside may upset you.</p>", 120,
                 spoiler_text="Spiders", sensitive=True,
                 media_attachments=[image("tall", 300, 480)])
        poll = self.add(3, "<p>Which bread?</p>", 100)
        self.posts[poll]["poll"] = {
            "id": "1", "expired": False, "multiple": False, "voted": False,
            "votes_count": 7, "voters_count": 7, "own_votes": [],
            "options": [{"title": "Rye", "votes_count": 3},
                        {"title": "Wheat", "votes_count": 4}]}
        first = self.add(2, '<p>Four pictures of one afternoon. '
                         '<a href="BASE/tags/bread" class="mention hashtag" '
                         'rel="tag">#<span>bread</span></a></p>', 60,
                         media_attachments=[image("wide"), image("tall", 300,
                                                                 480),
                                            image("small", 120, 120),
                                            image("wide")],
                         favourites_count=12, reblogs_count=3)
        answer = self.add(3, '<p><span class="h-card"><a href="BASE/@ada" '
                          'class="u-url mention">@<span>ada</span></a></span> '
                          'Which bakery is that?</p>', 45, home=False,
                          in_reply_to_id=first, in_reply_to_account_id="2",
                          mentions=[{"id": "2", "username": "ada",
                                     "acct": "ada", "url": "BASE/@ada"}])
        self.add(1, "<p>I think it is the one at the station.</p>", 40,
                 home=False, in_reply_to_id=answer,
                 in_reply_to_account_id="3")
        self.add(3, "<p>This is a quote.</p>", 30, quote={
            "state": "accepted", "quoted_status": first})
        self.add(3, "", 20, reblog=first)
        self.message = self.add(
            2, "<p>Only for you: are you coming on Friday?</p>", 15,
            home=False, visibility="direct")
        self.mention = self.add(
            2, "<p>@robin have you seen this?</p>", 10, home=False,
            in_reply_to_id=answer)
        self.add(2, "<p>Good morning, everybody.</p>", 4)

    def post(self, number: str, depth: int = 0) -> dict:
        post = dict(self.posts[number])
        post["account"] = self.people[post["account"]]
        for key in ("reblog", "quote"):
            if post.get(key) and depth < 2:
                inside = post[key]
                if key == "quote":
                    post[key] = {"state": "accepted", "quoted_status":
                                 self.post(inside["quoted_status"], depth + 1)}
                elif inside in self.posts:
                    post[key] = self.post(inside, depth + 1)
        return post


WORLD = World()


class Request(http.server.BaseHTTPRequestHandler):
    protocol_version = "HTTP/1.1"
    timeout = 60
    base = ""

    def log_message(self, format, *args) -> None:
        # never a token or a code: only the method and the path
        print(self.command, urllib.parse.urlsplit(self.path).path,
              file=sys.stderr, flush=True)

    def send(self, body: bytes, code: int = 200, kind="application/json",
             link: str = "") -> None:
        self.send_response(code)
        self.send_header("Content-Type", kind)
        self.send_header("Content-Length", str(len(body)))
        if link:
            self.send_header("Link", link)
        self.end_headers()
        self.wfile.write(body)

    def json(self, value, code: int = 200, link: str = "") -> None:
        text = json.dumps(value).replace("BASE/", self.base + "/")
        self.send(text.encode(), code, link=link)

    def pages(self, path: str, query: dict, numbers: list) -> None:
        numbers = [n for n in numbers if n in WORLD.posts]
        if "max_id" in query:
            numbers = [n for n in numbers if int(n) < int(query["max_id"])]
        if "min_id" in query:
            numbers = [n for n in numbers if int(n) > int(query["min_id"])]
            numbers = numbers[-40:]
        page = numbers[:40]
        links = ""
        if page:
            links = f'<{self.base}{path}?min_id={page[0]}>; rel="prev"'
            if len(numbers) > 40:
                links = f'<{self.base}{path}?max_id={page[-1]}>; ' \
                        f'rel="next", ' + links
        self.json([WORLD.post(n) for n in page], link=links)

    def do_GET(self) -> None:
        self.answer("GET")

    def do_POST(self) -> None:
        self.answer("POST")

    def do_PUT(self) -> None:
        self.answer("PUT")

    def do_DELETE(self) -> None:
        self.answer("DELETE")

    def answer(self, method: str) -> None:
        size = int(self.headers.get("Content-Length") or 0)
        if size > 100 << 20:
            self.close_connection = True
            self.send(b"", 413)
            return
        body = self.rfile.read(size)
        url = urllib.parse.urlsplit(self.path)
        query = dict(urllib.parse.parse_qsl(url.query))
        scheme = "https" if isinstance(self.connection, ssl.SSLSocket) \
            else "http"
        host = self.headers.get("Host", "")
        self.base = f"{scheme}://{host}"
        if url.path.endswith(".png"):
            data = PICTURES.get(url.path[1:-4])
            self.send(data or b"", 200 if data else 404, "image/png")
        elif url.path == "/oauth/authorize":
            self.send(f"<h1>Made-up server</h1><p>The code is <b>{CODE}</b>"
                      "</p>".encode(), kind="text/html")
        elif url.path == "/api/v1/apps":
            self.json({"client_id": "demo-client",
                       "client_secret": "demo-secret"})
        elif url.path == "/oauth/token":
            form = dict(urllib.parse.parse_qsl(body.decode("latin-1")))
            good = form.get("code") == CODE
            self.json({"access_token": "token-demo", "token_type": "Bearer"}
                      if good else {"error": "invalid_grant"},
                      200 if good else 400)
        elif url.path == "/oauth/revoke":
            self.json({})
        elif url.path == "/api/v2/instance":
            self.json({"domain": NAME, "title": "Made up", "version": "4.5",
                       "api_versions": {"mastodon": 7}, "configuration": {
                           "statuses": {"max_characters": 500,
                                        "max_media_attachments": 4},
                           "media_attachments": {"supported_mime_types": [
                               "image/png", "image/jpeg", "image/gif",
                               "image/webp"]},
                           "translation": {"enabled": True}}})
        elif not self.headers.get("Authorization", "").startswith(
                "Bearer token-"):
            self.json({"error": "The access token is invalid"}, 401)
        elif url.path == "/api/v1/streaming/user":
            self.stream()
        else:
            with LOCK:
                self.api(method, url.path, query, body)

    def stream(self) -> None:
        self.send_response(200)
        self.send_header("Content-Type", "text/event-stream")
        self.send_header("Connection", "close")
        self.end_headers()
        self.close_connection = True
        seen = WORLD.next
        while True:
            self.wfile.write(b":)\n")
            if WORLD.next > seen:
                seen = WORLD.next
                self.wfile.write(b"event: update\ndata: {\"id\":\"%d\"}\n\n"
                                 % seen)
            self.wfile.flush()
            time.sleep(5)

    def api(self, method: str, path: str, query: dict, body: bytes) -> None:
        world = WORLD
        if found := re.fullmatch(r"/api/v1/statuses/(\d+)(?:/(\w+))?", path):
            self.status(method, found[1], found[2], body)
        elif found := re.fullmatch(r"/api/v1/accounts/(\d+)(?:/(\w+))?",
                                   path):
            self.person(found[1], found[2], path, query)
        elif path == "/api/v1/accounts/verify_credentials":
            self.json({**world.people["1"], "source": {
                "privacy": "public", "sensitive": False, "language": "en"}})
        elif path == "/api/v1/accounts/relationships":
            self.json([world.relations[i] for i in query.values()
                       if i in world.relations])
        elif path == "/api/v1/timelines/home":
            self.pages(path, query, world.home)
        elif path == "/api/v1/timelines/public" \
                or path.startswith("/api/v1/timelines/"):
            self.pages(path, query, world.home[3:30])
        elif path in ("/api/v1/bookmarks", "/api/v1/favourites"):
            field = "bookmarked" if path.endswith("marks") else "favourited"
            self.pages(path, query, [n for n in reversed(world.posts)
                                     if world.posts[n][field]])
        elif path == "/api/v1/lists":
            self.json([{"id": "1", "title": "Bakers"}])
        elif path == "/api/v1/followed_tags":
            self.json([{"name": "bread"}])
        elif path == "/api/v1/markers":
            if method == "POST":
                world.read_up_to = query.get("notifications[last_read_id]",
                                             world.read_up_to)
            self.json({"notifications": {"last_read_id": world.read_up_to}})
        elif path == "/api/v2/notifications":
            self.notifications()
        elif path == "/api/v1/conversations":
            self.json([{"id": "1", "unread": world.message_unread,
                        "accounts": [world.people["2"]],
                        "last_status": world.post(world.message)}])
        elif path == "/api/v1/conversations/1/read":
            world.message_unread = False
            self.json({})
        elif path == "/api/v1/trends/statuses":
            self.json([world.post(n) for n in world.home[2:8]])
        elif path == "/api/v1/trends/tags":
            self.json([{"name": "bread"}, {"name": "stations"}])
        elif path == "/api/v2/suggestions":
            self.json([{"account": world.people["5"]},
                       {"account": world.people["4"]}])
        elif path == "/api/v2/search":
            text = query.get("q", "").lower()
            self.json({
                "accounts": [p for p in world.people.values()
                             if text in p["display_name"].lower()],
                "statuses": [world.post(n) for n in world.home
                             if text in world.posts[n]["content"].lower()
                             or world.posts[n]["url"].replace(
                                 "BASE", self.base) == text][:20],
                "hashtags": [{"name": "bread"}] if text in "bread" else []})
        elif path == "/api/v1/statuses" and method == "POST":
            self.place(json.loads(body))
        elif path == "/api/v2/media":
            number = str(len(world.media) + 1)
            world.media[number] = {
                "id": number, "type": "image", "url": "BASE/wide.png",
                "preview_url": "BASE/wide.png", "description": "",
                "meta": {"small": {"width": 640, "height": 360}}}
            self.json(world.media[number])
        elif found := re.fullmatch(r"/api/v1/media/(\d+)", path):
            self.json(world.media.get(found[1], {}),
                      200 if found[1] in world.media else 404)
        elif path == "/api/v1/polls/1/votes":
            choice = int(json.loads(body)["choices"][0])
            for post in world.posts.values():
                if post.get("poll"):
                    poll = post["poll"]
                    if not poll["voted"]:
                        poll["voted"] = True
                        poll["own_votes"] = [choice]
                        poll["votes_count"] += 1
                        poll["voters_count"] += 1
                        poll["options"][choice]["votes_count"] += 1
                    self.json(poll)
        elif path == "/api/v1/reports":
            self.json({"id": "1"})
        else:
            self.json({"error": "Record not found"}, 404)

    def notifications(self) -> None:
        world = WORLD
        groups = []
        for number, kind, people, status, minutes in (
                (7, "mention", ["2"], world.mention, 10),
                (6, "favourite", ["3", "5", "2"], world.mention, 30),
                (5, "follow", ["5"], None, 50),
                (4, "reblog", ["3"], world.mention, 70),
                (3, "follow_request", ["4"], None, 90)):
            groups.append({
                "group_key": f"g{number}", "type": kind,
                "notifications_count": len(people),
                "page_max_id": str(number), "page_min_id": str(number),
                "latest_page_notification_at": when(minutes),
                "sample_account_ids": people, "status_id": status})
        self.json({"accounts": list(world.people.values()),
                   "statuses": [world.post(world.mention)]
                   if world.mention in world.posts else [],
                   "notification_groups": groups})

    def person(self, number, what, path, query) -> None:
        world = WORLD
        if number not in world.people:
            self.json({"error": "Record not found"}, 404)
        elif what is None:
            self.json(world.people[number])
        elif what == "statuses":
            numbers = [n for n in sorted(world.posts, key=int, reverse=True)
                       if world.posts[n]["account"] == number]
            if "only_media" in query:
                numbers = [n for n in numbers
                           if world.posts[n].get("media_attachments")]
            if "pinned" in query:
                numbers = []
            self.pages(path, query, numbers)
        else:
            relation = world.relations[number]
            field = {"follow": "following", "mute": "muting",
                     "block": "blocking"}.get(what.removeprefix("un"))
            if field == "following" and number == "3" and what == "follow":
                field = "requested"
            if field is None:
                self.json({"error": "Record not found"}, 404)
                return
            relation[field] = not what.startswith("un")
            if what == "unfollow":
                relation["requested"] = False
            self.json(relation)

    def status(self, method, number, what, body) -> None:
        world = WORLD
        post = world.posts.get(number)
        flags = {"reblog": ("reblogged", "reblogs_count"),
                 "favourite": ("favourited", "favourites_count"),
                 "bookmark": ("bookmarked", None), "mute": ("muted", None)}
        plain = (what or "").removeprefix("un")
        if post is None:
            self.json({"error": "Record not found"}, 404)
        elif method == "DELETE":
            del world.posts[number]
            world.home = [n for n in world.home if n in world.posts]
            self.json({})
        elif method == "PUT":
            data = json.loads(body)
            post["content"] = self.html(data["status"])
            post["spoiler_text"] = data.get("spoiler_text", "")
            self.json(world.post(number))
        elif what is None:
            self.json(world.post(number))
        elif what == "context":
            before = []
            at = post.get("in_reply_to_id")
            while at in world.posts:
                before.insert(0, at)
                at = world.posts[at].get("in_reply_to_id")
            after = [number]
            for other in sorted(world.posts, key=int):
                if world.posts[other].get("in_reply_to_id") in after:
                    after.append(other)
            self.json({"ancestors": [world.post(n) for n in before],
                       "descendants": [world.post(n) for n in after[1:]]})
        elif what == "source":
            self.json({"id": number, "text": re.sub("<[^>]*>", "",
                                                    post["content"]),
                       "spoiler_text": post["spoiler_text"]})
        elif what == "translate":
            self.json({"content": "<p>This is the translation.</p>",
                       "provider": "Made up"})
        elif plain in flags:
            flag, count = flags[plain]
            on = not what.startswith("un")
            if count is not None and post.get(flag) != on:
                post[count] += 1 if on else -1
            post[flag] = on
            self.json(world.post(number))
        else:
            self.json({"error": "Record not found"}, 404)

    @staticmethod
    def html(text: str) -> str:
        for sign, name in ("&", "&amp;"), ("<", "&lt;"), (">", "&gt;"):
            text = text.replace(sign, name)
        return "<p>" + text.replace("\n", "<br>") + "</p>"

    def place(self, data: dict) -> None:
        world = WORLD
        key = self.headers.get("Idempotency-Key", "")
        number = world.keys.get(key)
        if number is None or not key:
            more = {"visibility": data.get("visibility") or "public",
                    "spoiler_text": data.get("spoiler_text") or "",
                    "media_attachments": [
                        world.media[str(i)] for i in data.get("media_ids", [])
                        if str(i) in world.media]}
            parent = world.posts.get(data.get("in_reply_to_id") or "")
            if parent is not None:
                more["in_reply_to_id"] = parent["id"]
                more["in_reply_to_account_id"] = parent["account"]
            if data.get("quoted_status_id") in world.posts:
                more["quote"] = {"state": "accepted", "quoted_status":
                                 data["quoted_status_id"]}
            number = world.add(1, self.html(data.get("status", "")),
                               (START - time.time()) / 60, **more)
            world.keys[key] = number
        self.json(world.post(number))


class Certificate(http.server.BaseHTTPRequestHandler):
    """Gives the certificate, which is no secret, to the guest."""
    data = b""

    def log_message(self, format, *args) -> None:
        pass

    def do_GET(self) -> None:
        self.send_response(200)
        self.send_header("Content-Length", str(len(self.data)))
        self.end_headers()
        self.wfile.write(self.data)


class Server(http.server.ThreadingHTTPServer):
    daemon_threads = True

    def finish_request(self, request, client_address) -> None:
        # the handshake in the thread of the connection, so that one that
        # never comes does not hold up the others
        if isinstance(request, ssl.SSLSocket):
            request.settimeout(10)
            request.do_handshake()
        super().finish_request(request, client_address)

    def handle_error(self, request, client_address) -> None:
        print("connection ended:", sys.exc_info()[1], file=sys.stderr)


def news() -> None:
    count = 0
    while True:
        time.sleep(NEW_POST)
        count += 1
        WORLD.add(2, f"<p>New post number {count}.</p>",
                  (START - time.time()) / 60)


def main() -> None:
    if sys.argv[1:] == ["--plain"]:
        server = Server(("127.0.0.1", 0), Request)
        print(server.server_address[1], flush=True)
        server.serve_forever()
    with tempfile.TemporaryDirectory() as folder:
        key = pathlib.Path(folder) / "key.pem"
        certificate = pathlib.Path(folder) / "certificate.pem"
        subprocess.run(["openssl", "req", "-x509", "-newkey", "rsa:2048",
                        "-nodes", "-days", "2", "-subj", f"/CN={NAME}",
                        "-addext", f"subjectAltName=DNS:{NAME}", "-keyout",
                        str(key), "-out", str(certificate)], check=True,
                       capture_output=True)
        Certificate.data = certificate.read_bytes()
        context = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
        context.load_cert_chain(certificate, key)
    server = Server(("127.0.0.1", PORT), Request)
    server.socket = context.wrap_socket(server.socket, server_side=True,
                                        do_handshake_on_connect=False)
    helper = http.server.HTTPServer(("127.0.0.1", CERTIFICATE_PORT),
                                    Certificate)
    threading.Thread(target=helper.serve_forever, daemon=True).start()
    threading.Thread(target=news, daemon=True).start()
    print(f"""In the guest, in Terminal (a test image only):
  echo "10.0.2.2 {NAME}" >> /boot/system/settings/network/hosts
  curl -o /tmp/made-up.pem http://10.0.2.2:{CERTIFICATE_PORT}/
  SSL_CERT_FILE=/tmp/made-up.pem /boot/system/apps/Postan/Postan &
Sign in at {NAME}:{PORT}. The browser opens and may refuse the certificate;
that does not matter. Choose "Enter a code" and give: {CODE}
A new post comes every {NEW_POST} seconds. Control+C stops the server, which
is also the way to see Postan without a network.""", flush=True)
    server.serve_forever()


if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        pass
