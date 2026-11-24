#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include "SoftSpokenDSP.h"

namespace ids
{
    inline constexpr const char* essOn     = "essOn";
    inline constexpr const char* essThresh = "essThreshold";
    inline constexpr const char* essRange  = "essRange";
    inline constexpr const char* essFreq   = "essFreq";
    inline constexpr const char* essMode   = "essMode";
    inline constexpr const char* plosOn    = "plosOn";
    inline constexpr const char* plosThresh= "plosThreshold";
    inline constexpr const char* plosCut   = "plosCutoff";
    inline constexpr const char* listen    = "listen";
    inline constexpr const char* output    = "output";
}

class SoftSpokenProcessor : public juce::AudioProcessor,
                            private juce::Timer
{
public:
    SoftSpokenProcessor();
    ~SoftSpokenProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;
    using AudioProcessor::processBlockBypassed;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "SoftSpoken"; }
    bool acceptsMidi() const override  { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    //==========================================================================
    // Learn (call from the message thread)
    void startLearning();
    void stopLearning();
    bool isLearning() const          { return learningUi.load(); }
    float learnSeconds() const       { return learnSecs.load(); }
    int   learnSibilants() const     { return learnS.load(); }
    int   learnPops() const          { return learnP.load(); }
    juce::String getLearnSummary() const { return learnSummary; }

    static constexpr float kAutoStopSeconds = 60.0f;   // of actual singing

    juce::AudioProcessorValueTreeState apvts;
    softspoken::Core core;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    softspoken::Params readParams() const;
    void timerCallback() override;
    void applySuggestion (const softspoken::Suggestion&);
    void finishLearning();
    void setParam (const char* id, float plainValue);

    std::atomic<float>* pEssOn = nullptr;  std::atomic<float>* pEssThresh = nullptr;
    std::atomic<float>* pEssRange = nullptr; std::atomic<float>* pEssFreq = nullptr;
    std::atomic<float>* pEssMode = nullptr; std::atomic<float>* pPlosOn = nullptr;
    std::atomic<float>* pPlosThresh = nullptr; std::atomic<float>* pPlosCut = nullptr;
    std::atomic<float>* pListen = nullptr; std::atomic<float>* pOutput = nullptr;

    // Learn start/stop happen on the message thread under this lock; the audio thread holds it
    // while processing. It is only contended for a few microseconds when Learn starts or stops.
    juce::SpinLock coreLock;
    std::atomic<bool> learningUi { false };
    std::atomic<float> learnSecs { 0 };
    std::atomic<int> learnS { 0 }, learnP { 0 };
    juce::String learnSummary;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SoftSpokenProcessor)
};
