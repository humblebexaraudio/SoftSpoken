#include "PluginProcessor.h"
#include "PluginEditor.h"

using APVTS = juce::AudioProcessorValueTreeState;

static juce::NormalisableRange<float> logRange (float lo, float hi)
{
    return { lo, hi,
             [] (float s, float e, float t) { return s * std::pow (e / s, t); },
             [] (float s, float e, float v) { return std::log (v / s) / std::log (e / s); },
             [] (float s, float e, float v) { return juce::jlimit (s, e, v); } };
}

static juce::String hzText (float v, int)
{
    return v >= 1000.0f ? juce::String (v / 1000.0f, v >= 10000.0f ? 1 : 2) + " kHz"
                        : juce::String (juce::roundToInt (v)) + " Hz";
}

static juce::String dbText (float v, int) { return juce::String (v, 1) + " dB"; }

APVTS::ParameterLayout SoftSpokenProcessor::createLayout()
{
    using namespace juce;
    APVTS::ParameterLayout l;
    auto attrDb = AudioParameterFloatAttributes().withLabel ("dB").withStringFromValueFunction (dbText);
    auto attrHz = AudioParameterFloatAttributes().withLabel ("Hz").withStringFromValueFunction (hzText);

    l.add (std::make_unique<AudioParameterBool>  (ParameterID { ids::essOn, 1 }, "De-ess On", true));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { ids::essThresh, 1 }, "De-ess Threshold",
                                                  NormalisableRange<float> (-60.0f, 0.0f, 0.1f), -32.0f, attrDb));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { ids::essRange, 1 }, "De-ess Range",
                                                  NormalisableRange<float> (0.0f, 24.0f, 0.1f), 8.0f, attrDb));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { ids::essFreq, 1 }, "De-ess Freq",
                                                  logRange (2000.0f, 12000.0f), 6500.0f, attrHz));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { ids::essMode, 1 }, "De-ess Mode",
                                                   StringArray { "Band", "Wide" }, 0));
    l.add (std::make_unique<AudioParameterBool>  (ParameterID { ids::plosOn, 1 }, "De-plosive On", true));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { ids::plosThresh, 1 }, "De-plosive Threshold",
                                                  NormalisableRange<float> (-60.0f, 0.0f, 0.1f), -30.0f, attrDb));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { ids::plosCut, 1 }, "De-plosive Cutoff",
                                                  logRange (60.0f, 400.0f), 150.0f, attrHz));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { ids::listen, 1 }, "Listen",
                                                   StringArray { "Off", "Sibilance", "Plosives" }, 0));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { ids::output, 1 }, "Output",
                                                  NormalisableRange<float> (-24.0f, 24.0f, 0.1f), 0.0f, attrDb));
    return l;
}

SoftSpokenProcessor::SoftSpokenProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "SoftSpoken", createLayout())
{
    pEssOn      = apvts.getRawParameterValue (ids::essOn);
    pEssThresh  = apvts.getRawParameterValue (ids::essThresh);
    pEssRange   = apvts.getRawParameterValue (ids::essRange);
    pEssFreq    = apvts.getRawParameterValue (ids::essFreq);
    pEssMode    = apvts.getRawParameterValue (ids::essMode);
    pPlosOn     = apvts.getRawParameterValue (ids::plosOn);
    pPlosThresh = apvts.getRawParameterValue (ids::plosThresh);
    pPlosCut    = apvts.getRawParameterValue (ids::plosCut);
    pListen     = apvts.getRawParameterValue (ids::listen);
    pOutput     = apvts.getRawParameterValue (ids::output);

    core.prepare (48000.0, 2);
    startTimerHz (10);
}

SoftSpokenProcessor::~SoftSpokenProcessor()
{
    stopTimer();
}

softspoken::Params SoftSpokenProcessor::readParams() const
{
    softspoken::Params p;
    p.essOn           = pEssOn->load() > 0.5f;
    p.essThresholdDb  = pEssThresh->load();
    p.essRangeDb      = pEssRange->load();
    p.essFreqHz       = pEssFreq->load();
    p.essMode         = (int) pEssMode->load();
    p.plosOn          = pPlosOn->load() > 0.5f;
    p.plosThresholdDb = pPlosThresh->load();
    p.plosCutoffHz    = pPlosCut->load();
    p.listen          = (int) pListen->load();
    p.outputDb        = pOutput->load();
    return p;
}

