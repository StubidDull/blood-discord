// Makes Fontconfig use the font list in vendor/noto-emoji, which adds an emoji font that Blood's
// text code can draw. Only this program is affected, not the rest of the system.
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

// Call once, before any other thread runs and before the first window opens.
void bd_use_own_fonts(void) {
    char path[PATH_MAX];
    ssize_t n = readlink("/proc/self/exe", path, sizeof(path) - 1);
    if (n <= 0) return;
    path[n] = '\0';
    char *slash = strrchr(path, '/');
    if (!slash) return;
    *slash = '\0';
    char file[PATH_MAX + 64];
    snprintf(file, sizeof(file), "%s/vendor/noto-emoji/fonts.conf", path);
    // Without the file, keep the system's fonts. A value set by the user wins.
    if (access(file, R_OK) == 0) setenv("FONTCONFIG_FILE", file, 0);
}
