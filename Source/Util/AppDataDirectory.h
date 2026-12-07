#pragma once

#include <juce_core/juce_core.h>

// The folder where exodus Player keeps its settings, presets and logs:
// <userApplicationDataDirectory>/exodus-player (~/.config/exodus-player on Linux).
//
// exodus Player used to be called exodus Player (~/.config/exodus Player) and before
// that SoundPlayer2 (~/.config/SoundPlayer2). The first time the folder is
// asked for, and only if the new folder doesn't exist yet, the newest old
// folder that exists is copied over so settings carry across the renames.
// The old folders are left untouched.
juce::File getAppDataDirectory();
