"""Plays an album on one device through Spotify's Web API, for run.sh. Set SPOTIFY_CLIENT_ID first.

play.py login              prints the page to open, and keeps the token in token.json. Delete it afterwards.
play.py state              prints the volume and the repeat mode, to put back later
play.py start DEVICE URI   plays the album from its start, at 5 % and on repeat
play.py stop [VOLUME]      pauses, turns repeat off, and sets the volume when there is one
"""
import base64, hashlib, http.server, json, os, pathlib, secrets, sys, time, urllib.error, urllib.parse, urllib.request
CLIENT, TOKEN = os.environ["SPOTIFY_CLIENT_ID"], pathlib.Path(__file__).resolve().parent / "token.json"
BACK = "http://127.0.0.1:43117/callback"

def token(old="", **fields):
    body = urllib.parse.urlencode(dict(fields, client_id=CLIENT)).encode()
    got = json.load(urllib.request.urlopen(urllib.request.Request("https://accounts.spotify.com/api/token", body)))
    got.setdefault("refresh_token", old)
    got["until"] = time.time() + got["expires_in"] - 60
    TOKEN.touch(0o600)
    TOKEN.write_text(json.dumps(got))
    return got

def login():
    verifier, state, seen = secrets.token_urlsafe(64), secrets.token_urlsafe(16), {}
    class Page(http.server.BaseHTTPRequestHandler):
        def do_GET(self):
            asked = dict(urllib.parse.parse_qsl(urllib.parse.urlparse(self.path).query))
            if asked.get("state") == state: seen.update(asked)
            self.send_response(200); self.end_headers(); self.wfile.write(b"Close this tab.")
        def log_message(self, *_): pass
    server = http.server.HTTPServer(("127.0.0.1", 43117), Page)
    challenge = base64.urlsafe_b64encode(hashlib.sha256(verifier.encode()).digest()).rstrip(b"=").decode()
    print("Open https://accounts.spotify.com/authorize?" + urllib.parse.urlencode(dict(
        client_id=CLIENT, response_type="code", redirect_uri=BACK, state=state, code_challenge_method="S256",
        code_challenge=challenge, scope="user-read-playback-state user-modify-playback-state")), flush=True)
    while not seen: server.handle_request()
    if "code" not in seen: sys.exit("Spotify did not grant access")
    token(grant_type="authorization_code", code=seen["code"], redirect_uri=BACK, code_verifier=verifier)

def call(method, path, body=None):
    t = json.loads(TOKEN.read_text())
    if time.time() > t["until"]: t = token(t["refresh_token"], grant_type="refresh_token", refresh_token=t["refresh_token"])
    data = None if method == "GET" else json.dumps(body).encode() if body else b""
    asked = urllib.request.Request("https://api.spotify.com/v1/me/player" + path, data, method=method,
        headers={"Authorization": "Bearer " + t["access_token"], "Content-Type": "application/json"})
    answer = urllib.request.urlopen(asked).read()
    return json.loads(answer) if answer[:1] == b"{" else None

what, rest = sys.argv[1], sys.argv[2:]
if what == "login": login()
elif what == "state":
    p = call("GET", "")
    print("nothing plays" if not p else f"playing {p['is_playing']} volume {p['device']['volume_percent']} repeat {p['repeat_state']}")
elif what == "start":
    for _ in range(20):
        at = next((d["id"] for d in call("GET", "/devices")["devices"] if d["name"] == rest[0]), None)
        if at: break
        time.sleep(1)
    else: sys.exit("no such device")
    call("PUT", f"/play?device_id={at}", {"context_uri": rest[1]}); time.sleep(1.5)
    call("PUT", f"/volume?volume_percent=5&device_id={at}")
    call("PUT", f"/repeat?state=context&device_id={at}")
elif what == "stop":
    for path in ["/repeat?state=off", *(f"/volume?volume_percent={v}" for v in rest), "/pause"]:
        try: call("PUT", path)
        except urllib.error.HTTPError as e: print(path.split("?")[0], e.code)
