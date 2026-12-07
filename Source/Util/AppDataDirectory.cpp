#include "AppDataDirectory.h"

juce::File getAppDataDirectory()
{
    static const juce::File dir = []
    {
        const auto base = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory);
        const auto current = base.getChildFile ("exodus-player");

        // Earlier names, newest first: the first one that exists is copied.
        if (! current.exists())
        {
            for (const auto* legacyName : { "exPlayer", "SoundPlayer2" })
            {
                const auto legacy = base.getChildFile (legacyName);
                if (legacy.isDirectory())
                {
                    legacy.copyDirectoryTo (current);
                    break;
                }
            }
        }

        return current;
    }();

    return dir;
}