void SoftSpokenProcessor::prepareToPlay (double sampleRate, int)
{
    const juce::SpinLock::ScopedLockType lock (coreLock);
    const bool wasLearning = core.isLearning();
    core.setParams (readParams());
    core.prepare (sampleRate, juce::jmax (getTotalNumInputChannels(), getTotalNumOutputChannels()));
    core.reset();
    if (wasLearning) core.startLearning();
    setLatencySamples (core.getLatencySamples());
}

bool SoftSpokenProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return layouts.getMainInputChannelSet() == out;
}

void SoftSpokenProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int numIn = getTotalNumInputChannels();
    for (int c = numIn; c < getTotalNumOutputChannels(); ++c)
        buffer.clear (c, 0, buffer.getNumSamples());

    const juce::SpinLock::ScopedLockType lock (coreLock);
    core.setParams (readParams());
    core.process (buffer.getArrayOfWritePointers(), numIn, buffer.getNumSamples());

    if (core.isLearning())
    {
        learnSecs.store (core.learnActiveSeconds());
        learnS.store (core.learnSibilantFrames());
        learnP.store (core.learnPlosiveEvents());
    }
}

void SoftSpokenProcessor::processBlockBypassed (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const juce::SpinLock::ScopedLockType lock (coreLock);
    core.processBypassed (buffer.getArrayOfWritePointers(), getTotalNumInputChannels(), buffer.getNumSamples());
}

//==============================================================================
void SoftSpokenProcessor::startLearning()
{
    {
        const juce::SpinLock::ScopedLockType lock (coreLock);
        core.startLearning();
    }
    learnSecs = 0; learnS = 0; learnP = 0;
    learningUi = true;
    learnSummary = "Listening... play the vocal";
}

void SoftSpokenProcessor::stopLearning()
{
    if (! learningUi.load()) return;
    finishLearning();
}

void SoftSpokenProcessor::finishLearning()
{
    softspoken::Suggestion s;
    {
        const juce::SpinLock::ScopedLockType lock (coreLock);
        s = core.stopLearning();
    }
    learningUi = false;
    applySuggestion (s);
}

void SoftSpokenProcessor::timerCallback()
{
    if (learningUi.load() && learnSecs.load() >= kAutoStopSeconds)
        finishLearning();
}

void SoftSpokenProcessor::setParam (const char* id, float plainValue)
{
    if (auto* p = apvts.getParameter (id))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 (plainValue));
        p->endChangeGesture();
    }
}

void SoftSpokenProcessor::applySuggestion (const softspoken::Suggestion& s)
{
    juce::StringArray parts;

    if (s.activeSeconds < 1.0f)
    {
        learnSummary = "Learn heard almost nothing. Play the vocal while Learn is lit.";
        return;
    }

    if (s.hasSibilance)
    {
        setParam (ids::essFreq,   s.essFreqHz);
        setParam (ids::essThresh, s.essThresholdDb);
        setParam (ids::essRange,  s.essRangeDb);
        parts.add ("S peak " + hzText (s.essFreqHz, 0));
    }
    else
    {
        parts.add ("no clear S sounds");
    }

    setParam (ids::plosThresh, s.plosThresholdDb);
    if (s.hasPlosives)
    {
        setParam (ids::plosCut, s.plosCutoffHz);
        parts.add (juce::String (s.plosiveEvents) + (s.plosiveEvents == 1 ? " pop" : " pops")
                   + ", cutoff " + hzText (s.plosCutoffHz, 0));
    }
    else
    {
        parts.add ("no pops found");
    }

    learnSummary = "Learned from " + juce::String (s.activeSeconds, 1) + " s: " + parts.joinIntoString (" | ");
}

//==============================================================================
juce::AudioProcessorEditor* SoftSpokenProcessor::createEditor()
{
    return new SoftSpokenEditor (*this);
}

void SoftSpokenProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("learnSummary", learnSummary, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void SoftSpokenProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            learnSummary = tree.getProperty ("learnSummary", "").toString();
            apvts.replaceState (tree);
        }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SoftSpokenProcessor();
}
