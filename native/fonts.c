// Where this program is, and which fonts it uses.
//
// bd_use_own_fonts makes Fontconfig use the font list in vendor/noto-emoji, which adds an emoji font that Blood's
// text code can draw. Only this program is affected, not the rest of the system.
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

// Writes the folder of this program into `out`. Returns its length, or 0 if it is unknown.
size_t bd_program_folder(uint8_t *out, size_t cap) {
    ssize_t n = readlink("/proc/self/exe", (char *)out, cap);
    if (n <= 0 || (size_t)n == cap) return 0;
    while (n > 0 && out[n - 1] != '/') n--;
    return n > 1 ? (size_t)n - 1 : 0;
}

// Call once, before any other thread runs and before the first window opens.
void bd_use_own_fonts(void) {
    char path[PATH_MAX];
    size_t n = bd_program_folder((uint8_t *)path, sizeof(path) - 1);
    if (n == 0) return;
    path[n] = '\0';
    char file[PATH_MAX + 64];
    snprintf(file, sizeof(file), "%s/vendor/noto-emoji/fonts.conf", path);
    // Without the file, keep the system's fonts. A value set by the user wins.
    if (access(file, R_OK) == 0) setenv("FONTCONFIG_FILE", file, 0);
}
