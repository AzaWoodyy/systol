<img src="docs/icon.png" width="128" alt="">

# Systol

An unofficial macOS client for Spotify, written in [Blood](https://github.com/anomalyco/blood).

Your playlists and albums fill the window with their covers. What plays sits in an island at the bottom, which opens on the lyrics, the next songs, the devices or your playlists: press its icons, or pull it up. A press beside it closes it. The lyrics can also fill the screen. It also searches songs, albums and artists, and controls play, seek, volume, shuffle, repeat, queue and likes. The + of a song adds it to one of your playlists or to a new, private one, and the − in a playlist of your own takes it out. It plays on this Mac without the Spotify app, or on any other device where Spotify is open.

While a song plays, it takes 16 times less processor and 6.5 times less memory than Spotify's own app: see the [benchmark](#benchmark).

The look is that of [blood-lang.org](https://blood-lang.org): its red ink, its near-black, its dotted textures and its fonts. It follows the light or dark setting of macOS, also while Systol runs, and its **Reduce motion** setting: the island, the covers and the lyrics then arrive at once, and only fades stay. The site is only dark, so the light version is ours.

![The playlists as a wall of covers, and the island with the song that plays](docs/screenshot.png)

*The demo, with invented songs.*

## Install

It needs a Mac with Apple silicon and macOS 15 or later.

```sh
curl -fL https://github.com/AzaWoodyy/systol/releases/latest/download/Systol.zip -o /tmp/Systol.zip
ditto -xk /tmp/Systol.zip /Applications
open /Applications/Systol.app
```

Quit Systol before you update it the same way. The app is not notarized by Apple: if you download it with a browser instead, macOS blocks it until you allow it in System Settings > Privacy & Security.

To try it without an account, run `/Applications/Systol.app/Contents/MacOS/systol --demo`. The demo has invented songs and a pretend player. It uses no network.

Then [connect your account](#connect-your-account), or build Systol yourself.

## Build it yourself

You need [Blood](https://github.com/anomalyco/blood). Systol is built with **Blood 0.0.25**, which `package.blood` pins. A newer Blood may refuse that version as too old. If it does, run `blood toolchain install 0.0.25`, then `export BLOOD_TOOLCHAIN=0.0.25`.

```sh
curl -fsSLO https://github.com/anomalyco/blood/raw/HEAD/tools/install/install.sh && sh install.sh
export PATH="$HOME/.blood/bin:$PATH"
```

Then, in a clone of this repository:

```sh
./install.sh
```

It builds Systol and puts it in the Applications folder, where Spotlight and Raycast find it. Run it again after a change, then quit and reopen Systol.

## Connect your account

You need Spotify Premium, and an app of your own in Spotify's dashboard:

1. Create an app at https://developer.spotify.com/dashboard.
2. Add the redirect address `http://127.0.0.1:43117/callback`.
3. Open Systol, paste the app's client ID and choose **Connect to Spotify**.

There is no client secret to copy: the sign-in uses PKCE. The client ID and the refresh token go to the macOS keychain, under `systol`, through Apple's `security` program. That way macOS does not ask for your password after each update of Systol. It also means that another program running under your account could read them there without a question. **Sign out** deletes the token from this Mac. To withdraw access altogether, remove the app on your Spotify account page.

Spotify ends a sign-in after 180 days. Systol then asks you to connect again. A dashboard app of this kind serves its owner and up to five other people.

Spotify limits how many requests a developer account may send, over all its dashboard apps together, and does not say how many. When it refuses, Systol says when it will be back, sends nothing until then, and carries on by itself. To stay under the limit it asks what is playing every 5 to 20 seconds during a song and every 15 to 60 seconds otherwise. A change made on another device can take that long to show, or shows at once when you come back to the window. While this Mac plays, Systol asks only once a minute, because the player here tells it what changes.

## Play on this Mac

The sound comes from [Soloist](https://developer.spotify.com/documentation/soloist), Spotify's own player without a window. It needs an Apple Silicon Mac. Systol sets it up after the first sign-in:

1. Copy your key from https://developer.spotify.com/dashboard/soloist and paste it. Systol downloads Soloist from Spotify and checks that Spotify signed it.
2. Once only, open Spotify on this Mac, play a song and pick **Systol** in the list of devices. If the devices are greyed out, play another song first. The phone app may not show **Systol** before that. Soloist has no other way to sign in.

Play, pause, next, previous, the place in the song, the volume, shuffle, repeat and **Add to queue** then go straight to Soloist, over a connection that stays on this Mac. They do not count toward Spotify's limit, and they work while Spotify refuses more requests. To start a song from a list, Systol still asks Spotify. Soloist's connection has no password: while Systol is open, another program on this Mac could use it to control the music and to see what plays. It listens on `127.0.0.1` only, on a port that changes with each start, so other computers cannot reach it.

Soloist runs only while Systol is open. It stops after five minutes without music here, and **Systol** then leaves the list of devices in other Spotify apps. Play brings it back in about a second, and so does opening **Devices**. If Soloist stops by itself, Systol starts it again after 2, 10 and then 30 seconds, and the music goes on where it was.

A build works for 90 days. Systol gets the next one after 30, during such a pause, and checks each time that it is Soloist and that Spotify signed it. The program, your key and its sign-in are in `~/Library/Application Support/Systol`, its cache in `~/Library/Caches/Systol`. **Sign out** deletes the key and the sign-in, or says that it could not.

## Where you left off

Systol opens as loud as this Mac was, with the last song in its playlist or album, paused where it was. Spotify hears of it when you press Play, because it cannot load a song without playing it. Play pressed before this Mac is ready waits for it, a few seconds at most. So does a volume set that early. If Spotify itself still has a song, from this Mac or another device, that one shows instead. A list that Spotify has no name for, such as your liked songs, goes on with up to a hundred songs. All of this is in `last.json` in the same folder, and **Sign out** deletes the song from it.

## Lyrics

Lyrics are off until you turn them on. Spotify hands out none to other apps, so Systol can look for them on [LRCLIB](https://lrclib.net), a free library, and asks you first. If you say yes, it sends LRCLIB the title, first artist, album and length of the song that plays, only while the lyrics are open, in the island or in full screen, and nothing about your account. **stop asking it**, under the lyrics, takes that back.

## Shortcuts

| Keys | Action |
|---|---|
| Media keys ⏮ ⏯ ⏭ | Previous song, play or pause, next song. They also work while another app is in front. Control Center shows the song with its cover, and moves to another place in it |
| ⌘P | Play or pause |
| ⌘[ and ⌘] | Previous and next song |
| ⌘L | Like or unlike the song |
| ⌘K | Search |
| ⌘Y, ⌘U and ⌘D | Lyrics, next songs and devices |
| ⇧⌘Y | Lyrics in full screen, and back |
| ⌘↑ and ⌘↓ | Volume |
| Escape | Close the island, then leave the full-screen lyrics |

## Benchmark

![Bars of Systol against Spotify, Spotifast and an earlier Systol. The tables below hold the same numbers](docs/benchmark.png)

Medians, with the lowest and highest run and the number of runs. Measured on 25 December 2026 on a MacBook Pro with an M2 Pro and 16 GB, macOS 27.2.1, on power, with the window in sight and the sound muted. Systol 0.1.0 at `9b61c45` (`5f9a4fb` next to Spotify's app), the earlier Systol at `93b5edb`, Spotifast 0.18.0, Spotify 1.3.14.3042.

**Next to Spotify's app.** Both with their player, in the same hour. Systol was a few fixes older here than below.

| | Systol | Spotify | |
|---|---|---|---|
| Window on screen | 210 ms (198–217, n=8) | 452 ms (424–485, n=8) | 2.1× less |
| Calm after | 1.60 s (0.99–2.50, n=8) | 5.96 s (4.65–7.00, n=8) | 3.7× less |
| Processor time to open | 0.93 s (0.81–1.04, n=8) | 7.30 s (7.00–8.35, n=8) | 7.9× less |
| Memory after opening | 118 MB (117–132, n=8) | 984 MB (968–1043, n=8) | 8.3× less |
| Processor, idle | 0.87 % (0.82–2.71, n=3) | 4.55 % (3.94–4.58, n=3) | 5.2× less |
| Memory, idle | 113 MB (111–114, n=3) | 848 MB (827–868, n=3) | 7.5× less |
| Processor, playing | 2.88 % (2.85–2.99, n=3) | 45.16 % (45.02–46.09, n=3) | 16× less |
| Memory, playing | 138 MB (136–139, n=3) | 906 MB (895–912, n=3) | 6.5× less |
| Power, playing | 3.3 mW (3.3–3.4, n=3) | 186.5 mW (182.4–189.9, n=3) | 57× less |

**Next to Spotifast.** Opening and idle: neither app had its player. Playing: both had it, but Spotifast was measured a day earlier, on 24 December.

| | Systol | Spotifast | |
|---|---|---|---|
| Window on screen | 214 ms (207–217, n=8) | 331 ms (323–357, n=8) | 1.5× less |
| Calm after | 1.40 s (1.34–1.45, n=8) | 1.57 s (1.41–1.70, n=8) | tie |
| Processor time to open | 0.75 s (0.64–0.81, n=8) | 0.95 s (0.93–1.02, n=8) | 1.3× less |
| Memory after opening | 85 MB (84–86, n=8) | 172 MB (169–173, n=8) | 2.0× less |
| Processor, idle | 0.11 % (0.11–0.11, n=3) | 0.52 % (0.49–0.55, n=3) | 4.7× less |
| Memory, idle | 87 MB (87–87, n=3) | 157 MB (155–173, n=3) | 1.8× less |
| Processor, playing | 2.16 % (2.15–2.17, n=3) | 5.51 % (5.45–5.58, n=3) | 2.6× less |
| Memory, playing | 119 MB (117–120, n=3) | 200 MB (200–204, n=3) | 1.7× less |
| Power, playing | 2.1 mW (2.1–2.3, n=3) | 8.9 mW (8.7–9.3, n=3) | 4.2× less |

**Next to an earlier Systol.** Both with the player. The sound comes from Spotify's Soloist, which takes nearly all of the processor time while playing.

| | Systol | Earlier | |
|---|---|---|---|
| Window on screen | 210 ms (187–227, n=8) | 244 ms (237–252, n=8) | 1.2× less |
| Calm after | 1.40 s (1.09–1.51, n=8) | 2.00 s (1.77–2.21, n=8) | 1.4× less |
| Processor time to open | 0.96 s (0.83–1.01, n=8) | 1.06 s (0.89–1.15, n=8) | tie |
| Memory after opening | 111 MB (107–112, n=8) | 124 MB (119–126, n=8) | 1.1× less |
| Processor, idle | 0.74 % (0.67–1.25, n=3) | 0.70 % (0.67–0.73, n=3) | tie |
| Memory, idle | 108 MB (107–108, n=3) | 121 MB (120–124, n=3) | 1.1× less |
| Processor, playing | 2.16 % (2.15–2.17, n=3) | 2.15 % (2.09–2.17, n=3) | tie |
| Memory, playing | 119 MB (117–120, n=3) | 133 MB (130–135, n=3) | 1.1× less |
| Power, playing | 2.1 mW (2.1–2.3, n=3) | 2.2 mW (2.0–2.3, n=3) | tie |

How to read it:

- **Only the last column claims anything.** It says tie, and the chart draws a full gray bar, when one median lies inside the other app's range, or when the two are closer than what a session moves by itself.
- **Spotifast was not measured in the same session.** Its quota at Spotify had run out by then. Its opening and idle numbers are one to two hours older, its playing numbers a day older. The same earlier Systol moved by up to 17 % and 41 % between two sessions, so take the ratios while playing as rough.
- **Playing costs the processor what it did before.** Only the memory went down.
- **Calm after opening** is a tie with Spotifast. With the player it also depends on how fast Soloist signs in.

The tools and every run used here are in [`bench/`](bench/README.md).

## Work on it

`blood check`, `blood test` and `blood lint`. `blood build --dev -o ./systol` makes a program to try, and `./systol --demo --shot out.png` saves its window as an image after three seconds and quits.

A release is what `./install.sh` puts in the Applications folder, zipped with `ditto -c -k --norsrc --noextattr --keepParent /Applications/Systol.app Systol.zip`.

| File | Holds |
|---|---|
| `api.blood` | Spotify's JSON and the types the app uses |
| `auth.blood` | The browser sign-in |
| `session.blood` | Tokens, their renewal, and what each refusal means |
| `worker.blood` | Requests, in the background |
| `speaker.blood` | Soloist: its download, its key, and its start and stop |
| `socket.blood` | The connection to Soloist: what it tells, and the commands it takes |
| `app.blood` | The state and how each message changes it, with no I/O |
| `lyrics.blood` | LRCLIB: what is asked, and the lines that come back |
| `view.blood` | The window: covers, lists, sign-in |
| `isle.blood` | The island: what plays, volume, lyrics, next songs, devices. Also the full-screen lyrics |
| `parts.blood` | Buttons, covers and text that both use |
| `look.blood` | The colors, light and dark, and the fonts |
| `ink.blood` | The dotted ink, the hatching and the record, drawn once |
| `fonts/` | OpenMono and Anton, under the SIL Open Font License. They are built into the program. `openmono-kinky-400-no-gap.woff2` is the site's file with its line gap folded into the ascent and descent. All four name Latin as their script in a `meta` table: without one, macOS loads 3 MB of language data to find out |
| `mac.blood`, `mac.c` | What macOS tells the app: light or dark, window in view or not, full screen or not. Also the fonts, the pipe that wakes the window, moving it by its bar, and the pointer under see-through windows of other apps |
| `bars.c` | The bars that move beside the song that plays, in layers of macOS over the window |
| `demo.blood` | The invented catalogue and player |
| `keychain.blood` | The saved sign-in |
| `last.blood` | The volume and the song for the next start |
| `main.blood` | Threads and window |
| `install.sh`, `systol.icns` | The app in the Applications folder, and its icon |
| `design/icon.svg` | The drawing of the icon. `systol.icns` has no 16 or 32 px version of it: macOS puts a grey frame around those |
| `bench/`, `docs/` | The benchmark with its results, and the pictures of this page |

## License

[MIT](LICENSE). The fonts keep their own license, the SIL Open Font License: [OpenMono](fonts/OpenMono-OFL.txt) and [Anton](fonts/anton-OFL.txt).

## Spotify

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/spotify-white.svg">
  <img src="docs/spotify-black.svg" width="140" alt="Spotify">
</picture>

The music, the covers and the names of songs, albums and artists come from Spotify. Its name and logo are its trademarks, and the MIT license does not cover them. Systol is not made or endorsed by Spotify.
