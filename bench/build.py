"""Builds Systol for a measurement: build.py SOURCE NAME [alone]

SOURCE is a checkout of Systol. NAME, such as systol-now, becomes the program and its own keychain entry, so
the Systol you use is left alone. `alone` never starts Soloist, the player. Sign the build in once with
`./NAME --connect CLIENT_ID`: it prints the page to open instead of opening it.
"""
import pathlib, shutil, subprocess, sys
source, name, alone = pathlib.Path(sys.argv[1]), sys.argv[2], "alone" in sys.argv[3:]
here = pathlib.Path(__file__).resolve().parent
work = here / "build" / name
shutil.rmtree(work, ignore_errors=True)
work.mkdir(parents=True)
for f in source.glob("*.blood"):
    if not f.name.endswith("_tests.blood"): shutil.copy(f, work)
for f in ("package.lock", "mac.c"): shutil.copy(source / f, work)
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
if alone: change("app.blood", "            if !s.demo { s.errands.push(.Speaker { order: .Start }) }\n", "")
sys.exit(subprocess.run(["blood", "build", "--release", "-o", here / name], cwd=work).returncode)
