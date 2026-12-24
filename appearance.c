// Reads the system's light or dark setting, which the toolkit does not report.
#include <CoreFoundation/CoreFoundation.h>
#include <stdint.h>

int32_t sillon_is_dark(void) {
    // Without this, a change made while the app runs would not show.
    CFPreferencesAppSynchronize(kCFPreferencesAnyApplication);
    CFPropertyListRef style = CFPreferencesCopyAppValue(CFSTR("AppleInterfaceStyle"), kCFPreferencesAnyApplication);
    if (!style) return 0;
    int32_t dark = CFGetTypeID(style) == CFStringGetTypeID() && CFEqual(style, CFSTR("Dark"));
    CFRelease(style);
    return dark;
}
