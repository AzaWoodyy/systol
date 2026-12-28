"""A pretend Spotify on this Mac, for builds made with `build.py ... fake`: fake.py [idle] [limit AFTER SECONDS]

It plays invented songs, or nothing with `idle`. Every request is counted, and the counts are printed when it stops
(Ctrl-C) and at http://127.0.0.1:43118/counts. `limit 5 7200` refuses all that comes after the fifth request, for
7200 seconds, the way Spotify does once the quota of a developer account is used up. Nothing here reaches Spotify.
"""
import collections, http.server, json, math, re, signal, struct, sys, threading, time, zlib
PORT, HERE = 43118, "http://127.0.0.1:43118"
args = sys.argv[1:]
after, seconds = (int(args[args.index("limit") + 1]), int(args[args.index("limit") + 2])) if "limit" in args else (None, 0)
counts, lock, until = collections.Counter(), threading.Lock(), None

def png(i):
    color = bytes((60 + i * 37 % 180, 60 + i * 71 % 180, 60 + i * 113 % 180))
    part = lambda kind, data: struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))
    return b"\x89PNG\r\n\x1a\n" + part(b"IHDR", struct.pack(">IIBBBBB", 300, 300, 8, 2, 0, 0, 0)) + part(b"IDAT", zlib.compress((b"\0" + color * 300) * 300)) + part(b"IEND", b"")

images = lambda i: [{"url": f"{HERE}/cover/{i}.png", "width": 300}]
song = lambda i: {"uri": f"spotify:track:t{i}", "name": f"Song {i}", "duration_ms": 200_000, "artists": [{"id": f"b{i % 9}", "name": f"Band {i % 9}"}],
                  "album": {"id": f"a{i % 30}", "uri": f"spotify:album:a{i % 30}", "name": f"Album {i % 30}", "images": images(i % 30)}}
page = lambda items, q: {"items": items[q["offset"]:q["offset"] + q["limit"]], "offset": q["offset"], "total": len(items), "next": "more" if q["offset"] + q["limit"] < len(items) else None}
LISTS = [{"id": f"p{i}", "uri": f"spotify:playlist:p{i}", "name": f"Playlist {i}", "images": images(i), "owner": {"id": "you", "display_name": "You"}} for i in range(40)]
ALBUMS = [{"album": dict(song(i)["album"], artists=[{"name": f"Band {i % 9}"}])} for i in range(30)]
SONGS = [{"track": song(i), "item": song(i)} for i in range(120)]
DEVICE = {"id": "d1", "name": "Pretend speaker", "type": "Speaker", "is_active": True, "volume_percent": 40, "supports_volume": True}
play = {"on": "idle" not in args, "at": 0.0, "since": time.time(), "shuffle": False, "repeat": "off"}

def spot():
    """How far into the endless row of songs, in seconds."""
    return play["at"] + (time.time() - play["since"] if play["on"] else 0)

def answer(method, path, q):
    now = spot()
    if path == "/api/token": return {"access_token": "pretend", "expires_in": 3600}
    if path == "/v1/me": return {"id": "you"}
    if path == "/v1/me/playlists": return page(LISTS, q)
    if path == "/v1/me/albums": return page(ALBUMS, q)
    if path == "/v1/me/tracks" or path.startswith("/v1/playlists/"): return page(SONGS, q)
    if path.startswith("/v1/albums/"): return page([song(i) for i in range(12)], q)
    if path.startswith("/v1/artists/"): return page([a["album"] for a in ALBUMS if a["album"]["artists"][0]["name"] == "Band " + path.split("/")[3][1:]], q)
    if path == "/v1/search": return {"tracks": page([song(i) for i in range(10)], q)}
    if path == "/v1/me/player/devices": return {"devices": [DEVICE]}
    if path == "/v1/me/player/queue": return {"queue": [song(int(now // 200) + i) for i in range(1, 21)]}
    if path == "/v1/me/library/contains": return [False]
    if path == "/v1/me/player" and method == "GET":
        if "idle" in args and not play["on"]: return None
        return {"item": song(int(now // 200)), "is_playing": play["on"], "progress_ms": int(now % 200 * 1000), "shuffle_state": play["shuffle"], "repeat_state": play["repeat"], "device": DEVICE}
    jump = {"pause": now, "play": now, "next": (now // 200 + 1) * 200, "previous": max(now // 200 - 1, 0) * 200, "seek": now // 200 * 200 + q.get("position_ms", 0) / 1000}
    what = path.rsplit("/", 1)[-1]
    if what in jump: play.update(at=jump[what], since=time.time(), on={"pause": False, "play": True}.get(what, play["on"]))
    if what == "volume": DEVICE["volume_percent"] = q["volume_percent"]
    return None

class Handler(http.server.BaseHTTPRequestHandler):
    protocol_version = "HTTP/1.1"
    def log_message(self, *a): pass
    def reply(self, status, body=b"", kind="application/json", **more):
        self.send_response(status)
        for name, value in {"Content-Type": kind, "Content-Length": len(body), **more}.items(): self.send_header(name.replace("_", "-"), str(value))
        self.end_headers(); self.wfile.write(body)
    def go(self):
        global until
        self.rfile.read(int(self.headers.get("Content-Length") or 0))
        path, _, query = self.path.partition("?")
        if path == "/counts": return self.reply(200, json.dumps(counts, indent=1).encode())
        if path.startswith("/cover/"): return self.reply(200, png(int(re.findall(r"\d+", path)[0])), "image/png")
        q = {k: int(v) for k, v in re.findall(r"(\w+)=(\d+)(?=&|$)", query)}
        with lock:
            name = f"{self.command} {re.sub(r'/[pa][0-9]+/', '/ID/', path)}"
            if after is not None and path != "/api/token" and sum(counts.values()) - counts["POST /api/token"] >= after and time.time() < (until or time.time() + seconds):
                until = until or time.time() + seconds
                counts[name + " refused"] += 1
                body = {"error": {"status": 429, "message": "Too many requests", "reason": "QUOTA_EXCEEDED"}}
                return self.reply(429, json.dumps(body).encode(), Retry_After=math.ceil(until - time.time()))
            counts[name] += 1
            got = answer(self.command, path, q)
        if got is None: self.reply(204)
        else: self.reply(200, json.dumps(got).encode())
    do_GET = do_PUT = do_POST = do_DELETE = go

signal.signal(signal.SIGTERM, lambda *a: sys.exit())
try: http.server.ThreadingHTTPServer(("127.0.0.1", PORT), Handler).serve_forever()
except (KeyboardInterrupt, SystemExit): print("\n".join(f"{n:5} {name}" for name, n in counts.most_common()), f"\n{sum(counts.values()):5} in all")
