#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>
#include <algorithm>

namespace
{
constexpr double kTwoPi = 6.28318530717958647692;

struct BodyPresetDef
{
    const char* name;
    int geometry;       // 0=Câmara, 1=Fita, 2=Membrana, 3=Espiral
    int material;       // 0=Madeira, 1=Vidro, 2=Bronze, 3=Pedra, 4=Âmbar
    int blendGeometry;  // 0=none, 1..4
    float morph;
    float abstraction;
    float dimX, dimY, dimZ;
    float damping;
    float brightness;
    float resonance;
    float durationSec;
    float wetMix;
    float bowAmount;
    bool freeze;
    bool pitchLock;
    int scaleIndex;
    int rootPitchClass;
};

static const BodyPresetDef kFactoryPresets[] = {
    { "1. Waterphone de Vidro",        1, 1, 4, 0.38f, 0.58f, 1.7f, 1.3f, 0.6f, 0.12f, 0.92f, 1.35f, 3.8f, 0.82f, 0.00f, false, false, 0, 0 },
    { "2. Gamelan de Bronze (Ombak)",  0, 2, 2, 0.30f, 0.32f, 2.1f, 1.8f, 1.2f, 0.16f, 0.82f, 1.30f, 4.4f, 0.80f, 0.00f, false, true,  2, 2 },
    { "3. Coro Fantasma de Âmbar",     3, 4, 1, 0.45f, 0.52f, 1.5f, 1.9f, 1.1f, 0.18f, 0.74f, 1.40f, 4.2f, 0.86f, 0.36f, false, true,  3, 2 },
    { "4. Tambor Abissal (Bend)",      2, 3, 0, 0.00f, 0.64f, 1.8f, 1.8f, 0.7f, 0.24f, 0.48f, 1.45f, 2.8f, 0.78f, 0.00f, false, false, 1, 2 },
    { "5. Vórtice Sub-Harmônico",      3, 3, 2, 0.55f, 0.78f, 2.7f, 1.5f, 1.4f, 0.15f, 0.66f, 1.50f, 4.8f, 0.85f, 0.22f, false, false, 3, 2 },
    { "6. Fita de Möbius Alienígena",  1, 1, 3, 0.62f, 0.86f, 2.3f, 0.8f, 0.4f, 0.11f, 0.95f, 1.45f, 5.0f, 0.84f, 0.18f, false, true,  0, 7 },
    { "7. Câmara de Madeira Quente",   0, 0, 0, 0.00f, 0.10f, 1.2f, 0.8f, 0.5f, 0.40f, 0.62f, 1.10f, 1.8f, 0.72f, 0.00f, false, false, 0, 0 },
    { "8. Sino Submerso de Pedra",     2, 3, 4, 0.48f, 0.72f, 2.9f, 2.2f, 1.9f, 0.18f, 0.40f, 1.40f, 5.2f, 0.84f, 0.14f, false, true,  1, 2 },
    { "9. Sitar Ressonante 24-TET",    0, 0, 4, 0.28f, 0.36f, 0.9f, 0.7f, 0.5f, 0.26f, 0.78f, 1.25f, 2.4f, 0.76f, 0.00f, false, true,  2, 2 },
    { "10. Nebulosa de Cristal",       3, 1, 2, 0.66f, 0.90f, 2.6f, 2.0f, 1.6f, 0.10f, 0.90f, 1.55f, 5.6f, 0.88f, 0.30f, false, true,  4, 0 },
    { "11. Sopro de Bronze Espectral", 2, 2, 4, 0.42f, 0.60f, 1.6f, 1.9f, 1.0f, 0.18f, 0.80f, 1.35f, 3.6f, 0.80f, 0.44f, false, true,  2, 2 },
    { "12. Quimera Microtonal",        1, 4, 3, 0.70f, 0.88f, 2.1f, 1.7f, 1.3f, 0.16f, 0.84f, 1.50f, 4.4f, 0.86f, 0.24f, false, true,  3, 2 }
};

constexpr int kNumFactoryPresets = static_cast<int>(sizeof(kFactoryPresets) / sizeof(kFactoryPresets[0]));

void computeGeometryModes(int geom, double dimX, double dimY, double dimZ, std::array<double, 16>& outFreqs)
{
    const double lx = std::clamp(dimX, 0.20, 4.0);
    const double ly = std::clamp(dimY, 0.20, 4.0);
    const double lz = std::clamp(dimZ, 0.20, 4.0);

    if (geom == 1)
    {
        // Fita (Lâmina de Möbius): dispersão extrema de barra/waterphone (intervalos vítreos e espaciais)
        const double f0 = std::clamp(185.0 / std::sqrt(lx * ly), 72.0, 560.0);
        int idx = 0;
        for (int m = 1; m <= 4; ++m)
        {
            for (int n = 1; n <= 4; ++n)
            {
                const double r = (std::pow(static_cast<double>(m), 2.25) / (lx * lx) +
                                  std::pow(static_cast<double>(n), 1.95) * 1.618 / (ly * ly)) * 0.34;
                outFreqs[static_cast<size_t>(idx++)] = f0 * std::max(0.70, r) * (0.88 + 0.16 * lz);
            }
        }
        std::sort(outFreqs.begin(), outFreqs.end());
    }
    else if (geom == 2)
    {
        // Membrana (Medusa Abissal): modos de Bessel + tensões de tambor falante / gongo submerso
        static constexpr double kBessel[16] = {
            1.000, 1.593, 2.136, 2.296, 2.653, 2.917, 3.155, 3.500,
            3.600, 3.652, 4.059, 4.154, 4.479, 4.601, 4.903, 5.131
        };
        const double f0 = std::clamp(124.0 / std::max(lx, ly), 48.0, 320.0);
        for (int i = 0; i < 16; ++i)
            outFreqs[static_cast<size_t>(i)] = f0 * kBessel[i];
    }
    else if (geom == 3)
    {
        // Espiral (Vórtice de Klein): série híbrida sub-harmônica (undertones) + parciais áureos alienígenas
        const double f0 = std::clamp(290.0 / lx, 90.0, 520.0);
        for (int k = 0; k < 16; ++k)
        {
            if (k < 6)
                outFreqs[static_cast<size_t>(k)] = f0 * (4.0 / static_cast<double>(8 - k)); // sub-harmônicos invertidos
            else
                outFreqs[static_cast<size_t>(k)] = f0 * std::pow(1.27201965, static_cast<double>(k - 4)); // espiral sqrt(phi)
        }
        std::sort(outFreqs.begin(), outFreqs.end());
    }
    else
    {
        // Câmara (0): modos próprios 3D reais de cavidade retangular/abobadada (zero alocação heap)
        std::array<double, 48> raw {};
        size_t count = 0;
        for (int l = 0; l <= 3; ++l)
        {
            for (int m = 0; m <= 3; ++m)
            {
                for (int n = 0; n <= 2; ++n)
                {
                    if (l == 0 && m == 0 && n == 0) continue;
                    if (count < raw.size())
                    {
                        raw[count++] = 171.5 * std::sqrt(
                            (l / lx) * (l / lx) + (m / ly) * (m / ly) + (n / lz) * (n / lz));
                    }
                }
            }
        }
        std::sort(raw.begin(), raw.begin() + static_cast<std::ptrdiff_t>(count));
        for (size_t i = 0; i < 16; ++i)
            outFreqs[i] = i < count ? raw[i] : 220.0 * static_cast<double>(i + 1);
    }
}

double quantizeToScale24TET(double freqHz, int rootPc, int scaleIdx)
{
    static constexpr int kScales[5][7] = {
        { 0, 4, 7, 10, 14, 18, 21 }, // 0: Maior Neutro (Rast)
        { 0, 3, 6, 10, 14, 16, 20 }, // 1: Menor Neutro (Bayati)
        { 0, 2, 8, 10, 14, 16, 20 }, // 2: Harmônica Aumentada (Hijaz)
        { 0, 3, 6,  8, 12, 16, 20 }, // 3: Menor 3/4-Tom (Saba)
        { 0, 4, 6, 10, 14, 16, 22 }  // 4: Menor Natural (Nahawand)
    };
    const int safeScale = std::clamp(scaleIdx, 0, 4);
    const int safeRoot = ((rootPc % 12) + 12) % 12;
    const double rootC2 = 65.406391325 * std::pow(2.0, static_cast<double>(safeRoot) / 12.0);

    const double qTotal = 24.0 * std::log2(std::max(24.0, freqHz) / rootC2);
    const double oct = std::floor(qTotal / 24.0);
    double rem = qTotal - oct * 24.0;
    if (rem < 0.0) rem += 24.0;

    double bestQ = 0.0;
    double bestDist = 1e9;
    for (int o = -1; o <= 1; ++o)
    {
        for (int d = 0; d < 7; ++d)
        {
            const double cand = static_cast<double>(kScales[safeScale][d] + o * 24);
            const double dist = std::abs(cand - rem);
            if (dist < bestDist)
            {
                bestDist = dist;
                bestQ = oct * 24.0 + cand;
            }
        }
    }
    return std::clamp(rootC2 * std::pow(2.0, bestQ / 24.0), 48.0, 9600.0);
}
} // namespace

