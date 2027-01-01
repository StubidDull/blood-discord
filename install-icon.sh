#!/bin/sh
# Adds Blood Discord with its icon to the app menu of this user. Nothing needs sudo.
# Usage: ./install-icon.sh          adds it
#        ./install-icon.sh remove   takes it away again
# If you move the project folder, run it again.
set -e
here="$(cd "$(dirname "$0")" && pwd)"
data="${XDG_DATA_HOME:-$HOME/.local/share}"
# The window calls itself "blood-discord", so both files need this name.
entry="$data/applications/blood-discord.desktop"
icon="$data/icons/hicolor/scalable/apps/blood-discord.svg"

if [ "$1" = remove ]; then
    rm -f "$entry" "$icon"
    echo "Removed from the app menu."
else
    if [ ! -x "$here/blood_discord" ]; then
        echo "Build the app first: ./build.sh" >&2
        exit 1
    fi
    mkdir -p "$(dirname "$entry")" "$(dirname "$icon")"
    cp "$here/icon/blood-discord.svg" "$icon"
    cat > "$entry" <<END
[Desktop Entry]
Type=Application
Name=Blood Discord
Comment=Unofficial native Discord client
Exec="$here/blood_discord"
Icon=blood-discord
Terminal=false
Categories=Network;InstantMessaging;
StartupWMClass=blood_discord
END
    echo "Blood Discord is in the app menu now."
fi
# Tell the desktop, where such a program exists.
if command -v update-desktop-database >/dev/null; then update-desktop-database -q "$data/applications" || true; fi
if command -v kbuildsycoca6 >/dev/null && [ -z "$XDG_DATA_HOME" ]; then kbuildsycoca6 >/dev/null 2>&1 || true; fi
# KDE remembers icons, also missing ones. This makes it look again.
if command -v dbus-send >/dev/null && [ -n "$DBUS_SESSION_BUS_ADDRESS" ]; then
    dbus-send --session --type=signal /KIconLoader org.kde.KIconLoader.iconChanged int32:0 || true
fi
