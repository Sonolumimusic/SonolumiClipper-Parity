#define JUCE_PLUGINHOST_VST3 1
#include <juce_audio_processors_headless/juce_audio_processors_headless.h>
#include <cstdio>

int main()
{
    std::printf("A\n"); std::fflush(stdout);
    juce::AudioPluginFormatManager pmgr;
    std::printf("B\n"); std::fflush(stdout);
    pmgr.addFormat(std::make_unique<juce::VST3PluginFormatHeadless>());
    std::printf("C\n"); std::fflush(stdout);
    juce::AudioFormatManager fmgr; std::printf("D\n"); std::fflush(stdout);
    return 0;
}