SayrBodyAudioProcessor::SayrBodyAudioProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "PARAMETERS", createParameterLayout())
{
    for (auto& m : atomicModes)
        m.store(0.0f);
    kernel = sayr_dream_create(48000.0);
    prepareToPlay(48000.0, 512);
}

SayrBodyAudioProcessor::~SayrBodyAudioProcessor()
{
    if (kernel != nullptr)
    {
        sayr_dream_destroy(kernel);
        kernel = nullptr;
    }
}

juce::AudioProcessorValueTreeState::ParameterLayout SayrBodyAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;

    p.push_back(std::make_unique<juce::AudioParameterInt>("geometry", "Forma", 0, 3, 0));
    p.push_back(std::make_unique<juce::AudioParameterInt>("material", "Material", 0, 4, 0));
    p.push_back(std::make_unique<juce::AudioParameterInt>("blendGeometry", "Segunda Forma", 0, 4, 0));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("morph", "Quimera", 0.0f, 1.0f, 0.0f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("abstraction", "Anomalia", 0.0f, 1.0f, 0.10f));

    p.push_back(std::make_unique<juce::AudioParameterFloat>("dimX", "Dimensão X", 0.2f, 4.0f, 1.2f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("dimY", "Dimensão Y", 0.2f, 4.0f, 0.8f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("dimZ", "Dimensão Z", 0.2f, 4.0f, 0.5f));

    p.push_back(std::make_unique<juce::AudioParameterFloat>("damping", "Amortecimento", 0.05f, 0.95f, 0.38f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("brightness", "Brilho", 0.10f, 1.0f, 0.65f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("resonance", "Ressonância", 0.0f, 2.0f, 1.15f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("durationSec", "Cauda RT60", 0.2f, 6.0f, 1.8f));

    p.push_back(std::make_unique<juce::AudioParameterFloat>("wetMix", "Mistura", 0.0f, 1.0f, 0.72f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("bodyGain", "Ganho Corpo", 0.0f, 1.8f, 1.05f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("fdnGain", "Ganho Espaço", 0.0f, 1.8f, 0.42f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("exciteGain", "Impulso", 0.1f, 2.0f, 1.0f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("bowAmount", "Arco Contínuo", 0.0f, 1.0f, 0.0f));

    p.push_back(std::make_unique<juce::AudioParameterBool>("freeze", "Congelar", false));
    p.push_back(std::make_unique<juce::AudioParameterBool>("pitchLock", "Afinar na Escala", false));
    p.push_back(std::make_unique<juce::AudioParameterInt>("rootPitchClass", "Tônica", 0, 11, 0));
    p.push_back(std::make_unique<juce::AudioParameterInt>("scaleIndex", "Escala", 0, 4, 0));
    p.push_back(std::make_unique<juce::AudioParameterBool>("bypass", "Bypass", false));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("outputTrimDb", "Ganho Saída", -12.0f, 6.0f, 0.0f));

    return { p.begin(), p.end() };
}

void SayrBodyAudioProcessor::prepareToPlay(double sampleRate, int /*samplesPerBlock*/)
{
    currentSampleRate = sampleRate > 8000.0 ? sampleRate : 48000.0;
    if (kernel != nullptr)
        sayr_dream_destroy(kernel);
    kernel = sayr_dream_create(currentSampleRate);

    // Reset biquad states
    mX1L.fill(0.0); mX2L.fill(0.0); mY1L.fill(0.0); mY2L.fill(0.0);
    mX1R.fill(0.0); mX2R.fill(0.0); mY1R.fill(0.0); mY2R.fill(0.0);
    outLpL = 0.0; outLpR = 0.0;

    // Prepare 8-ch Householder FDN (fixed-size buffer, zero reallocation)
    static constexpr std::array<size_t, kFdnCh> kPrimes { 353, 487, 641, 821, 1021, 1249, 1511, 1811 };
    const double srScale = currentSampleRate / 48000.0;
    for (size_t c = 0; c < kFdnCh; ++c)
    {
        fdnLen[c] = std::clamp<size_t>(static_cast<size_t>(static_cast<double>(kPrimes[c]) * srScale), 64, kFdnMaxLen - 1);
        fdnBuf[c].fill(0.0f);
        fdnPos[c] = 0;
        fdnLp[c] = 0.0;
    }

    syncKernelFromParameters();
}

void SayrBodyAudioProcessor::releaseResources()
{
    if (kernel != nullptr)
        sayr_dream_body_reset(kernel);
}

bool SayrBodyAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto& mainOut = layouts.getMainOutputChannelSet();
    return mainOut == juce::AudioChannelSet::mono() || mainOut == juce::AudioChannelSet::stereo();
}

float SayrBodyAudioProcessor::nextWhiteNoise()
{
    rngState ^= rngState << 13;
    rngState ^= rngState >> 17;
    rngState ^= rngState << 5;
    return (static_cast<float>(rngState & 0x00FFFFFFu) / 8388608.0f) - 1.0f;
}

void SayrBodyAudioProcessor::startKarplusPluck(float freqHz)
{
    exciterKind = 0;
    const float safeF = std::clamp(freqHz, 65.0f, 880.0f);
    pluckLen = std::clamp(static_cast<int>(currentSampleRate / safeF), 48, static_cast<int>(pluckDelay.size()) - 2);
    float prev = 0.0f;
    for (int i = 0; i < pluckLen; ++i)
    {
        const float w = nextWhiteNoise();
        prev = prev * 0.35f + w * 0.65f;
        pluckDelay[static_cast<size_t>(i)] = prev;
    }
    pluckPtr = 0;
    exciterTotal = static_cast<int>(currentSampleRate * 0.55);
    exciterRemaining = exciterTotal;
}

void SayrBodyAudioProcessor::syncKernelFromParameters()
{
    const int geomA = std::clamp(static_cast<int>(std::round(apvts.getRawParameterValue("geometry")->load())), 0, 3);
    const int blendRaw = std::clamp(static_cast<int>(std::round(apvts.getRawParameterValue("blendGeometry")->load())), 0, 4);
    const int mat = std::clamp(static_cast<int>(std::round(apvts.getRawParameterValue("material")->load())), 0, 4);
    const float dimX = apvts.getRawParameterValue("dimX")->load();
    const float dimY = apvts.getRawParameterValue("dimY")->load();
    const float dimZ = apvts.getRawParameterValue("dimZ")->load();
    const float morph = apvts.getRawParameterValue("morph")->load();
    const float abstraction = apvts.getRawParameterValue("abstraction")->load();
    const float damping = apvts.getRawParameterValue("damping")->load();
    const float brightness = apvts.getRawParameterValue("brightness")->load();
    const float durationSec = apvts.getRawParameterValue("durationSec")->load();
    const float wetMix = apvts.getRawParameterValue("wetMix")->load();
    const float exciteGain = apvts.getRawParameterValue("exciteGain")->load();
    const bool freeze = apvts.getRawParameterValue("freeze")->load() >= 0.5f;
    const bool pitchLock = apvts.getRawParameterValue("pitchLock")->load() >= 0.5f;
    const int rootPc = std::clamp(static_cast<int>(std::round(apvts.getRawParameterValue("rootPitchClass")->load())), 0, 11);
    const int scaleIdx = std::clamp(static_cast<int>(std::round(apvts.getRawParameterValue("scaleIndex")->load())), 0, 4);

    // 1. Modos físicos da Forma A + Fusão Quimérica com Forma B
    std::array<double, kNumModes> freqs {};
    computeGeometryModes(geomA, dimX, dimY, dimZ, freqs);

    if (blendRaw > 0 && morph > 0.002f)
    {
        const int geomB = blendRaw - 1;
        if (geomB != geomA)
        {
            std::array<double, kNumModes> freqsB {};
            computeGeometryModes(geomB, dimX, dimY, dimZ, freqsB);
            const double m = std::clamp(static_cast<double>(morph), 0.0, 1.0);
            for (size_t i = 0; i < kNumModes; ++i)
                freqs[i] = std::pow(std::max(30.0, freqs[i]), 1.0 - m) * std::pow(std::max(30.0, freqsB[i]), m);
        }
    }

    // 2. Perfis acústicos de alto contraste por Material
    // 0=Madeira Quente, 1=Vidro Oco, 2=Bronze Ressonante, 3=Pedra Escura, 4=Âmbar Suave
    static constexpr double kMatShift[5]   = { 0.80, 2.25, 1.52, 0.46, 1.08 };
    static constexpr double kMatQBase[5]   = { 16.0, 165.0, 128.0, 46.0, 68.0 };
    static constexpr double kMatTilt[5]    = { -0.95, 1.15, 0.75, -1.25, -0.12 };
    static constexpr double kMatInharm[5]  = { 0.000, 0.006, 0.022, -0.004, 0.002 };
    static constexpr double kMatBright[5]  = { 0.35, 0.98, 0.88, 0.18, 0.58 };

    std::array<double, kNumModes> weights {};
    const double sr = currentSampleRate;
    double weightSqSum = 0.0;

    // Formantes vocais dinâmicos para Âmbar (Coro Fantasma: oo -> ah -> ee conforme Brilho + Anomalia)
    const double vowelPos = std::clamp(static_cast<double>(brightness) * 0.75 + static_cast<double>(abstraction) * 0.45, 0.0, 1.0);
    const double formF1 = 300.0 + vowelPos * 460.0;
    const double formF2 = 760.0 + vowelPos * 1480.0;
    const double memBend = (geomA == 2 || blendRaw == 3) ? (1.0 + strikeEnv * (0.24 + static_cast<double>(abstraction) * 0.22)) : 1.0;

    for (size_t i = 0; i < kNumModes; ++i)
    {
        const double di = static_cast<double>(i);
        // Anomalia: dobra geométrica + deriva viva de LFO (canto de baleia / waterphone submerso)
        const double warp = 1.0 + static_cast<double>(abstraction) * 0.44 * std::sin((di + 1.0) * 2.399963 + abstraction * 3.14159);
        const double liveDrift = 1.0 + static_cast<double>(abstraction) * 0.065 * std::sin(lfoPhase * (0.42 + di * 0.17) + di * 1.618);
        const double inharm = 1.0 + kMatInharm[mat] * di * (1.0 + 0.08 * di);
        double f = freqs[i] * kMatShift[mat] * warp * inharm * liveDrift * memBend;

        // Bronze Gamelan (Ombak): batimento acústico natural entre modos pares e ímpares
        if (mat == 2)
            f += (i % 2 == 0 ? 3.2 : -3.2) * (0.65 + static_cast<double>(abstraction));

        if (pitchLock)
            f = quantizeToScale24TET(f, rootPc, scaleIdx);

        f = std::clamp(f, 44.0, sr * 0.42);
        freqs[i] = f;

        // Bandpass modal com alto contraste de Q entre madeira seca (Q=16) e vidro cantante (Q=180)
        const double w0 = (kTwoPi * f) / sr;
        const double freezeMul = freeze ? 6.0 : 1.0;
        const double pitchLockMul = pitchLock ? 2.35 : 1.0;
        const double q = std::clamp(
            kMatQBase[mat] * freezeMul * pitchLockMul * (1.42 - static_cast<double>(damping) * 0.92) / (1.0 + di * 0.035),
            5.0, 540.0);
        const double alpha = std::sin(w0) / (2.0 * q);
        const double a0 = 1.0 + alpha;
        const double lowMakeup = std::clamp(std::sqrt(380.0 / std::max(55.0, f)), 0.65, 2.50);

        mB0[i] = ((q * alpha) / a0) * lowMakeup;
        mA1[i] = (-2.0 * std::cos(w0)) / a0;
        mA2[i] = (1.0 - alpha) / a0;

        // Inclinação espectral + formantes vocais de Coro Fantasma (Âmbar) e brilho cristalino (Vidro)
        const double normIdx = (di + 1.0) / static_cast<double>(kNumModes);
        const double tiltExp = (static_cast<double>(brightness) - 0.55) * 1.20 + kMatTilt[mat];
        double tilt = std::clamp(std::pow(normIdx, tiltExp), 0.06, 5.2);
        if (mat == 4)
        {
            const double g1 = std::exp(-0.5 * std::pow((f - formF1) / 145.0, 2.0));
            const double g2 = std::exp(-0.5 * std::pow((f - formF2) / 260.0, 2.0));
            tilt *= (0.45 + 2.6 * (g1 + 0.85 * g2));
        }
        else if (mat == 1 && i < 2)
        {
            tilt *= 0.30;
        }
        const double w = tilt / std::sqrt(di + 1.0);
        weights[i] = w;
        weightSqSum += w * w;
        mPanL[i] = (i % 2 == 0) ? 0.90 : 0.38;
        mPanR[i] = (i % 2 == 0) ? 0.38 : 0.90;
    }

    const double normGain = 1.55 / std::max(0.35, std::sqrt(weightSqSum));
    for (size_t i = 0; i < kNumModes; ++i)
        mAmp[i] = weights[i] * normGain;

    // Mantém o kernel C sincronizado para exportação de IR .wav 24-bit
    if (kernel != nullptr)
    {
        const float fdnFb = std::clamp(0.12f + ((durationSec - 0.2f) / 5.8f) * 0.80f, 0.0f, 0.92f);
        sayr_dream_body_set_custom_modes(
            kernel, freqs.data(), weights.data(),
            static_cast<float>(kMatQBase[mat] / 24.0), damping, fdnFb,
            static_cast<float>(kMatBright[mat]), wetMix, exciteGain, freeze ? 1 : 0);
    }
}

void SayrBodyAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    const int numCh = buffer.getNumChannels();
    if (numSamples <= 0 || numCh <= 0)
        return;

    // Avança LFO orgânico de deriva (Anomalia) e decaimento do bend de membrana
    lfoPhase += kTwoPi * (static_cast<double>(numSamples) / currentSampleRate) * 0.24;
    if (lfoPhase > 1e6) lfoPhase -= 1e6;
    strikeEnv *= std::exp(-static_cast<double>(numSamples) / (currentSampleRate * 0.22));

    syncKernelFromParameters();

    // MIDI Note-On dispara dedilhado Karplus-Strong afinado na nota recebida
    for (const auto meta : midiMessages)
    {
        const auto msg = meta.getMessage();
        if (msg.isNoteOn())
        {
            strikeEnv = 1.0;
            startKarplusPluck(static_cast<float>(juce::MidiMessage::getMidiNoteInHertz(msg.getNoteNumber())));
        }
    }

    // Disparo pela interface (0=Pulso/Dedilhar, 1=Impulso de Baqueta, 2=Sopro Espectral)
    const int trig = pendingExciterType.exchange(-1);
    if (trig >= 0)
    {
        exciterKind = trig;
        strikeEnv = 1.0;
        if (trig == 1)
        {
            exciterTotal = std::max(16, static_cast<int>(currentSampleRate * 0.005));
            exciterRemaining = exciterTotal;
        }
        else if (trig == 2)
        {
            exciterTotal = static_cast<int>(currentSampleRate * 0.26);
            exciterRemaining = exciterTotal;
        }
        else
        {
            const float dimX = apvts.getRawParameterValue("dimX")->load();
            startKarplusPluck(std::clamp(220.0f / std::max(0.45f, dimX * 0.85f), 98.0f, 392.0f));
        }
    }

    // Loop rítmico microtonal 24-TET usando a Escala e Tônica selecionadas
    if (loopEnabled.load())
    {
        static constexpr double kBaseSeq[8] = { 130.81, 146.83, 164.81, 174.61, 196.0, 220.0, 174.61, 146.83 };
        loopSampleCounter += static_cast<double>(numSamples);
        const double period = currentSampleRate * 0.72;
        if (loopSampleCounter >= period)
        {
            loopSampleCounter -= period;
            strikeEnv = 0.92;
            const int rootPc = std::clamp(static_cast<int>(std::round(apvts.getRawParameterValue("rootPitchClass")->load())), 0, 11);
            const int scaleIdx = std::clamp(static_cast<int>(std::round(apvts.getRawParameterValue("scaleIndex")->load())), 0, 4);
            const double fNote = quantizeToScale24TET(kBaseSeq[loopStep % 8], rootPc, scaleIdx);
            startKarplusPluck(static_cast<float>(fNote));
            loopStep = (loopStep + 1) % 8;
        }
    }

    const int mat = std::clamp(static_cast<int>(std::round(apvts.getRawParameterValue("material")->load())), 0, 4);
    const float brightness = apvts.getRawParameterValue("brightness")->load();
    const float damping = apvts.getRawParameterValue("damping")->load();
    const float resonance = apvts.getRawParameterValue("resonance")->load();
    const float durationSec = apvts.getRawParameterValue("durationSec")->load();
    const float wetMix = apvts.getRawParameterValue("wetMix")->load();
    const float bodyGain = apvts.getRawParameterValue("bodyGain")->load();
    const float fdnGain = apvts.getRawParameterValue("fdnGain")->load();
    const float exciteGain = apvts.getRawParameterValue("exciteGain")->load();
    const float bowAmt = apvts.getRawParameterValue("bowAmount")->load();
    const bool freeze = apvts.getRawParameterValue("freeze")->load() >= 0.5f;
    const bool bypassed = apvts.getRawParameterValue("bypass")->load() >= 0.5f;
    const float trimLin = std::pow(10.0f, apvts.getRawParameterValue("outputTrimDb")->load() / 20.0f);

    static constexpr double kMatFdnBright[5] = { 0.42, 0.95, 0.84, 0.24, 0.58 };
    const double lpOutCoeff = std::clamp(0.08 + static_cast<double>(brightness) * 0.72 * (0.55 + 0.45 * kMatFdnBright[mat]), 0.05, 0.95);
    const double fdnFb = freeze ? 0.992 : std::clamp(0.14 + ((durationSec - 0.2) / 5.8) * 0.78, 0.0, 0.92);
    const double fdnLpCoeff = 1.0 - std::exp(-kTwoPi * std::clamp(900.0 + kMatFdnBright[mat] * 11000.0 * (1.15 - damping * 0.65), 400.0, currentSampleRate * 0.42) / currentSampleRate);

    const float* inL = buffer.getReadPointer(0);
    const float* inR = numCh > 1 ? buffer.getReadPointer(1) : inL;
    float* dstL = buffer.getWritePointer(0);
    float* dstR = numCh > 1 ? buffer.getWritePointer(1) : nullptr;

    float blockInPeak = 0.0f;
    float blockOutPeak = 0.0f;

    for (int i = 0; i < numSamples; ++i)
    {
        const double extL = std::isfinite(inL[i]) ? std::clamp(static_cast<double>(inL[i]), -4.0, 4.0) : 0.0;
        const double extR = std::isfinite(inR[i]) ? std::clamp(static_cast<double>(inR[i]), -4.0, 4.0) : 0.0;

        // 1. Excitador interno (NUNCA vaza seco na saída — entra 100% no banco modal!)
        double exc = 0.0;
        if (exciterRemaining > 0)
        {
            const double progress = 1.0 - static_cast<double>(exciterRemaining) / static_cast<double>(std::max(1, exciterTotal));
            if (exciterKind == 1)
            {
                // Baqueta acústica limpa (meio-cosseno suave de 5 ms: excita os 16 modos com corpo cheio e zero chiado)
                const double s = std::sin(progress * 3.14159265);
                exc = s * s * 1.45;
            }
            else if (exciterKind == 2)
            {
                // Sopro de tubo vocal varrido (ruído rosa + filtro passa-baixas dinâmico que abre e fecha como respiração)
                const float w = nextWhiteNoise();
                pinkB0 = 0.997f * pinkB0 + w * 0.029f;
                pinkB1 = 0.985f * pinkB1 + w * 0.032f;
                pinkB2 = 0.950f * pinkB2 + w * 0.048f;
                const double rawBreath = static_cast<double>(pinkB0 + pinkB1 + pinkB2);
                const double sweep = 0.04 + 0.34 * std::sin(progress * 3.14159265);
                breathLp += sweep * (rawBreath - breathLp);
                const double env = std::sin(progress * 3.14159265) * (1.0 - progress * 0.25);
                exc = (breathLp * 0.72 + (rawBreath - breathLp) * 0.28) * env * 0.95;
            }
            else
            {
                // Corda Karplus-Strong com zumbido simpático (jawari de sitar/oud)
                const int nextPtr = (pluckPtr + 1) % pluckLen;
                const float s = 0.4972f * (pluckDelay[static_cast<size_t>(pluckPtr)] + pluckDelay[static_cast<size_t>(nextPtr)]);
                pluckDelay[static_cast<size_t>(pluckPtr)] = s;
                pluckPtr = nextPtr;
                const double sd = static_cast<double>(s);
                exc = (sd + 0.24 * sd * std::abs(sd)) * 0.82;
            }
            --exciterRemaining;
        }

        // Arco contínuo (Velvet Bow)
        if (bowAmt > 0.005f)
        {
            const float w = nextWhiteNoise();
            bowB0 = 0.996f * bowB0 + w * 0.032f;
            bowB1 = 0.982f * bowB1 + w * 0.038f;
            bowB2 = 0.940f * bowB2 + w * 0.052f;
            exc += static_cast<double>(bowB0 + bowB1 + bowB2) * static_cast<double>(bowAmt) * 0.32;
        }

        const double driveL = (extL + exc) * static_cast<double>(exciteGain);
        const double driveR = (extR + exc) * static_cast<double>(exciteGain);
        blockInPeak = std::max(blockInPeak, static_cast<float>(std::max(std::abs(driveL), std::abs(driveR))));

        if (bypassed)
        {
            const float bL = std::clamp(static_cast<float>(extL + exc) * trimLin, -0.95f, 0.95f);
            const float bR = std::clamp(static_cast<float>(extR + exc) * trimLin, -0.95f, 0.95f);
            dstL[i] = bL;
            if (dstR != nullptr) dstR[i] = bR;
            blockOutPeak = std::max(blockOutPeak, std::max(std::abs(bL), std::abs(bR)));
            continue;
        }

        // 2. Banco Modal Estéreo de 16 Ressonadores Bandpass Constant-Peak (à prova de NaN)
        double sumL = 0.0;
        double sumR = 0.0;
        const double excScaled = exc * static_cast<double>(exciteGain);
        const double excitL = freeze ? excScaled : driveL;
        const double excitR = freeze ? excScaled : driveR;

        for (size_t m = 0; m < kNumModes; ++m)
        {
            const double b0 = mB0[m];
            const double a1 = mA1[m];
            const double a2 = mA2[m];

            double yL = b0 * (excitL - mX2L[m]) - a1 * mY1L[m] - a2 * mY2L[m];
            mX2L[m] = mX1L[m]; mX1L[m] = excitL;
            mY2L[m] = mY1L[m]; mY1L[m] = std::isfinite(yL) ? std::clamp(yL, -8.0, 8.0) : 0.0;

            double yR = b0 * (excitR - mX2R[m]) - a1 * mY1R[m] - a2 * mY2R[m];
            mX2R[m] = mX1R[m]; mX1R[m] = excitR;
            mY2R[m] = mY1R[m]; mY1R[m] = std::isfinite(yR) ? std::clamp(yR, -8.0, 8.0) : 0.0;

            const double a = mAmp[m];
            sumL += (mY1L[m] * mPanL[m] + mY1R[m] * (1.0 - mPanL[m])) * a;
            sumR += (mY1R[m] * mPanR[m] + mY1L[m] * (1.0 - mPanR[m])) * a;
        }

        // Acoplamento cruzado não-linear (bandas laterais alienígenas quando Anomalia > 18%)
        const double absAmt = static_cast<double>(apvts.getRawParameterValue("abstraction")->load());
        if (absAmt > 0.18)
        {
            const double ringGain = (absAmt - 0.18) * 0.55;
            double ringL = 0.0, ringR = 0.0;
            for (size_t m = 0; m < 8; ++m)
            {
                ringL += mY1L[m] * mY1L[m + 5] * mAmp[m];
                ringR += mY1R[m] * mY1R[m + 7] * mAmp[m];
            }
            sumL += std::clamp(ringL, -1.5, 1.5) * ringGain;
            sumR += std::clamp(ringR, -1.5, 1.5) * ringGain;
        }

        if (!std::isfinite(outLpL)) outLpL = 0.0;
        if (!std::isfinite(outLpR)) outLpR = 0.0;
        outLpL += lpOutCoeff * (sumL - outLpL);
        outLpR += lpOutCoeff * (sumR - outLpR);
        const double effRes = std::max(0.25, static_cast<double>(resonance));
        // Menos saturação no banco modal para preservar o contraste puro de timbre e decaimento entre Materiais
        const double modalL = std::tanh(outLpL * effRes * 1.25);
        const double modalR = std::tanh(outLpR * effRes * 1.25);

        // 3. Cauda Espacial FDN 8 canais (Householder) com modulação submersa + halo de oitava fantasma
        const double warbleDepth = 0.35 + absAmt * 7.5;
        std::array<double, kFdnCh> fRead {};
        double fMean = 0.0;
        for (size_t c = 0; c < kFdnCh; ++c)
        {
            const size_t len = std::clamp<size_t>(fdnLen[c], 64, kFdnMaxLen - 1);
            if (fdnPos[c] >= len) fdnPos[c] = 0;
            const double modOffset = (std::sin(lfoPhase * (0.37 + static_cast<double>(c) * 0.13) + static_cast<double>(c) * 1.1) + 1.0) * 0.5 * warbleDepth;
            const double rPos = std::fmod(static_cast<double>(fdnPos[c]) + static_cast<double>(len) - modOffset, static_cast<double>(len));
            const size_t i0 = static_cast<size_t>(rPos) % len;
            const size_t i1 = (i0 + 1) % len;
            const double frac = rPos - std::floor(rPos);
            const double s0 = std::isfinite(fdnBuf[c][i0]) ? static_cast<double>(fdnBuf[c][i0]) : 0.0;
            const double s1 = std::isfinite(fdnBuf[c][i1]) ? static_cast<double>(fdnBuf[c][i1]) : 0.0;
            const double raw = s0 + (s1 - s0) * frac;
            if (!std::isfinite(fdnLp[c])) fdnLp[c] = 0.0;
            fdnLp[c] += fdnLpCoeff * (raw - fdnLp[c]);
            fRead[c] = fdnLp[c];
            fMean += fRead[c];
        }
        fMean *= (2.0 / static_cast<double>(kFdnCh));

        // Halo de oitava fantasma (retificação suave sem DC injetada nos canais 2 e 5 da FDN quando Anomalia > 14%)
        const double modalMono = 0.5 * (modalL + modalR);
        const double octRaw = std::abs(modalMono);
        if (!std::isfinite(shimmerDc)) shimmerDc = 0.0;
        shimmerDc += 0.008 * (octRaw - shimmerDc);
        const double ghostOctave = (absAmt > 0.14) ? (octRaw - shimmerDc) * (absAmt - 0.14) * 0.52 : 0.0;

        double fdnL = 0.0;
        double fdnR = 0.0;
        for (size_t c = 0; c < kFdnCh; ++c)
        {
            const size_t len = std::clamp<size_t>(fdnLen[c], 64, kFdnMaxLen - 1);
            const double mixed = fRead[c] - fMean;
            const double shimmerIn = (c == 2 || c == 5) ? ghostOctave : 0.0;
            const double inject = freeze ? 0.0 : (modalMono * 0.28 + shimmerIn);
            const double nextFdn = std::tanh(inject + mixed * fdnFb);
            fdnBuf[c][fdnPos[c]] = std::isfinite(nextFdn) ? static_cast<float>(nextFdn) : 0.0f;
            fdnPos[c] = (fdnPos[c] + 1) % len;
            if ((c & 1) == 0) fdnL += fRead[c];
            else fdnR += fRead[c];
        }

        // 4. Mistura Final: áudio externo respeita wetMix; excitador interno sai 100% pelo corpo ressonante!
        const double effBody = std::max(0.25, static_cast<double>(bodyGain));
        const double wetL = modalL * effBody + (fdnL * 0.28) * static_cast<double>(fdnGain);
        const double wetR = modalR * effBody + (fdnR * 0.28) * static_cast<double>(fdnGain);

        const double dryMix = 1.0 - static_cast<double>(wetMix);
        const double mixL = extL * dryMix + wetL * std::max(0.45, static_cast<double>(wetMix));
        const double mixR = extR * dryMix + wetR * std::max(0.45, static_cast<double>(wetMix));

        const double rawOutL = std::tanh(mixL * static_cast<double>(trimLin)) * 0.92;
        const double rawOutR = std::tanh(mixR * static_cast<double>(trimLin)) * 0.92;
        const float oL = std::isfinite(rawOutL) ? static_cast<float>(rawOutL) : 0.0f;
        const float oR = std::isfinite(rawOutR) ? static_cast<float>(rawOutR) : 0.0f;
        dstL[i] = oL;
        if (dstR != nullptr) dstR[i] = oR;
        blockOutPeak = std::max(blockOutPeak, std::max(std::abs(oL), std::abs(oR)));
    }

    atomicInPeak.store(blockInPeak * 0.35f + atomicInPeak.load() * 0.65f);
    atomicOutPeak.store(blockOutPeak * 0.35f + atomicOutPeak.load() * 0.65f);

    for (size_t m = 0; m < kNumModes; ++m)
    {
        const float cur = std::min(1.0f, static_cast<float>(0.5 * (std::abs(mY1L[m]) + std::abs(mY1R[m])) * mAmp[m] * 3.8));
        const float prev = atomicModes[m].load();
        atomicModes[m].store(std::max(cur, prev * 0.84f));
    }
}

void SayrBodyAudioProcessor::triggerExciter(int type)
{
    pendingExciterType.store(std::clamp(type, 0, 2));
}

void SayrBodyAudioProcessor::setLoopEnabled(bool enabled)
{
    loopEnabled.store(enabled);
    if (enabled)
        loopSampleCounter = currentSampleRate * 0.74;
}

int SayrBodyAudioProcessor::getNumPrograms() { return kNumFactoryPresets; }
int SayrBodyAudioProcessor::getCurrentProgram() { return currentPresetIndex; }

const juce::String SayrBodyAudioProcessor::getProgramName(int index)
{
    if (index >= 0 && index < kNumFactoryPresets)
        return juce::String::fromUTF8(kFactoryPresets[index].name);
    return "Default";
}

void SayrBodyAudioProcessor::setCurrentProgram(int index)
{
    applyFactoryPreset(index);
}

void SayrBodyAudioProcessor::setParameterFromUI(const juce::String& paramId, double value)
{
    if (auto* param = apvts.getParameter(paramId))
    {
        const float norm = param->convertTo0to1(static_cast<float>(value));
        param->beginChangeGesture();
        param->setValueNotifyingHost(std::clamp(norm, 0.0f, 1.0f));
        param->endChangeGesture();
    }
}

void SayrBodyAudioProcessor::applyFactoryPreset(int index)
{
    if (index < 0 || index >= kNumFactoryPresets)
        return;
    currentPresetIndex = index;
    const auto& pr = kFactoryPresets[index];
    setParameterFromUI("geometry", pr.geometry);
    setParameterFromUI("material", pr.material);
    setParameterFromUI("blendGeometry", pr.blendGeometry);
    setParameterFromUI("morph", pr.morph);
    setParameterFromUI("abstraction", pr.abstraction);
    setParameterFromUI("dimX", pr.dimX);
    setParameterFromUI("dimY", pr.dimY);
    setParameterFromUI("dimZ", pr.dimZ);
    setParameterFromUI("damping", pr.damping);
    setParameterFromUI("brightness", pr.brightness);
    setParameterFromUI("resonance", pr.resonance);
    setParameterFromUI("durationSec", pr.durationSec);
    setParameterFromUI("wetMix", pr.wetMix);
    setParameterFromUI("bowAmount", pr.bowAmount);
    setParameterFromUI("freeze", pr.freeze ? 1.0 : 0.0);
    setParameterFromUI("pitchLock", pr.pitchLock ? 1.0 : 0.0);
    setParameterFromUI("scaleIndex", pr.scaleIndex);
    setParameterFromUI("rootPitchClass", pr.rootPitchClass);
    triggerExciter(1);
}

void SayrBodyAudioProcessor::transmuteRandom()
{
    auto& r = juce::Random::getSystemRandom();
    const int g1 = r.nextInt(4);
    int g2 = r.nextInt(4);
    if (g2 == g1) g2 = (g1 + 1) % 4;
    setParameterFromUI("geometry", g1);
    setParameterFromUI("blendGeometry", g2 + 1);
    setParameterFromUI("material", r.nextInt(5));
    setParameterFromUI("morph", 0.20 + r.nextDouble() * 0.65);
    setParameterFromUI("abstraction", 0.18 + r.nextDouble() * 0.72);
    setParameterFromUI("dimX", 0.4 + r.nextDouble() * 2.8);
    setParameterFromUI("dimY", 0.4 + r.nextDouble() * 2.4);
    setParameterFromUI("dimZ", 0.3 + r.nextDouble() * 2.0);
    setParameterFromUI("damping", 0.12 + r.nextDouble() * 0.58);
    setParameterFromUI("brightness", 0.30 + r.nextDouble() * 0.65);
    setParameterFromUI("resonance", 0.90 + r.nextDouble() * 0.85);
    setParameterFromUI("durationSec", 0.8 + r.nextDouble() * 3.8);
    triggerExciter(1);
}

juce::String SayrBodyAudioProcessor::exportIRWavToFile(const juce::File& targetFile)
{
    if (kernel == nullptr)
        return "Motor DSP inativo";

    const int sr = static_cast<int>(currentSampleRate > 8000.0 ? currentSampleRate : 48000.0);
    const int taps = std::clamp(static_cast<int>(sr * 2.5), sr / 2, sr * 4);
    std::vector<float> mono(static_cast<size_t>(taps), 0.0f);
    const int rendered = sayr_dream_body_render_ir(kernel, mono.data(), taps);
    if (rendered <= 0)
        return "Falha ao renderizar IR";

    juce::AudioBuffer<float> irBuf(1, rendered);
    irBuf.copyFrom(0, 0, mono.data(), rendered);

    if (targetFile.existsAsFile())
        targetFile.deleteFile();

    juce::WavAudioFormat wavFormat;
    if (auto stream = std::unique_ptr<juce::FileOutputStream>(targetFile.createOutputStream()))
    {
        if (auto writer = std::unique_ptr<juce::AudioFormatWriter>(
                wavFormat.createWriterFor(stream.get(), static_cast<double>(sr), 1, 24, {}, 0)))
        {
            stream.release();
            writer->writeFromAudioSampleBuffer(irBuf, 0, rendered);
            return "IR 24-bit salva: " + targetFile.getFileName();
        }
    }
    return "Erro ao gravar arquivo WAV";
}

juce::var SayrBodyAudioProcessor::buildStateObject() const
{
    auto* obj = new juce::DynamicObject();
    static const char* kIds[] = {
        "geometry", "material", "blendGeometry", "morph", "abstraction",
        "dimX", "dimY", "dimZ", "damping", "brightness", "resonance",
        "durationSec", "wetMix", "bodyGain", "fdnGain", "exciteGain",
        "bowAmount", "freeze", "pitchLock", "rootPitchClass", "scaleIndex",
        "bypass", "outputTrimDb"
    };
    for (const char* id : kIds)
    {
        if (auto* v = apvts.getRawParameterValue(id))
            obj->setProperty(id, static_cast<double>(v->load()));
    }
    obj->setProperty("loopOn", loopEnabled.load());
    obj->setProperty("presetIndex", currentPresetIndex);

    juce::Array<juce::var> presetNames;
    for (int i = 0; i < kNumFactoryPresets; ++i)
        presetNames.add(juce::String::fromUTF8(kFactoryPresets[i].name));
    obj->setProperty("presets", presetNames);

    return juce::var(obj);
}

SayrBodyAudioProcessor::Telemetry SayrBodyAudioProcessor::getTelemetry() const
{
    Telemetry t;
    t.inPeak = atomicInPeak.load();
    t.outPeak = atomicOutPeak.load();
    t.loopOn = loopEnabled.load();
    for (size_t i = 0; i < kNumModes; ++i)
        t.modes[i] = atomicModes[i].load();
    return t;
}

void SayrBodyAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    if (auto xml = state.createXml())
        copyXmlToBinary(*xml, destData);
}

void SayrBodyAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary(data, sizeInBytes))
    {
        if (xml->hasTagName(apvts.state.getType()))
        {
            apvts.replaceState(juce::ValueTree::fromXml(*xml));
            // Nunca iniciar congelado com ressonador vazio (causaria silêncio ao abrir o Standalone)
            setParameterFromUI("freeze", 0.0);
            setParameterFromUI("bypass", 0.0);
        }
    }
}

juce::AudioProcessorEditor* SayrBodyAudioProcessor::createEditor()
{
    return new SayrBodyAudioProcessorEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SayrBodyAudioProcessor();
}
