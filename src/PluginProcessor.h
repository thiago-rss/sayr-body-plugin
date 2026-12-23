#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <array>
#include <atomic>
#include <vector>
#include "SayrDreamDSPKernel.h"

class SayrBodyAudioProcessor : public juce::AudioProcessor
{
public:
    SayrBodyAudioProcessor();
    ~SayrBodyAudioProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Sayr Body"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    // UI bridge actions
    void triggerExciter(int type); // 0=pluck, 1=impulse, 2=breath
    void setLoopEnabled(bool enabled);
    bool isLoopEnabled() const { return loopEnabled.load(); }
    void applyFactoryPreset(int index);
    void transmuteRandom();
    juce::String exportIRWavToFile(const juce::File& targetFile);
    juce::var buildStateObject() const;
    void setParameterFromUI(const juce::String& paramId, double value);

    // Telemetry snapshot
    struct Telemetry
    {
        float inPeak = 0.0f;
        float outPeak = 0.0f;
        std::array<float, 16> modes {};
        bool loopOn = false;
    };
    Telemetry getTelemetry() const;

    juce::AudioProcessorValueTreeState apvts;

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

private:
    void syncKernelFromParameters();
    void startKarplusPluck(float freqHz);
    float nextWhiteNoise();

    SayrDreamKernelHandle* kernel = nullptr;
    double currentSampleRate = 48000.0;
    int currentPresetIndex = 0;

    // 16-Mode Stereo Constant-Peak Bandpass Resonator Bank (portado do motor web Sayr Body)
    static constexpr size_t kNumModes = 16;
    std::array<double, kNumModes> mB0 {}, mA1 {}, mA2 {}, mAmp {}, mPanL {}, mPanR {};
    std::array<double, kNumModes> mX1L {}, mX2L {}, mY1L {}, mY2L {};
    std::array<double, kNumModes> mX1R {}, mX2R {}, mY1R {}, mY2R {};
    double outLpL = 0.0, outLpR = 0.0;

    // 8-channel Householder FDN spatial tail (fixed buffer, zero heap alloc on audio thread)
    static constexpr size_t kFdnCh = 8;
    static constexpr size_t kFdnMaxLen = 4096;
    std::array<std::array<float, kFdnMaxLen>, kFdnCh> fdnBuf {};
    std::array<size_t, kFdnCh> fdnLen { 353, 487, 641, 821, 1021, 1249, 1511, 1811 };
    std::array<size_t, kFdnCh> fdnPos {};
    std::array<double, kFdnCh> fdnLp {};

    // Built-in exciter state (audio thread)
    std::atomic<int> pendingExciterType { -1 };
    std::atomic<bool> loopEnabled { false };
    double loopSampleCounter = 0.0;
    int loopStep = 0;

    // Karplus-Strong Pluck + Mallet Impulse + Swept Vocal Breath + Exotic Drift
    int exciterKind = 0;
    int exciterRemaining = 0;
    int exciterTotal = 1;
    std::array<float, 640> pluckDelay {};
    int pluckPtr = 0;
    int pluckLen = 220;
    float pinkB0 = 0.0f, pinkB1 = 0.0f, pinkB2 = 0.0f;
    float bowB0 = 0.0f, bowB1 = 0.0f, bowB2 = 0.0f;
    double lfoPhase = 0.0;
    double strikeEnv = 0.0;
    double breathLp = 0.0;
    double shimmerDc = 0.0;
    uint32_t rngState = 0x5A7B9C1Du;

    // Telemetry atomics
    std::atomic<float> atomicInPeak { 0.0f };
    std::atomic<float> atomicOutPeak { 0.0f };
    std::array<std::atomic<float>, kNumModes> atomicModes {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SayrBodyAudioProcessor)
};
