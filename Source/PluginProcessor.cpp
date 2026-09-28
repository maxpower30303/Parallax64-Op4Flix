#include "PluginProcessor.h"
#include "PluginEditor.h"

Parallax64Op4FlixAudioProcessor::Parallax64Op4FlixAudioProcessor()
    : AudioProcessor(BusesProperties()
        .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
    apvts(*this, nullptr, "P64Op4Flix", p64::createParameterLayout())
{
    midiMap.store(std::make_shared<const std::map<int, juce::String>>());
    midiParams.store(std::make_shared<const std::map<int, juce::RangedAudioParameter*>>());
    engine.attachParameters(apvts);
    apvts.addParameterListener(p64::pid::fx("dist", "os"), this);
}

Parallax64Op4FlixAudioProcessor::~Parallax64Op4FlixAudioProcessor()
{
    cancelPendingUpdate();
    apvts.removeParameterListener(p64::pid::fx("dist", "os"), this);
}

void Parallax64Op4FlixAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    fxIdleSamples = 0;
    engine.prepare(sampleRate, samplesPerBlock);
    fx.prepare(sampleRate, samplesPerBlock, apvts);
    updateLatency();
}

void Parallax64Op4FlixAudioProcessor::releaseResources() {}

bool Parallax64Op4FlixAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
        && layouts.getMainInputChannelSet().isDisabled();
}

void Parallax64Op4FlixAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const auto tickStart = juce::Time::getHighResolutionTicks();

    buffer.clear();

    double bpm = 120.0;
    bool playing = false;
    double ppq = -1.0;
    if (auto* playHead = getPlayHead())
        if (auto pos = playHead->getPosition())
        {
            if (pos->getBpm().hasValue())
                bpm = *pos->getBpm();
            playing = pos->getIsPlaying();
            if (pos->getPpqPosition().hasValue())
                ppq = *pos->getPpqPosition();
        }

    const bool learning = learnActive.load(std::memory_order_relaxed);
    std::shared_ptr<const std::map<int, juce::RangedAudioParameter*>> map;   // loaded on the first CC only

    // MIDI learn capture + CC -> parameter mapping
    for (const auto md : midi)
    {
        const auto& msg = md.getMessage();
        if (!msg.isController())
            continue;

        const int cc = msg.getControllerNumber();
        if (cc < 1 || cc > 119)          // skip bank select & mode messages
            continue;

        if (learning)
        {
            int expected = -1;
            learnCC.compare_exchange_strong(expected, cc, std::memory_order_relaxed);
            continue;
        }

        if (map == nullptr)
            map = midiParams.load(std::memory_order_relaxed);

        auto it = map->find(cc);
        if (it != map->end() && it->second != nullptr)
            it->second->setValueNotifyingHost(msg.getControllerValue() / 127.0f);
    }

    engine.render(buffer, midi, bpm, playing, ppq);

    auto peakOf = [&buffer]()
        {
            float pk = 0.0f;
            for (int ch = 0; ch < juce::jmin(2, buffer.getNumChannels()); ++ch)
            {
                const auto* x = buffer.getReadPointer(ch);
                for (int i = 0; i < buffer.getNumSamples(); ++i)
                    pk = juce::jmax(pk, std::abs(x[i]));
            }
            return pk;
        };

    // IDLE SKIP: once the synth has been silent AND the effect output has been
    // silent for longer than the longest possible delay line, every tail is
    // gone - stop running reverb/delay/chorus/oversamplers on digital silence.
    constexpr float kSilence = 1.0e-6f;
    constexpr int kIdleLimit = (1 << 19) + 8192;   // delay line length + margin
    const bool inSilent = peakOf() < kSilence;

    float peak;
    if (inSilent && fxIdleSamples >= kIdleLimit)
    {
        buffer.clear();
        peak = 0.0f;
        uiLimiter.store(0.0f, std::memory_order_relaxed);
    }
    else
    {
        fx.process(buffer, bpm);
        uiLimiter.store(fx.limiterGrDb.load(std::memory_order_relaxed), std::memory_order_relaxed);
        peak = peakOf();
        fxIdleSamples = (inSilent && peak < kSilence)
            ? juce::jmin(fxIdleSamples + buffer.getNumSamples(), kIdleLimit)
            : 0;
    }
    uiPeak.store(juce::jmin(peak, 2.0f), std::memory_order_relaxed);

    // cpu usage: used wall time vs. available block time, smoothed for the UI
    const double usedSec = juce::Time::highResolutionTicksToSeconds(
        juce::Time::getHighResolutionTicks() - tickStart);
    const double availSec = (double)buffer.getNumSamples() / juce::jmax(1.0, currentSampleRate);
    const double frac = usedSec / juce::jmax(availSec, 1e-9);
    cpuSmoothed = 0.85 * cpuSmoothed + 0.15 * frac;
    uiCpu.store((float)juce::jlimit(0.0, 1.0, cpuSmoothed), std::memory_order_relaxed);
}

