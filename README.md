# Systol

An unofficial macOS client for Spotify, written in [Blood](https://github.com/anomalyco/blood).

Your playlists and albums fill the window with their covers. What plays sits in an island at the bottom, which opens on the lyrics, the next songs or the devices: press its icons, or pull it up. A press beside it closes it. The lyrics can also fill the screen. It also searches songs and controls play, seek, volume, shuffle, repeat, queue and likes. It plays on this Mac without the Spotify app, or on any other device where Spotify is open.

The look is that of [blood-lang.org](https://blood-lang.org): its red ink, its near-black, its dotted textures and its fonts. It follows the light or dark setting of macOS, also while Systol runs, and its **Reduce motion** setting: the island, the covers and the lyrics then arrive at once, and only fades stay. The site is only dark, so the light version is ours.

## Try it without an account

```sh
export PATH="$HOME/.blood/bin:$PATH"
blood build --dev -o ./systol
./systol --demo
```

The demo has invented songs and a pretend player. It uses no network.

## Install it

```sh
./install.sh
```

It builds Systol and puts it in the Applications folder, where Spotlight and Raycast find it. Run it again after a change, then quit and reopen Systol.

## Connect your account

You need Spotify Premium, and an app of your own in Spotify's dashboard:

1. Create an app at https://developer.spotify.com/dashboard.
2. Add the redirect address `http://127.0.0.1:43117/callback`.
3. Open Systol, paste the app's client ID and choose **Connect to Spotify**.

There is no client secret to copy: the sign-in uses PKCE. The client ID and the refresh token go to the macOS keychain, under `systol`. **Sign out** deletes the token from this Mac. To withdraw access altogether, remove the app on your Spotify account page.

Spotify ends a sign-in after 180 days. Systol then asks you to connect again. A dashboard app of this kind serves its owner and up to five other people.

## Play on this Mac

The sound comes from [Soloist](https://developer.spotify.com/documentation/soloist), Spotify's own player without a window. It needs an Apple Silicon Mac. Systol sets it up after the first sign-in:

1. Copy your key from https://developer.spotify.com/dashboard/soloist and paste it. Systol downloads Soloist from Spotify and checks that Spotify signed it.
2. Once only, open Spotify on this Mac, play a song and pick **Systol** in the list of devices. If the devices are greyed out, play another song first. The phone app may not show **Systol** before that. Soloist has no other way to sign in.

Soloist runs only while Systol is open. A build works for 90 days, and Systol then downloads the next one by itself. The program, your key and its sign-in are in `~/Library/Application Support/Systol`, its cache in `~/Library/Caches/Systol`. **Sign out** deletes the key and the sign-in.

## Lyrics

Spotify hands out no lyrics to other apps. Systol can look for them on [LRCLIB](https://lrclib.net), a free library, and asks you first. If you say yes, it sends LRCLIB the title, first artist, album and length of the song that plays, only while the lyrics are open, in the island or in full screen, and nothing about your account. **stop asking it**, under the lyrics, takes that back.

## Shortcuts

| Keys | Action |
|---|---|
| ⌘P | Play or pause |
| ⌘[ and ⌘] | Previous and next song |
| ⌘L | Like or unlike the song |
| ⌘K | Search |
| ⌘Y, ⌘U and ⌘D | Lyrics, next songs and devices |
| ⇧⌘Y | Lyrics in full screen, and back |
| ⌘↑ and ⌘↓ | Volume |
| Escape | Close the island, then leave the full-screen lyrics |

## Work on it

`blood check`, `blood test` and `blood lint`. `./systol --demo --shot out.png` saves the window as an image after three seconds and quits.

| File | Holds |
|---|---|
| `api.blood` | Spotify's JSON and the types the app uses |
| `auth.blood` | The browser sign-in |
| `session.blood` | Tokens, their renewal, and what each refusal means |
| `worker.blood` | Requests, in the background |
| `speaker.blood` | Soloist: its download, its key, and its start and stop |
| `app.blood` | The state and how each message changes it, with no I/O |
| `lyrics.blood` | LRCLIB: what is asked, and the lines that come back |
| `view.blood` | The window: covers, lists, sign-in |
| `isle.blood` | The island: what plays, volume, lyrics, next songs, devices. Also the full-screen lyrics |
| `parts.blood` | Buttons, covers and text that both use |
| `look.blood` | The colors, light and dark, and the fonts |
| `ink.blood` | The dotted ink, the hatching and the record, drawn once |
| `fonts/` | OpenMono and Anton, under the SIL Open Font License. They are built into the program. `openmono-kinky-400-no-gap.woff2` is the site's file with its line gap folded into the ascent and descent. All four name Latin as their script in a `meta` table: without one, macOS loads 3 MB of language data to find out |
| `mac.blood`, `mac.c` | What macOS tells the app: light or dark, window in view or not, full screen or not. Also the fonts, the pipe that wakes the window, moving it by its bar, and the pointer under see-through windows of other apps |
| `demo.blood` | The invented catalogue and player |
| `main.blood` | Threads, window, keychain |
| `install.sh`, `systol.icns` | The app in the Applications folder, and its icon |

Systol is not made or endorsed by Spotify.
