<img src="docs/icon.png" width="128" alt="">

# Systol

An unofficial macOS client for Spotify, written in [Blood](https://github.com/anomalyco/blood).

It opens on **Home**: your liked songs first, then the playlists, albums and songs you played last on any device, your songs of the month and some you liked a year ago. Your playlists and your albums each have a page of covers too. What plays sits in an island at the bottom, which opens on the lyrics, the next songs, the devices or your playlists: press its icons, or pull it up. A press beside it closes it. The lyrics can also fill the screen. The songs of a playlist and the liked songs can be filtered, and put in order by date added, title, artist or album. The artists and the album of a song open when you press their names, and so does the album when you press the title in the island. It also searches songs, albums and artists, and controls play, seek, volume, shuffle, repeat, queue and likes. The + of a song adds it to one of your playlists or to a new, private one, and the − in a playlist of your own takes it out. It plays on this Mac without the Spotify app, or on any other device where Spotify is open.

While a song plays, it takes 9.5 to 16 times less processor than Spotify's own app, depending on the session, and 7.1 times less memory: see the [benchmark](#benchmark).

The look is that of [blood-lang.org](https://blood-lang.org): its red ink, its near-black, its dotted textures and its fonts. It follows the light or dark setting of macOS, also while Systol runs, and its **Reduce motion** setting: the island, the covers and the lyrics then arrive at once, and only fades stay. The site is only dark, so the light version is ours.

![The first page with the liked songs and what was played last, and the island with the song that plays](docs/screenshot.png)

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

Soloist runs only while Systol is open. It stops after five minutes without music here, and **Systol** then leaves the list of devices in other Spotify apps. Play brings it back in about a second, and so does opening **Devices**, which closes by itself when the player stops. If Soloist stops by itself, Systol starts it again after 2, 10 and then 30 seconds, and the music goes on where it was.

A build works for 90 days. Systol gets the next one after 30, during such a pause, and checks each time that it is Soloist and that Spotify signed it. The program, your key and its sign-in are in `~/Library/Application Support/Systol`, its cache in `~/Library/Caches/Systol`. **Sign out** deletes the key and the sign-in, or says that it could not.

## Where you left off

Systol opens as loud as this Mac was, with the last song in its playlist or album, paused where it was. Spotify hears of it when you press Play, because it cannot load a song without playing it. Play pressed before this Mac is ready waits for it, a few seconds at most. So does a volume set that early. If Spotify itself still has a song, from this Mac or another device, that one shows instead. A list that Spotify has no name for, such as your liked songs, goes on with up to a hundred songs. All of this is in `last.json` in the same folder, and **Sign out** deletes the song from it.

**Home**, your playlists and your saved albums show at once too, as they were last time, while Systol asks Spotify for them again. The first fifty of each wall, what **Home** shows, which includes the songs you played last, and their covers are in `~/Library/Caches/Systol/walls`, a few MB at most. A cover goes when it is on none of them any more, and **Sign out** deletes them all.

## Home

What you played last comes from Spotify, which counts every device, and from what Systol itself sees play. Systol asks at the start, and again when you open **Home** more than ten minutes later. Your songs of the month are Spotify's own ranking of the last four weeks. Podcasts are in neither.

Spotify cannot search your liked songs by date, so Systol looks for those of a year ago page by page, about seven pages the first time, and then usually one a day. The row stays away when you liked fewer than three songs around that day.

A sign-in from before Systol had this page does not let it see what you played. **Home** then shows a button that asks Spotify for it once, in your browser. Until then it shows your liked songs, playlists and albums.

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
| ⌘F | Filter the open list |
| ⌘Y, ⌘U and ⌘D | Lyrics, next songs and devices |
| ⇧⌘Y | Lyrics in full screen, and back |
| ⌘↑ and ⌘↓ | Volume |
| Escape | Close the island, then leave the full-screen lyrics |

## Benchmark

![Bars of Systol against Spotify and Spotifast. The tables below hold the same numbers](docs/benchmark.png)

Medians, with the lowest and highest run and the number of runs. Measured on 28 December 2026 on a MacBook Pro with an M2 Pro and 16 GB, macOS 27.2.1, on power, with the window in sight and the sound muted. Systol 0.1.13, Spotify 1.3.14.3042 and Spotifast 0.19.0, as they are released, took turns in one session of 24 minutes.

**Next to Spotify's app.** Spotify's app plays by itself. Systol plays through Soloist, Spotify's player without a window.

| | Systol | Spotify | |
|---|---|---|---|
| Window on screen | 210 ms (200–383, n=8) | 450 ms (437–1025, n=8) | 2.1× less |
| Calm after | 2.70 s (1.15–3.25, n=8) | 6.63 s (6.46–8.43, n=8) | 2.5× less |
| Processor time to open | 1.14 s (1.00–1.18, n=8) | 8.07 s (7.20–8.86, n=8) | 7.1× less |
| Memory after opening | 97 MB (95–98, n=8) | 992 MB (967–1040, n=8) | 10× less |
| Processor, idle | 0.82 % (0.79–1.28, n=3) | 4.43 % (4.25–4.84, n=3) | 5.4× less |
| Memory, idle | 97 MB (96–98, n=3) | 846 MB (834–847, n=3) | 8.7× less |
| Processor, playing | 2.84 % (2.39–2.94, n=3) | 43.51 % (43.28–45.66, n=3) | 15× less |
| Memory, playing | 126 MB (113–131, n=3) | 891 MB (883–895, n=3) | 7.1× less |
| Power, playing | 3.7 mW (3.6–4.9, n=3) | 174.8 mW (170.1–199.3, n=3) | 47× less |

**Next to Spotifast.** Both use Soloist. Spotifast 0.19.0 also opens a sound output of its own.

| | Systol | Spotifast | |
|---|---|---|---|
| Window on screen | 210 ms (200–383, n=8) | 333 ms (323–1043, n=8) | tie |
| Calm after | 2.70 s (1.15–3.25, n=8) | 2.40 s (2.27–3.49, n=8) | tie |
| Processor time to open | 1.14 s (1.00–1.18, n=8) | 1.46 s (1.42–1.56, n=8) | 1.3× less |
| Memory after opening | 97 MB (95–98, n=8) | 217 MB (216–219, n=8) | 2.2× less |
| Processor, idle | 0.82 % (0.79–1.28, n=3) | 1.61 % (1.55–1.75, n=3) | 2.0× less |
| Memory, idle | 97 MB (96–98, n=3) | 188 MB (182–196, n=3) | 1.9× less |
| Processor, playing | 2.84 % (2.39–2.94, n=3) | 8.35 % (8.18–8.79, n=3) | 2.9× less |
| Memory, playing | 126 MB (113–131, n=3) | 203 MB (194–204, n=3) | 1.6× less |
| Power, playing | 3.7 mW (3.6–4.9, n=3) | 12.9 mW (12.3–15.1, n=3) | 3.5× less |

How to read it:

- **Only the last column claims anything.** It says tie, and the chart draws a full gray bar, when one median lies inside the other app's range, or when the two are closer than 5 %.
- **Take the ratios as rough.** The same Spotify took 45 % of a core while playing on 25 December, 28 % in the session before this one and 44 % here, and we do not know why. That moves the ratio between 9.5× and 16×, while Systol stayed between 2.2 and 3.0 %.
- **Memory** is what 0.1.13 changes. An hour before, 0.1.12 took 118 MB idle and 162 MB while playing on this Mac. Here it is 97 and 126 MB.
- **The window and the calm after opening** are ties with Spotifast. The first launch of each app was the slowest, and Systol's took 383 ms, more than Spotifast's median. The other seven took 200 to 213 ms, against 323 to 347 ms. How long until calm depends on how fast Soloist signs in.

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
| `home.blood` | What **Home** shows: what was played last, and the search for the songs of a year ago |
| `home_state.blood` | When **Home** asks for it, and what a press there plays |
| `view.blood` | The window: covers, lists, sign-in |
| `home_view.blood` | The page **Home** |
| `isle.blood` | The island: what plays, volume, lyrics, next songs, devices. Also the full-screen lyrics |
| `parts.blood` | Buttons, covers and text that both use |
| `look.blood` | The colors, light and dark, and the fonts |
| `ink.blood` | The dotted ink, the hatching and the record, drawn once |
| `fonts/` | OpenMono and Anton, under the SIL Open Font License. They are built into the program. `openmono-kinky-400-no-gap.woff2` is the site's file with its line gap folded into the ascent and descent. All four name Latin as their script in a `meta` table: without one, macOS loads 3 MB of language data to find out |
| `mac.blood`, `mac.c` | What macOS tells the app: light or dark, window in view or not, full screen or not. Also the fonts, the pipe that wakes the window, moving it by its bar, and the pointer under see-through windows of other apps |
| `bars.c` | The bars that move beside the song that plays, in layers of macOS over the window |
| `demo.blood` | The invented catalogue and player |
| `keychain.blood` | The saved sign-in |
| `cache.blood` | **Home** and the walls with their covers, for the next start |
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
