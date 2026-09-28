#pragma once
#include <JuceHeader.h>

namespace p64::pid
{
    // Parameter IDs are frozen: never rename them after a release, host
    // automations would break.

    inline juce::String op(int i, const char* leaf)
    {
        return "op" + juce::String(i + 1) + "." + leaf;
    }

    inline juce::String matrix(int src, int dst)
    {
        return "matrix.s" + juce::String(src + 1) + "d" + juce::String(dst + 1);
    }

    inline juce::String fx(const char* slot, const char* leaf)
    {
        return juce::String("fx.") + slot + "." + leaf;
    }

    inline juce::String amp (const char* leaf) { return juce::String("amp.") + leaf; }

    inline juce::String filter(const char* leaf) { return juce::String("filter.") + leaf; }

    inline juce::String lfo(int i, const char* leaf)
    {
        return "lfo" + juce::String(i + 1) + "." + leaf;
    }

    inline juce::String arp(const char* leaf) { return juce::String("arp.") + leaf; }

    inline juce::String arpStep(int i) { return "arp.step" + juce::String(i + 1); }

    // performance modulation slots (source -> destination, bipolar amount)
    inline juce::String modSlot(int i, const char* leaf) { return "mod" + juce::String(i + 1) + "." + leaf; }

    inline juce::String tubes(const char* leaf) { return juce::String("tubes.") + leaf; }
}