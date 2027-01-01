# Blood Discord

A small native Discord client for Linux, written in Blood.
Unofficial: use it only with a spare account.

- **Blood version:** 0.0.30 (pinned in `package.blood`)
- **Graphics library:** wgpu-native v29.0.1.1, in `vendor/wgpu-native`, from
  https://github.com/gfx-rs/wgpu-native/releases/tag/v29.0.1.1
  (`wgpu-linux-x86_64-release.zip`, SHA-256
  `95a4d90c071005a98d03eab348beaa6b07e16eb00d1dcdb9f8348f75eb97ec5a`)
- **Fedora packages:** clang, lld, wayland-devel, libxcb-devel, libxkbcommon-devel,
  freetype-devel, harfbuzz-devel, fontconfig-devel

## Build and run

    ./build.sh
    ./blood_discord

Exit code 0 means it closed normally, 2 means the window could not open.
If you move the project folder, run `./build.sh` again: the program remembers
where the graphics library is.

## Voice test (stage 2)

Uses an official bot, never a user account.

1. On https://discord.com/developers/applications choose **New Application**, then on
   the **Bot** page **Reset Token** and copy it. No "Privileged Gateway Intents" are needed.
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

Known gaps, to solve in stage 5:

- In one 3-minute call, 52 of 1892 packets could not be decrypted (libdave code 1). Probably
  sound sent with the old key while the bot was joining, but this is not confirmed.
- Only AES-256 servers work. Discord also requires XChaCha20 support.
- A lost connection ends the test instead of reconnecting.

## Encryption

`vendor/libdave` is Discord's own encryption library, libdave v1.3.0, from
https://github.com/discord/libdave/releases/tag/v1.3.0/cpp
(`libdave-Linux-X64-boringssl.zip`, SHA-256
`096e2b4cb64f4c9a5551b954ff717a89db7c5fe94e901860c339dd98d6f2c15d`).

## Stages

1. Empty window (works)
2. Voice test with an official bot (works)
3. Login, servers, channels, DMs
4. Messages, images, notifications
5. Voice in the app
