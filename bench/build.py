"""Builds Systol for a measurement: build.py SOURCE NAME [alone|fake]

SOURCE is a checkout of Systol. NAME, such as systol-now, becomes the program, its own keychain entry and the
folders of its saved song and walls, so the Systol you use is left alone. Lyrics are off in it until you turn them on.
`alone` never starts Soloist, the player: the others share its program and key with the Systol you use. Sign the
build in once with `./NAME --connect CLIENT_ID`: it prints the page to open instead of opening it.

`fake` is `alone` and talks to fake.py instead of Spotify: no account, no sign-in, and nothing off your quota.
"""
import pathlib, shutil, subprocess, sys
source, name, fake = pathlib.Path(sys.argv[1]), sys.argv[2], "fake" in sys.argv[3:]
alone = fake or "alone" in sys.argv[3:]
here = pathlib.Path(__file__).resolve().parent
work = here / "build" / name
shutil.rmtree(work, ignore_errors=True)
work.mkdir(parents=True)
for f in source.glob("*.blood"):
    if f.is_file() and not f.name.endswith("_tests.blood"): shutil.copy(f, work)
for f in ("package.lock", "mac.c", "bars.c"): shutil.copy(source / f, work)
shutil.copytree(source / "fonts", work / "fonts")

def change(file, old, new):
    text = (work / file).read_text()
    assert text.count(old) == 1, (file, old)
    (work / file).write_text(text.replace(old, new))

change("main.blood", 'priv const KEYCHAIN: str = "systol"', f'priv const KEYCHAIN: str = "{name}"')
change("main.blood", "            let opened_ms", """            let args = std.os.args()
            for i in 0..args.len() {
                if args[i] != "--connect" { continue }
                s.client_id = args.get_cloned(i + 1) ?? ""
                s.account = .Waiting
                s.ask(.SignIn { client_id: s.client_id.clone() })
            }
            let opened_ms""")
change("main.blood", "(try ui.desktop.Host.open_url(url)).is_err()", '{ std.sys.Stdio.eprintln("Open $url"); false }')
change("main.blood", "Application Support/Systol", f"Application Support/{name}")
# Up to 0.1.14 there are no walls to keep apart.
if "Library/Caches/Systol" in (work / "main.blood").read_text(): change("main.blood", "Library/Caches/Systol", f"Library/Caches/{name}")
if alone: change("app.blood", "            if !s.demo { s.errands.push(.Speaker { order: .Start }) }\n", "")
if fake:
    change("api.blood", "https://api.spotify.com/v1", "http://127.0.0.1:43118/v1")
    change("auth.blood", "https://accounts.spotify.com/api/token", "http://127.0.0.1:43118/api/token")
    # The toolkit talks neither without TLS nor to this Mac unless told so.
    change("main.blood", "mac.Bell, http.Client.Host,", "mac.Bell, std.sys.Host, std.tasks.PoolTasks, http.DnsLookup, http.Client.Reactor(http.ClientReactorConfig.default().with_allow_http(true).with_allow_private_ips(true)),")
    change("main.blood", 'else { recall() }', 'else { keychain.SignIn { client_id: "pretend", refresh: "pretend" } }')
sys.exit(subprocess.run(["blood", "build", "--release", "-o", here / name], cwd=work).returncode)
