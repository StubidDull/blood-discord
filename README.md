# Blood Discord

A small native Discord client for Linux, written in Blood.
Unofficial: use it only with a spare account or a bot.

- **Blood version:** 0.0.30 (pinned in `package.blood`)
- **Graphics library:** wgpu-native v29.0.1.1, in `vendor/wgpu-native`, from
  https://github.com/gfx-rs/wgpu-native/releases/tag/v29.0.1.1
  (`wgpu-linux-x86_64-release.zip`, SHA-256
  `95a4d90c071005a98d03eab348beaa6b07e16eb00d1dcdb9f8348f75eb97ec5a`)
- **Emoji font:** Noto Color Emoji (SIL Open Font License 1.1), in `vendor/noto-emoji`, from
  https://github.com/googlefonts/noto-emoji (`2D/fonts/NotoColorEmoji.ttf`, SHA-256
  `15671215ab769fdc7162a045d56fd7d7e477c51b04e6b3c761d914d8fdd6cc44`). Blood can't draw the one
  that comes with Fedora. Only this app uses it.
- **Fedora packages:** clang, lld, wayland-devel, libxcb-devel, libxkbcommon-devel,
  freetype-devel, harfbuzz-devel, fontconfig-devel

## Build and run

    ./build.sh
    ./blood_discord

Without a login it opens the login page. There are two ways in:

- **User account.** The page explains how to copy the account's token from the browser. The app
  checks it with Discord and stores it in KWallet. It is never shown, and only text that looks like
  a token is taken from the clipboard. Discord forbids user accounts in unofficial apps and can ban
  them, so only use one you can afford to lose.
- **Bot.** Uses the bot token from KWallet (see "Voice test", steps 1 to 3).

At the next start it logs in by itself: with the user account if one is stored, otherwise with the
bot. **Settings**, then **Log out** goes back to the login page and removes the user account's token
from KWallet. The bot's token stays. From a terminal:

    secret-tool clear app blood-discord kind user-token

The app tells Discord that it is "blood_discord" and doesn't pretend to be an official app. If
Discord asks for a captcha or wants the account confirmed, it stops sending anything and says so.

Write at the bottom, Enter sends. With a user account the app shows all conversations, unread marks,
and respects muted channels and blocked people. Channels you look at are marked as read. A bot gets no
list of conversations; they appear when somebody writes.

To read messages, the bot needs a switch: on https://discord.com/developers/applications open
the application, then **Bot**, switch on **Message Content Intent** and save. In the server it
needs the rights **Send Messages** and **Read Message History**.

Notifications come for direct messages and mentions, and for all messages on servers that are set
to "All Messages", unless you are looking at that channel. They use Fedora's `notify-send`.

If the connection drops, it tries again after 5 seconds, then 10, 20 and so on up to 5 minutes.
With a wrong token it goes back to the login page and says so.

Click a voice channel to join it. The panel at the bottom left shows the call, with **Mute**,
**Deafen** and **Leave**. Mute really stops the microphone, so the desktop no longer shows it as in
use. **Settings** chooses microphone and speakers; the choice is saved in `settings.json` next to the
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
- No calls in direct messages, and no starting of new conversations or joining of servers.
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

## Stages

1. Empty window (works)
2. Voice test with an official bot (works)
3. Servers, channels, DMs (works with the bot; for user accounts see 6)
4. Messages, images, notifications (works with the bot)
5. Voice in the app (works with the bot)
6. Login page and user accounts (the login works, but Discord ended it after about 3 seconds on
   2027-01-01, so a user account is not usable here. The bot is.)