void Parallax64Op4FlixAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    if (!state.isValid())
        return;
    state.setProperty("p64Version", 1, nullptr);
    writeMapToState();

    // re-copy so the MidiLearn child lands inside the serialized tree
    auto stateWithMap = apvts.copyState();
    stateWithMap.setProperty("p64Version", 1, nullptr);
    auto learn = stateWithMap.getOrCreateChildWithName("MidiLearn", nullptr);
    learn.copyPropertiesFrom(state.getChildWithName("MidiLearn"), nullptr);

    if (auto xml = stateWithMap.createXml())
        copyXmlToBinary(*xml, destData);
}

void Parallax64Op4FlixAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (xml == nullptr)
        return;

    if (xml->hasTagName(apvts.state.getType()) || xml->hasTagName("P64FM"))
    {
        apvts.replaceState(juce::ValueTree::fromXml(*xml));
        readMapFromState();
    }
}

void Parallax64Op4FlixAudioProcessor::parameterChanged(const juce::String& parameterID, float)
{
    if (parameterID == p64::pid::fx("dist", "os"))
        triggerAsyncUpdate();   // may be called from the audio thread: hop to the message thread
}

void Parallax64Op4FlixAudioProcessor::updateLatency()
{
    setLatencySamples(fx.latencySamples());
}

//==============================================================================
void Parallax64Op4FlixAudioProcessor::startLearn(const juce::String& paramId)
{
    learnParam = paramId;
    learnCC.store(-1, std::memory_order_relaxed);
    learnActive.store(true, std::memory_order_relaxed);
}

void Parallax64Op4FlixAudioProcessor::cancelLearn()
{
    learnActive.store(false, std::memory_order_relaxed);
    learnCC.store(-1, std::memory_order_relaxed);
}

bool Parallax64Op4FlixAudioProcessor::completeLearnIfPending()
{
    if (!learnActive.load(std::memory_order_relaxed))
        return false;

    const int cc = learnCC.exchange(-1, std::memory_order_relaxed);
    if (cc < 0)
        return false;

    auto next = std::make_shared<std::map<int, juce::String>>(*midiMap.load());
    (*next)[cc] = learnParam;
    midiMap.store(std::const_pointer_cast<const std::map<int, juce::String>>(next));
    rebuildParamMap();
    writeMapToState();

    learnActive.store(false, std::memory_order_relaxed);
    return true;
}

void Parallax64Op4FlixAudioProcessor::unlearnParam(const juce::String& paramId)
{
    auto next = std::make_shared<std::map<int, juce::String>>(*midiMap.load());
    bool erased = false;
    for (auto it = next->begin(); it != next->end();)
    {
        if (it->second == paramId) { it = next->erase(it); erased = true; }
        else ++it;
    }
    if (erased)
    {
        midiMap.store(std::const_pointer_cast<const std::map<int, juce::String>> (next));
        rebuildParamMap();
        writeMapToState();
    }
}

void Parallax64Op4FlixAudioProcessor::rebuildParamMap()
{
    auto next = std::make_shared<std::map<int, juce::RangedAudioParameter*>>();
    for (auto& [cc, id] : *midiMap.load())
        (*next)[cc] = apvts.getParameter(id);
    midiParams.store(std::const_pointer_cast<const std::map<int, juce::RangedAudioParameter*>>(next));
}

void Parallax64Op4FlixAudioProcessor::writeMapToState()
{
    auto learn = apvts.state.getOrCreateChildWithName("MidiLearn", nullptr);
    juce::String packed;
    for (auto& [cc, id] : *midiMap.load())
    {
        if (packed.isNotEmpty())
            packed += ";";
        packed += juce::String(cc) + "=" + id;
    }
    learn.setProperty("map", packed, nullptr);
}

void Parallax64Op4FlixAudioProcessor::readMapFromState()
{
    auto next = std::make_shared<std::map<int, juce::String>>();
    auto learn = apvts.state.getChildWithName("MidiLearn");
    if (learn.isValid())
    {
        juce::StringArray pairs;
        pairs.addTokens(learn.getProperty("map").toString(), ";", "");
        for (auto& pair : pairs)
        {
            const auto eq = pair.indexOfChar('=');
            if (eq > 0)
                (*next)[pair.substring(0, eq).getIntValue()] = pair.substring(eq + 1);
        }
    }
    midiMap.store(std::const_pointer_cast<const std::map<int, juce::String>> (next));
    rebuildParamMap();
}

juce::AudioProcessorEditor* Parallax64Op4FlixAudioProcessor::createEditor()
{
    return new p64::Parallax64Op4FlixAudioProcessorEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new Parallax64Op4FlixAudioProcessor();
}