<img src="icon/blood-discord.svg" width="128" alt="A game controller dripping with blood">

# Blood Discord

A small native Discord client for Linux, written in [Blood](https://github.com/anomalyco/blood).
No Electron, no built-in browser.

> **Fair warning: this is really shitty.** It is a hobby and learning project, it can do a fraction of
> what Discord can, and it will break. If you need something that works, use the official app.

> **Unofficial.** Not made, approved or supported by Discord, and not connected to Discord Inc.

It logs in with **a bot that you make yourself**, not with your normal account. That means: you can
read, write and join voice calls on servers the bot was added to, and exchange direct messages with
people there. Your own friends list, conversations and calls outside of servers are not in it.

## Technical details

| | |
|---|---|
| Memory on the login page | 159 MB (76 MB) |
| Memory logged in, one channel open with 50 messages and 27 pictures | 173 MB (88 MB) |
| Graphics memory | 218 MB |
| Processor | 0 % on the login page, about 1 % of one core while switching between channels |
| Size of the program | 7.5 MB, plus 29 MB of libraries and a font |
| Code | about 7,400 lines of Blood with tests, and 500 lines of C |
| Window | Wayland, drawn with Vulkan (wgpu-native) |
| Sound | PipeWire and Opus |
| Encryption in calls | libdave, Discord's own library for end-to-end encryption |

Measured on 2027-01-02 with a made-up server, on Fedora 45 with KDE, a Ryzen 5 5600 and an RTX 5070.
It was one short measurement: other computers will differ, and memory grows with every picture you
load. Calls were not measured. The first number counts everything the app uses, also what it shares with
other programs. The one in brackets counts only its part of the shared memory. The very first start
after building the app needs about 70 MB more, because the graphics driver prepares itself then.

## Disclaimers

- **No guarantee.** Use it at your own risk. See `LICENSE`.
- **Don't log in with your normal account.** Discord forbids user accounts in unofficial apps and can
  ban them. The app can do it, but in our test Discord ended the login after about 3 seconds.
- **Keep your bot's token secret.** Whoever has it controls the bot. If it gets out, click **Reset
  Token** in the developer portal.
- **Tell people** that the bot is you, and that it can read messages and listen in calls. Add it only
  to servers where that is fine.
- **Not checked by security experts.** Parts of it use young libraries, see "Encryption" below.
- **Tested on one computer only**, the one above. Other distributions, desktops and graphics cards may not work.
- **Blood is very new** and changes quickly. Other versions than the one below probably won't build this.
- "Discord" is a trademark of Discord Inc. The name is used here only to say what the app connects to.
  The look follows Discord's, but the icons are our own, also the app's, and its logo and font are not included.

## What it is built with

- **Blood version:** 0.0.30 (pinned in `package.blood`)
- **Graphics library:** wgpu-native v29.0.1.1, in `vendor/wgpu-native`, from
  https://github.com/gfx-rs/wgpu-native/releases/tag/v29.0.1.1
  (`wgpu-linux-x86_64-release.zip`, SHA-256
  `95a4d90c071005a98d03eab348beaa6b07e16eb00d1dcdb9f8348f75eb97ec5a`)
- **Emoji font:** Noto Color Emoji (SIL Open Font License 1.1), in `vendor/noto-emoji`, from
  https://github.com/googlefonts/noto-emoji (`2D/fonts/NotoColorEmoji.ttf`, SHA-256
  `15671215ab769fdc7162a045d56fd7d7e477c51b04e6b3c761d914d8fdd6cc44`). Blood can't draw the one
  that comes with Fedora. Only this app uses it.
- **Fedora packages to build it:** clang, lld, wayland-devel, libxcb-devel, libxkbcommon-devel,
  freetype-devel, harfbuzz-devel, fontconfig-devel, pipewire-devel, opus-devel
- **Fedora packages to run it:** libsecret (`secret-tool`, for KWallet), libnotify (`notify-send`),
  xdg-utils (`xdg-open`), and a graphics driver with Vulkan

## Build and run

There is no finished program to download; you build it yourself. This was only tried on the computer
above, so a package may be missing from the lists.

1. Install the packages:

       sudo dnf install clang lld wayland-devel libxcb-devel libxkbcommon-devel freetype-devel \
           harfbuzz-devel fontconfig-devel pipewire-devel opus-devel libsecret libnotify xdg-utils

2. Install Blood **0.0.30** from https://github.com/anomalyco/blood/releases/tag/v0.0.30. The build
   script looks for it in `~/.blood/bin`.
3. In the project folder, build and start the app:

       ./build.sh
       ./blood_discord

4. If you like, add it to the app menu, with its icon (`./install-icon.sh remove` undoes it):

       ./install-icon.sh

Without a login it opens the login page. Its guide explains how to make a bot that belongs to you,
with your name and picture, and how to log in with it. Discord allows that. The token is stored in
KWallet and never shown, and only text that looks like a token is taken from the clipboard.

A bot only sees servers it was added to. The green plus on the left helps with that: it
opens Discord in the browser if you manage the server, or copies a link for someone who does.

Direct messages: people on those servers can write to the bot, and you can write to them first. Click
a name in a server's chat or in a voice channel, or search above the conversations (it looks through
at most 10 servers). With **Server Members Intent** switched on for the bot, the search compares all
names. Without it, Discord only compares the start of the account name and the nickname. Discord gives bots no list of their
conversations, so the app keeps one in `chats.json` next to the program. It holds names and
pictures' addresses, but no messages. After a login it asks about the 20 newest ones, to mark what
came in while it was closed. If someone writes to the bot for the first time while the app is closed,
it only shows up with their next message.

