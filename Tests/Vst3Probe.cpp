#define JUCE_PLUGINHOST_VST3 1
#include <juce_audio_processors_headless/juce_audio_processors_headless.h>
#include <cstdio>

int main()
{
    std::setvbuf (stdout, nullptr, _IONBF, 0);
    const char* paths[] = {
        "C:/Program Files/Common Files/VST3/Sonolumi Clipper.vst3",
        "C:/Program Files/Common Files/VST3/SIR Audio Tools/StandardCLIP.vst3",
        "C:/Program Files/Common Files/VST3/KClip3.vst3"
    };

    juce::VST3PluginFormatHeadless fmt;
    juce::AudioPluginFormatManager pmgr;
    pmgr.addFormat (new juce::VST3PluginFormatHeadless());

    for (auto* path : paths)
    {
        std::printf ("\nPATH %s\n", path);
        juce::OwnedArray<juce::PluginDescription> types;
        fmt.findAllTypesForFile (types, path);
        std::printf ("  types=%d\n", types.size());
        for (auto* d : types)
        {
            std::printf ("  desc name=[%s] id=[%s] format=[%s]\n",
                         d->name.toRawUTF8(), d->fileOrIdentifier.toRawUTF8(),
                         d->pluginFormatName.toRawUTF8());
            juce::String err;
            auto proc = pmgr.createPluginInstance (*d, 48000.0, 256, err);
            if (! proc) std::printf ("  LOAD FAIL [%s]\n", err.toRawUTF8());
            else std::printf ("  LOAD OK params=%d\n", proc->getParameters().size());
        }
    }
    return 0;
}
