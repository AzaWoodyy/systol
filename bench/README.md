# Benchmark

What the numbers in the [README](../README.md#benchmark) are made of. `results/` holds every run they use, one line each, all from one session: replace its file when you measure again. The first line says when it was measured and what the names mean.

| Metric | What it is |
|---|---|
| Window on screen | From the start of the program to its first window |
| Calm after | From the start to the first moment after which a whole second costs less than 5 % of a core |
| Processor time to open | Spent in the first 10 seconds |
| Memory after opening | 10 seconds after the start |
| Idle, playing | Over 30 seconds, 30 seconds after the start, window in sight |

Every number covers all the processes of the app. 100 % of the processor is one core. `bench.swift` reads the counters macOS keeps for each process and the place of the windows, no pixels and no titles. The apps run one at a time, and each round starts with another one.

## Run it again

You need Spotify Premium and a dashboard app of your own, as in the README. Run this in `bench/`:

```sh
swiftc -O bench.swift -o bench && swiftc -O audio.swift -o audio
python3 build.py .. systol-now           # and `systol-alone alone`, or another checkout instead of `..`
./systol-now --connect YOUR_CLIENT_ID    # open the page it prints, say yes, then quit it
./run.sh launches 8 new.txt Systol=./systol-now Other=/Applications/Other.app/Contents/MacOS/Other
./run.sh idle 3 new.txt Systol=./systol-now
```

This program has no app around it, so macOS does not give it the memory setting of the installed app. For the numbers of the installed one, measure `/Applications/Systol.app/Contents/MacOS/systol`.

To play, sign in once more for `play.py`, mute the Mac, and note what it says so you can put it back:

```sh
export SPOTIFY_CLIENT_ID=YOUR_CLIENT_ID DEVICE="Systol (NAME OF YOUR MAC)" ALBUM=spotify:album:AN_ALBUM
python3 play.py login && python3 play.py state
./run.sh play 3 new.txt Systol=./systol-now
rm token.json
```

Each app plays on a device of its own name, so to compare several, call `run.sh play 1` once per app and round with its `DEVICE`, and change the order every round. Every line then says round 1, which the report does not read. The names are in the device list of any Spotify app.

A signed-in build uses the request quota of your developer account, which all your dashboard apps share. To try something that needs no real music, build with `fake` instead. That build needs no account and talks to `fake.py`, a pretend Spotify on this Mac that counts the requests:

```sh
python3 build.py .. systol-fake fake
python3 fake.py &                        # or `fake.py limit 0 7200`, a quota that is used up for two hours
./systol-fake
curl http://127.0.0.1:43118/counts
```

`python3 report.py results chart.html` prints the tables and draws the chart from `results/`.

Watch what the other app does, too. One that ran out of Spotify's request quota opens an empty window and looks fast. Such runs are not in `results/`.