At the next start it logs in by itself. The gear at the bottom left, then **Log Out**, goes back to the login page.
The bot's token stays in KWallet.

**User accounts** are possible, but not recommended: Discord forbids them in unofficial apps and can
ban them. In our test, Discord ended the login after about 3 seconds. Logging out removes that token
from KWallet. From a terminal:

    secret-tool clear app blood-discord kind user-token

The app tells Discord that it is "blood_discord" and doesn't pretend to be an official app. If
Discord asks for a captcha or wants the account confirmed, it stops sending anything and says so.

Write at the bottom, Enter sends. With a user account the app shows all conversations, unread marks,
and respects muted channels and blocked people. Channels you look at are marked as read. A bot gets no
list of conversations (see above).

Notifications come for direct messages and mentions, and for all messages on servers that are set
to "All Messages", unless you are looking at that channel. They use Fedora's `notify-send`.

If the connection drops, it tries again after 5 seconds, then 10, 20 and so on up to 5 minutes.
With a wrong token it goes back to the login page and says so.

Click a picture to see it large. Only then the app loads the large version, and it forgets it again
when you close the picture.

Click a voice channel: the app shows who is in there and asks whether you really want to join. The
box at the bottom left shows the call. Its buttons, also below the people in the call, are **Mute**,
**Deafen** and **Leave**. Mute really stops the microphone, so the desktop no longer shows it as in
use. The settings choose microphone and speakers; the choice is saved in `settings.json` next to the
program. The microphone is open all the time during a call; there is no push-to-talk.

If a call breaks off, it joins again by itself, up to 6 times in a row with growing pauses. After a
call, its packet counters are printed in the terminal.

Exit code 0 means it closed normally, 2 means the window could not open.
If you move the project folder, run `./build.sh` again: the program remembers
where the graphics library is.

Known gaps:

- Some scripts (for example Japanese and Arabic) show as boxes. Blood's text drawing on Linux
  uses only one spare font.
- The text field has one line. Bold, links and so on show as typed, and text can't be selected.
- No sending of files, no reactions, forums or threads. Moving pictures stand still.
- No stage channels, video, screen sharing, or volume per person. No noise suppression.
- No calls in direct messages.
- Mentions of a role don't count as mentions. No list of friends.
- There is no official description of what Discord sends to user accounts. This app follows
  https://docs.discord.food, which volunteers write.

## Voice test (stage 2)

Uses an official bot, never a user account.

1. On https://discord.com/developers/applications choose **New Application**, then on
   the **Bot** page **Reset Token** and copy it. The voice test needs no "Privileged Gateway Intents".
2. On the **OAuth2** page, in the URL generator, tick **bot**, then **View Channels**,
   **Connect** and **Speak**. Open the link at the bottom and add the bot to your server.
3. Store the token in KWallet (it asks for it and shows nothing while you paste):

       secret-tool store --label="Blood Discord test bot" app blood-discord kind bot-token

   Remove it again:

       secret-tool clear app blood-discord kind bot-token

4. Run it, then join a voice channel in the official Discord app:

       ./blood_discord_voice_test         the bot repeats what you say
       ./blood_discord_voice_test live    the bot is your microphone and speakers (headphones!)

Tested on 2027-01-01 in real calls: joining, hearing and speaking work in both modes.

In two calls, about 50 packets (one second of sound) could not be decrypted (libdave code 1), after
the key was there. Probably that is sound the other app sent without end-to-end encryption while the
encryption was starting, which we never play. It is counted separately now, to confirm this.

## Encryption

`vendor/libdave` is Discord's own encryption library, libdave v1.3.0, from
https://github.com/discord/libdave/releases/tag/v1.3.0/cpp
(`libdave-Linux-X64-boringssl.zip`, SHA-256
`096e2b4cb64f4c9a5551b954ff717a89db7c5fe94e901860c339dd98d6f2c15d`).

Discord has two encryptions for the way to its servers. AES-256 is used where possible (from AWS-LC).
The other one, XChaCha20, comes from Blood's own library, which has not been audited by experts.
It gives the same results as libsodium. The sound inside is encrypted by libdave either way.

## Licenses

This project's own code is under the MIT license, see `LICENSE`. These parts come from others:

| Part | License | Text |
|---|---|---|
| libdave (Discord) | MIT | `vendor/libdave/licenses/libdave` |
| BoringSSL, in libdave | ISC, OpenSSL and others | `vendor/libdave/licenses/boringssl` |
| MLS++ (Cisco), in libdave | BSD 2-Clause | `vendor/libdave/licenses/mlspp` |
| JSON for Modern C++, in libdave | MIT | `vendor/libdave/licenses/nlohmann-json` |
| wgpu-native (gfx-rs) | MIT or Apache 2.0 | `vendor/wgpu-native/licenses` |
| Noto Color Emoji (Google) | SIL Open Font License 1.1 | `vendor/noto-emoji/LICENSE` |

Blood downloads its own packages during the build. They are not part of this repository.

## Stages

1. Empty window (works)
2. Voice test with an official bot (works)
3. Servers, channels, DMs (works with the bot; for user accounts see 6)
4. Messages, images, notifications (works with the bot)
5. Voice in the app (works with the bot)
6. Login page and user accounts (the login works, but Discord ended it after about 3 seconds on
   2027-01-01, so a user account is not usable here. The bot is.)
7. Guide for an own bot, writing to people first, remembered conversations, invite link
8. A look close to Discord's dark theme, and a question before joining a call. All icons are drawn by
   this app (`icons.blood`); nothing of Discord's logo, font or pictures is used.
