# Sillon

An unofficial macOS client for Spotify, written in [Blood](https://github.com/anomalyco/blood).

It shows your liked songs, saved albums and playlists, searches songs, and controls playback: play, seek, volume, shuffle, repeat, queue, likes and the device that plays. It plays on this Mac without the Spotify app, or on any other device where Spotify is open.

The look is that of [blood-lang.org](https://blood-lang.org): its red ink, its near-black, its dotted textures and its fonts. It follows the light or dark setting of macOS, also while Sillon runs. The site is only dark, so the light version is ours.

## Try it without an account

```sh
export PATH="$HOME/.blood/bin:$PATH"
blood build --dev -o ./sillon
./sillon --demo
```

The demo has invented songs and a pretend player. It uses no network.

## Connect your account

You need Spotify Premium, and an app of your own in Spotify's dashboard:

1. Create an app at https://developer.spotify.com/dashboard.
2. Add the redirect address `http://127.0.0.1:43117/callback`.
3. Run `./sillon`, paste the app's client ID and choose **Connect to Spotify**.

There is no client secret to copy: the sign-in uses PKCE. The client ID and the refresh token go to the macOS keychain, under `sillon`. **Sign out** deletes the token from this Mac. To withdraw access altogether, remove the app on your Spotify account page.

Spotify ends a sign-in after 180 days. Sillon then asks you to connect again. A dashboard app of this kind serves its owner and up to five other people.

## Play on this Mac

The sound comes from [Soloist](https://developer.spotify.com/documentation/soloist), Spotify's own player without a window. It needs an Apple Silicon Mac. Sillon sets it up after the first sign-in:

1. Copy your key from https://developer.spotify.com/dashboard/soloist and paste it. Sillon downloads Soloist from Spotify and checks that Spotify signed it.
2. Once only, open Spotify on this Mac, play a song and pick **Sillon** in the list of devices. If the devices are greyed out, play another song first. The phone app may not show **Sillon** before that. Soloist has no other way to sign in.

Soloist runs only while Sillon is open. A build works for 90 days, and Sillon then downloads the next one by itself. The program, your key and its sign-in are in `~/Library/Application Support/Sillon`, its cache in `~/Library/Caches/Sillon`. **Sign out** deletes the key and the sign-in.

## Shortcuts

| Keys | Action |
|---|---|
| ⌘P | Play or pause |
| ⌘[ and ⌘] | Previous and next song |
| ⌘L | Like or unlike the song |
| ⌘K | Search |

## Work on it

`blood check`, `blood test` and `blood lint`. `./sillon --demo --shot out.png` saves the window as an image after three seconds and quits.

| File | Holds |
|---|---|
| `api.blood` | Spotify's JSON and the types the app uses |
| `auth.blood` | The browser sign-in |
| `session.blood` | Tokens, their renewal, and what each refusal means |
| `worker.blood` | Requests, in the background |
| `speaker.blood` | Soloist: its download, its key, and its start and stop |
| `app.blood` | The state and how each message changes it, with no I/O |
| `view.blood` | The window |
| `look.blood` | The colors, light and dark, and the fonts |
| `ink.blood` | The dotted ink, the hatching and the record, drawn once |
| `fonts/` | OpenMono and Anton, under the SIL Open Font License. They are built into the program. `openmono-kinky-400-no-gap.woff2` is the site's file with its line gap folded into the ascent and descent |
| `mac.blood`, `mac.c` | What macOS tells the app: light or dark, window in view or not. Also the fonts, and the pipe that wakes the window |
| `demo.blood` | The invented catalogue and player |
| `main.blood` | Threads, window, keychain |

Sillon is not made or endorsed by Spotify.
