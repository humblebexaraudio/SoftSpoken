// SoftSpoken — vocal de-esser and de-plosive with a Learn (analysis) pass.
// Plain C++17, no JUCE dependency, so it can be tested on its own.
//
// Signal flow (per sample):
//   detector (mono sum, ahead of the audio by the lookahead)
//     ├─ full band (HP 80 Hz)                 ─┐
//     ├─ sibilance band (HP at 0.7 × Freq)     ─┼─ envelopes → sibilance gain reduction
//     ├─ low band (LP 120 Hz)                  ─┐
//     └─ voice body (300 Hz – 3 kHz)           ─┴─ envelopes → plosive amount (0..1)
//   audio (delayed by the lookahead)
//     → de-ess: dynamic bell at Freq (Band) or dynamic high shelf (Wide)
//     → de-plosive: 4-pole high-pass whose cutoff sweeps up to Cutoff during a pop
//     → listen / output trim
//
// Learn: while learning, frames of 5 ms are classified as sibilant, voiced or plosive.
// Filter banks measure where the sibilance energy peaks and where the pop energy sits,
// and level histograms give thresholds. finalize() turns that into suggested settings.
#pragma once

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <vector>

namespace softspoken {

constexpr float kPi = 3.14159265358979f;

inline float dbToGain (float db)      { return std::pow (10.0f, db * 0.05f); }
inline float powerToDb (float p)      { return 10.0f * std::log10 (std::max (p, 1.0e-12f)); }   // floor −120 dB
inline float smoothstep (float x, float a, float b)
{
    const float t = std::clamp ((x - a) / (b - a), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}
inline float onePole (float ms, double sr)
{
    return 1.0f - (float) std::exp (-1.0 / (std::max (ms, 0.001f) * 0.001 * sr));
}

//==============================================================================
// Tunables
constexpr float kLookaheadMs     = 5.0f;     // audio delay so detection leads the audio
constexpr float kIdleHpHz        = 10.0f;    // de-plosive filter rests here (inaudible)
constexpr float kDetFullHpHz     = 80.0f;    // full-band detector ignores rumble and pops
constexpr float kDetHfRatio      = 0.7f;     // sibilance detector HP = 0.7 × Freq
constexpr float kDetLfHz         = 120.0f;   // plosive detector low band
constexpr float kBodyLoHz        = 300.0f;   // voice body band (plosive reference)
constexpr float kBodyHiHz        = 3000.0f;
constexpr float kDetAttackMs     = 0.5f;     // detector envelopes (mean square)
constexpr float kDetReleaseMs    = 15.0f;
constexpr float kSibAttackMs     = 1.0f;     // de-ess gain ballistics
constexpr float kSibReleaseMs    = 45.0f;
constexpr float kPlosAttackMs    = 0.5f;     // de-plosive ballistics
constexpr float kPlosReleaseMs   = 70.0f;
constexpr float kSibSlope        = 0.75f;    // dB of cut per dB over threshold (before Range limits it)
constexpr float kSibRatioLo      = -14.0f;   // HF/full ratio where sibilance-likeness starts …
constexpr float kSibRatioHi      = -6.0f;    // … and where it is fully "an S"
constexpr float kPlosRatioLo     = 0.0f;     // LF/body ratio where pop-likeness starts …
constexpr float kPlosRatioHi     = 8.0f;     // … and where it is fully "a pop"
constexpr float kPlosSpanDb      = 10.0f;    // dB over threshold for the full cutoff sweep
constexpr float kBellQ           = 1.0f;
constexpr float kWideCornerRatio = 0.7f;     // Wide mode shelf corner = 0.7 × Freq
constexpr float kHopMs           = 5.0f;     // learning frame
constexpr float kActiveDb        = -55.0f;   // below this a frame is silence
constexpr float kHistoryHz       = 100.0f;   // display history rate

//==============================================================================
// TPT state-variable filter (Zavalishin / Simper). Stable under fast modulation.
struct Svf
{
    float g = 0, k = 1.41421356f, a1 = 0, a2 = 0, a3 = 0;
    float ic1 = 0, ic2 = 0;
    float lp = 0, bp = 0, hp = 0;

    void set (float fc, float q, double sr)
    {
        fc = std::clamp (fc, 1.0f, (float) (sr * 0.49));
        g  = (float) std::tan (kPi * fc / sr);
        k  = 1.0f / q;
        a1 = 1.0f / (1.0f + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
    }
    // Set from a precomputed g = tan(pi fc / sr) (used when g changes every sample).
    void setG (float gIn, float q)
    {
        g  = gIn;
        k  = 1.0f / q;
        a1 = 1.0f / (1.0f + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
    }
    void reset() { ic1 = ic2 = lp = bp = hp = 0; }

    inline void tick (float v0)
    {
        const float v3 = v0 - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.0f * v1 - ic1;
        ic2 = 2.0f * v2 - ic2;
        lp = v2;
        bp = v1;
        hp = v0 - k * v1 - v2;
    }
    inline float bandUnity() const { return k * bp; }   // band-pass, 0 dB at centre
};

// Mean-square envelope with separate attack/release.
struct EnvMs
{
    float v = 0, att = 1, rel = 1;
    void setup (float atkMs, float relMs, double sr) { att = onePole (atkMs, sr); rel = onePole (relMs, sr); }
    inline float tick (float x)
    {
        const float p = x * x;
        v += (p > v ? att : rel) * (p - v);
        return v;
    }
};

//==============================================================================
struct Params
{
    bool  essOn          = true;
    float essThresholdDb = -32.0f;   // −60 … 0   HF level where de-essing starts
    float essRangeDb     = 8.0f;     // 0 … 24    most it will cut
    float essFreqHz      = 6500.0f;  // 2 … 12 kHz
    int   essMode        = 0;        // 0 = Band (dynamic bell), 1 = Wide (dynamic high shelf)

    bool  plosOn          = true;
    float plosThresholdDb = -30.0f;  // −60 … 0   low-band level where de-popping starts
    float plosCutoffHz    = 150.0f;  // 60 … 400  how high the high-pass sweeps on a pop

    int   listen   = 0;              // 0 off, 1 = hear removed sibilance, 2 = hear removed pops
    float outputDb = 0.0f;           // −24 … +24
};

struct Suggestion
{
    bool  hasSibilance = false, hasPlosives = false;
    float essFreqHz = 6500, essThresholdDb = -32, essRangeDb = 8;
    float plosThresholdDb = -30, plosCutoffHz = 150;
    int   sibilantFrames = 0, plosiveEvents = 0;
    float activeSeconds = 0;
};

//==============================================================================
// Learn: collects statistics on a mono detector signal.
class Learner
{
public:
    static constexpr int kSibBands  = 14;    // 2 … 12 kHz, log spaced
    static constexpr int kPlosBands = 6;     // 30 … 300 Hz, log spaced
    static constexpr int kBins      = 240;   // −120 … 0 dB in 0.5 dB steps

    void prepare (double sampleRate)
    {
        sr = sampleRate;
        hop = std::max (1, (int) std::lround (kHopMs * 0.001 * sr));
        for (int b = 0; b < kSibBands; ++b)
        {
            sibFreq[b] = 2000.0f * std::pow (6.0f, (float) b / (kSibBands - 1));
            sibBank[b].set (std::min (sibFreq[b], (float) (sr * 0.45)), 5.0f, sr);
        }
        for (int b = 0; b < kPlosBands; ++b)
        {
            plosFreq[b] = 30.0f * std::pow (10.0f, (float) b / (kPlosBands - 1));
            plosBank[b].set (plosFreq[b], 2.0f, sr);
        }
        hf1.set (3000.0f, 0.7071f, sr);
        hf2.set (3000.0f, 0.7071f, sr);
        reset();
    }

    void reset()
    {
        for (auto& f : sibBank)  f.reset();
        for (auto& f : plosBank) f.reset();
        hf1.reset(); hf2.reset();
        fullAcc = hfDetAcc = lfAcc = bodyAcc = hfAcc = 0;
        sibAcc.fill (0); plosAcc.fill (0);
        sibSpec.fill (0); plosSpec.fill (0);
        for (auto& h : sibCumHist) h.fill (0);
        sibFullHist.fill (0); voicedFullHist.fill (0);
        voicedLfHist.fill (0); plosLfHist.fill (0);
        offsetSum = 0; offsetN = 0;
        counter = 0; activeHops = 0; sibFrames = 0; plosEvents = 0; inPop = false; loudRef = -120.0f;
    }

    // x = detector sample; the others are the main detector's band-filtered samples.
    inline void tick (float x, float full, float hfDet, float lf, float body, float essFreqNow)
    {
        fullAcc += full * full; hfDetAcc += hfDet * hfDet; lfAcc += lf * lf; bodyAcc += body * body;
        for (int b = 0; b < kSibBands; ++b)  { sibBank[b].tick (x);  const float y = sibBank[b].bandUnity();  sibAcc[b]  += y * y; }
        for (int b = 0; b < kPlosBands; ++b) { plosBank[b].tick (x); const float y = plosBank[b].bandUnity(); plosAcc[b] += y * y; }
        hf1.tick (x);
        hf2.tick (hf1.hp);
        hfAcc += hf2.hp * hf2.hp;

        if (++counter < hop) return;
        counter = 0;
        const float inv = 1.0f / (float) hop;
        endFrame (fullAcc * inv, hfDetAcc * inv, lfAcc * inv, bodyAcc * inv, hfAcc * inv, essFreqNow);
        sibAcc.fill (0); plosAcc.fill (0);
        fullAcc = hfDetAcc = lfAcc = bodyAcc = hfAcc = 0;
    }

    int   sibilantFrames() const { return sibFrames; }
    int   plosiveEvents()  const { return plosEvents; }
    float activeSeconds()  const { return activeHops * kHopMs * 0.001f; }

    Suggestion finalize (const Params& current) const
    {
        Suggestion s;
        s.sibilantFrames  = sibFrames;
        s.plosiveEvents   = plosEvents;
        s.activeSeconds   = activeSeconds();
        s.essFreqHz       = current.essFreqHz;
        s.essThresholdDb  = current.essThresholdDb;
        s.essRangeDb      = current.essRangeDb;
        s.plosThresholdDb = current.plosThresholdDb;
        s.plosCutoffHz    = current.plosCutoffHz;

        // ---- Sibilance -------------------------------------------------------
        if (sibFrames >= 12)   // at least 60 ms of S sounds
        {
            s.hasSibilance = true;

            // Peak of the sibilance spectrum (energy per Hz, so wide high bands don't win by default).
            std::array<float, kSibBands> psd {};
            int best = 0;
            for (int b = 0; b < kSibBands; ++b)
            {
                psd[b] = powerToDb (sibSpec[b] / sibFreq[b]);
                if (psd[b] > psd[best]) best = b;
            }
            float idx = (float) best;
            if (best > 0 && best < kSibBands - 1)
            {
                const float l = psd[best - 1], c = psd[best], r = psd[best + 1];
                const float den = l - 2 * c + r;
                if (std::abs (den) > 1e-6f) idx += std::clamp (0.5f * (l - r) / den, -0.5f, 0.5f);
            }
            s.essFreqHz = std::clamp (2000.0f * std::pow (6.0f, idx / (kSibBands - 1)), 2000.0f, 12000.0f);

            // Threshold: 20th percentile of S levels in the band the detector will use, less 3 dB,
            // so nearly every S gets some reduction and the loud ones get the most.
            const int band = bandIndexFor (kDetHfRatio * s.essFreqHz);
            const float offset = offsetN > 0 ? (float) (offsetSum / offsetN) : 0.0f;
            const float p20 = percentile (sibCumHist[band], 0.20f);
            s.essThresholdDb = std::clamp (p20 + offset - 3.0f, -60.0f, 0.0f);

            // Range: harsher (S sounds close to or above the vowels) → deeper cut.
            const float sibLevel   = percentile (sibFullHist, 0.5f);
            const float vowelLevel = percentile (voicedFullHist, 0.9f);
            const float prominence = sibLevel - vowelLevel;              // typically −15 … +3 dB
            s.essRangeDb = std::clamp (6.0f + 0.5f * (prominence + 12.0f), 4.0f, 14.0f);
        }

        // ---- Plosives --------------------------------------------------------
        const float voicedLf = histCount (voicedLfHist) > 20 ? percentile (voicedLfHist, 0.98f) : -60.0f;
        float thr = voicedLf + 6.0f;
        if (plosEvents >= 1 && histCount (plosLfHist) > 0)
        {
            s.hasPlosives = true;
            thr = std::min (voicedLf + 3.0f, percentile (plosLfHist, 0.5f) - 6.0f);

            // Cutoff: where 85 % of the pop energy (per Hz) has been passed, plus a margin
            // (a 4-pole high-pass needs to sit above the energy to take it out).
            std::array<float, kPlosBands> e {};
            float total = 0;
            for (int b = 0; b < kPlosBands; ++b) { e[b] = plosSpec[b] / plosFreq[b]; total += e[b]; }
            float cum = 0, fc = plosFreq[kPlosBands - 1];
            for (int b = 0; b < kPlosBands; ++b)
            {
                const float prev = cum;
                cum += e[b];
                if (total > 0 && cum >= 0.85f * total)
                {
                    const float t = e[b] > 0 ? (0.85f * total - prev) / e[b] : 0.0f;
                    const float lo = b > 0 ? plosFreq[b - 1] : plosFreq[0] * 0.63f;
                    fc = lo * std::pow (plosFreq[b] / lo, t);
                    break;
                }
            }
            s.plosCutoffHz = std::clamp (fc * 1.8f, 80.0f, 300.0f);
        }
        if (histCount (voicedLfHist) > 20 || s.hasPlosives)
            s.plosThresholdDb = std::clamp (thr, -60.0f, -6.0f);

        return s;
    }

private:
    using Hist = std::array<uint32_t, kBins>;

    static int binFor (float db) { return std::clamp ((int) ((db + 120.0f) * 2.0f), 0, kBins - 1); }
    static uint32_t histCount (const Hist& h) { uint32_t n = 0; for (auto c : h) n += c; return n; }
    static float percentile (const Hist& h, float q)
    {
        const uint32_t n = histCount (h);
        if (n == 0) return -120.0f;
        const uint32_t target = (uint32_t) std::ceil (q * (float) n);
        uint32_t acc = 0;
        for (int i = 0; i < kBins; ++i)
        {
            acc += h[i];
            if (acc >= std::max (target, 1u)) return -120.0f + (i + 0.25f) * 0.5f;
        }
        return 0.0f;
    }
    int bandIndexFor (float hz) const
    {
        for (int b = 0; b < kSibBands; ++b) if (sibFreq[b] >= hz) return b;
        return kSibBands - 1;
    }

    // Mean squares over one 5 ms frame.
    void endFrame (float fullMs, float hfDetMs, float lfMs, float bodyMs, float hfMs, float essFreqNow)
    {
        const float fullDb = powerToDb (fullMs);
        // Running loudness reference: follows peaks, falls 20 dB per second.
        loudRef = std::max (fullDb, loudRef - 20.0f * kHopMs * 0.001f);
        if (fullDb < kActiveDb) { inPop = false; return; }
        ++activeHops;

        const float sibRatio = powerToDb (hfMs) - fullDb;
        const float lfDb     = powerToDb (lfMs);
        const float plRatio  = lfDb - powerToDb (bodyMs);

        // Plosive frame: low band dominates the voice body.
        // (the level test skips the low-frequency ring-out at the end of a word)
        const bool pop = plRatio > 4.0f && lfDb > -60.0f && lfDb > loudRef - 12.0f;
        if (pop)
        {
            if (! inPop) ++plosEvents;
            for (int b = 0; b < kPlosBands; ++b) plosSpec[b] += plosAcc[b];
            plosLfHist[binFor (lfDb)]++;
        }
        else
        {
            voicedLfHist[binFor (lfDb)]++;
        }
        inPop = pop;

        if (sibRatio > -6.0f && ! pop)
        {
            ++sibFrames;
            for (int b = 0; b < kSibBands; ++b) sibSpec[b] += sibAcc[b];
            sibFullHist[binFor (fullDb)]++;

            // Level above each possible detector corner (sum of bands from b upwards).
            float cum = 0;
            std::array<float, kSibBands> cumDb {};
            for (int b = kSibBands - 1; b >= 0; --b)
            {
                cum += sibAcc[b] / (float) hop;   // mean square per band
                cumDb[b] = powerToDb (cum);
                sibCumHist[b][binFor (cumDb[b])]++;
            }
            // Calibrate the band sums against the real detector at its current corner.
            const int cur = bandIndexFor (kDetHfRatio * essFreqNow);
            offsetSum += (double) (powerToDb (hfDetMs) - cumDb[cur]);
            ++offsetN;
        }
        else if (sibRatio < -15.0f && ! pop)
        {
            voicedFullHist[binFor (fullDb)]++;
        }
    }

    double sr = 48000;
    int hop = 240, counter = 0;

    std::array<Svf, kSibBands>  sibBank;
    std::array<Svf, kPlosBands> plosBank;
    std::array<float, kSibBands>  sibFreq {}, sibAcc {}, sibSpec {};
    std::array<float, kPlosBands> plosFreq {}, plosAcc {}, plosSpec {};
    Svf hf1, hf2;
    float fullAcc = 0, hfDetAcc = 0, lfAcc = 0, bodyAcc = 0, hfAcc = 0;

    std::array<Hist, kSibBands> sibCumHist {};
    Hist sibFullHist {}, voicedFullHist {}, voicedLfHist {}, plosLfHist {};
    double offsetSum = 0;
    int offsetN = 0;

    int activeHops = 0, sibFrames = 0, plosEvents = 0;
    bool inPop = false;
    float loudRef = -120.0f;
};

//==============================================================================
class Core
{
public:
    static constexpr int kMaxChannels = 8;
    static constexpr int kHistorySize = 1024;

    void prepare (double sampleRate, int numChannels)
    {
        sr = sampleRate;
        chans = std::clamp (numChannels, 1, kMaxChannels);
        latency = (int) std::lround (kLookaheadMs * 0.001 * sr);
        for (auto& d : delay) d.assign ((size_t) latency + 1, 0.0f);

        detFull.set (kDetFullHpHz, 0.7071f, sr);
        detLf1.set (kDetLfHz, 0.5412f, sr);  detLf2.set (kDetLfHz, 1.3066f, sr);
        detBodyHp.set (kBodyLoHz, 0.7071f, sr);
        detBodyLp.set (kBodyHiHz, 0.7071f, sr);
        for (auto* e : { &envFull, &envHf, &envLf, &envBody }) e->setup (kDetAttackMs, kDetReleaseMs, sr);

        sibAtt  = onePole (kSibAttackMs, sr);  sibRel  = onePole (kSibReleaseMs, sr);
        plosAtt = onePole (kPlosAttackMs, sr); plosRel = onePole (kPlosReleaseMs, sr);
        mixStep = 1.0f / (float) std::max (1.0, 0.02 * sr);       // 20 ms on/off fades
        gainCoef = onePole (20.0f, sr);
        historyHop = std::max (1, (int) std::lround (sr / kHistoryHz));

        learner.prepare (sr);
        freqSmoothed = params.essFreqHz;
        applyEssFilters (true);
        reset();
    }

    void reset()
    {
        for (auto& d : delay) std::fill (d.begin(), d.end(), 0.0f);
        writePos = 0;
        for (auto* f : { &detFull, &detHf1, &detHf2, &detLf1, &detLf2, &detBodyHp, &detBodyLp }) f->reset();
        for (auto* e : { &envFull, &envHf, &envLf, &envBody }) e->v = 0;
        for (int c = 0; c < kMaxChannels; ++c) { ess[c].reset(); plos1[c].reset(); plos2[c].reset(); }
        sibGr = 0; plosAmt = 0;
        lastFc = -1;
        essMix  = params.essOn  ? 1.0f : 0.0f;
        plosMix = params.plosOn ? 1.0f : 0.0f;
        outGain = dbToGain (params.outputDb);
        histCounter = 0; histPeak = 0; histGr = 0; histPl = 0;
    }

    void setParams (const Params& p)
    {
        params = p;
        params.essFreqHz      = std::clamp (p.essFreqHz, 2000.0f, 12000.0f);
        params.essRangeDb     = std::clamp (p.essRangeDb, 0.0f, 24.0f);
        params.plosCutoffHz   = std::clamp (p.plosCutoffHz, 40.0f, 400.0f);
    }
    const Params& getParams() const { return params; }

    int getLatencySamples() const { return latency; }

    //--------------------------------------------------------------------------
    // Learn control. Call from the audio thread (the processor forwards requests).
    void startLearning() { learner.reset(); learning = true; }
    Suggestion stopLearning() { learning = false; return learner.finalize (params); }
    bool isLearning() const { return learning; }
    int   learnSibilantFrames() const { return learner.sibilantFrames(); }
    int   learnPlosiveEvents()  const { return learner.plosiveEvents(); }
    float learnActiveSeconds()  const { return learner.activeSeconds(); }

    //--------------------------------------------------------------------------
    void process (float* const* ch, int numCh, int n)
    {
        numCh = std::min (numCh, chans);
        applyEssFilters (false);

        const float targetGain = dbToGain (params.outputDb);
        const float essTarget  = params.essOn  ? 1.0f : 0.0f;
        const float plosTarget = params.plosOn ? 1.0f : 0.0f;
        const float idleLog    = std::log (kIdleHpHz);
        const float sweepLog   = std::log (params.plosCutoffHz) - idleLog;
        const float inv        = 1.0f / (float) numCh;

        for (int i = 0; i < n; ++i)
        {
            // ---- detector (sees the audio "early") ------------------------------
            float det = 0;
            for (int c = 0; c < numCh; ++c) det += ch[c][i];
            det *= inv;

            detFull.tick (det);
            const float full = detFull.hp;
            detHf1.tick (full); detHf2.tick (detHf1.hp);
            detLf1.tick (det);  detLf2.tick (detLf1.lp);
            detBodyHp.tick (det); detBodyLp.tick (detBodyHp.hp);

            const float fullMs = envFull.tick (full);
            const float hfMs   = envHf.tick (detHf2.hp);
            const float lfMs   = envLf.tick (detLf2.lp);
            const float bodyMs = envBody.tick (detBodyLp.lp);

            const float fullDb = powerToDb (fullMs);
            const float hfDb   = powerToDb (hfMs);
            const float lfDb   = powerToDb (lfMs);

            // sibilance gain computer
            float grTarget = 0;
            if (params.essRangeDb > 0)
            {
                const float over = hfDb - params.essThresholdDb;
                if (over > 0)
                {
                    const float like = smoothstep (hfDb - fullDb, kSibRatioLo, kSibRatioHi);
                    grTarget = like * params.essRangeDb
                             * (1.0f - std::exp (-kSibSlope * over / params.essRangeDb));
                }
            }
            sibGr += (grTarget > sibGr ? sibAtt : sibRel) * (grTarget - sibGr);

            // plosive amount
            float plTarget = 0;
            {
                const float over = lfDb - params.plosThresholdDb;
                if (over > 0)
                {
                    const float like = smoothstep (lfDb - powerToDb (bodyMs), kPlosRatioLo, kPlosRatioHi);
                    plTarget = like * std::min (1.0f, over / kPlosSpanDb);
                }
            }
            plosAmt += (plTarget > plosAmt ? plosAtt : plosRel) * (plTarget - plosAmt);

            if (learning) learner.tick (det, full, detHf2.hp, detLf2.lp, detBodyLp.lp, freqSmoothed);

            // ---- per-sample smoothing -------------------------------------------
            essMix  += std::clamp (essTarget  - essMix,  -mixStep, mixStep);
            plosMix += std::clamp (plosTarget - plosMix, -mixStep, mixStep);
            outGain += gainCoef * (targetGain - outGain);

            const float grNow = sibGr * essMix;
            const float g     = dbToGain (-grNow);
            const float essK  = g - 1.0f;

            // Wide mode: true high shelf (Simper) whose gain is A² — coefficients follow the gain.
            float m0 = 1, m1 = 0, m2 = 0;
            if (params.essMode == 1)
            {
                const float A = dbToGain (-0.5f * grNow);
                if (std::abs (A - lastShelfA) > 1.0e-5f)
                {
                    lastShelfA = A;
                    const float gs = shelfTan * std::sqrt (A);
                    for (int c = 0; c < numCh; ++c) ess[c].setG (gs, 0.7071f);
                }
                m0 = A * A; m1 = ess[0].k * (1.0f - A) * A; m2 = 1.0f - A * A;
            }
            const float fc    = std::exp (idleLog + sweepLog * std::sqrt (plosAmt));
            if (std::abs (fc - lastFc) > lastFc * 0.002f)
            {
                lastFc = fc;
                for (int c = 0; c < numCh; ++c) { plos1[c].set (fc, 0.5412f, sr); plos2[c].set (fc, 1.3066f, sr); }
            }

            // ---- audio path ----------------------------------------------------------
            const int readPos = (writePos + 1) % (latency + 1);
            float peak = 0;
            for (int c = 0; c < numCh; ++c)
            {
                auto& d = delay[c];
                const float in = ch[c][i];
                d[(size_t) writePos] = in;
                const float x = latency > 0 ? d[(size_t) readPos] : in;
                peak = std::max (peak, std::abs (x));

                ess[c].tick (x);
                const float y1 = params.essMode == 0 ? x + essK * ess[c].bandUnity()
                                                     : (grNow > 0 ? m0 * x + m1 * ess[c].bp + m2 * ess[c].lp : x);

                plos1[c].tick (y1); plos2[c].tick (plos1[c].hp);
                const float y2 = y1 + plosMix * (plos2[c].hp - y1);

                float out = y2;
                if (params.listen == 1)      out = x - y1;    // what the de-esser removed
                else if (params.listen == 2) out = y1 - y2;   // what the de-plosive removed
                ch[c][i] = out * outGain;
            }
            writePos = (writePos + 1) % (latency + 1);

            pushHistory (peak);
        }

        meterSibGrDb.store (sibGr * essMix, std::memory_order_relaxed);
        meterPlosive.store (plosAmt * plosMix, std::memory_order_relaxed);
    }

    // Bypass that keeps the lookahead delay so the host's latency compensation stays right.
    void processBypassed (float* const* ch, int numCh, int n)
    {
        numCh = std::min (numCh, chans);
        for (int i = 0; i < n; ++i)
        {
            const int readPos = (writePos + 1) % (latency + 1);
            for (int c = 0; c < numCh; ++c)
            {
                auto& d = delay[c];
                d[(size_t) writePos] = ch[c][i];
                ch[c][i] = latency > 0 ? d[(size_t) readPos] : ch[c][i];
            }
            writePos = (writePos + 1) % (latency + 1);
        }
        meterSibGrDb.store (0); meterPlosive.store (0);
    }

    //--------------------------------------------------------------------------
    // Meters and display history (written by the audio thread, read by the editor).
    std::atomic<float> meterSibGrDb { 0 }, meterPlosive { 0 };
    std::array<std::atomic<float>, kHistorySize> histLevelDb {}, histSibGrDb {}, histPlosive {};
    std::atomic<int> histWrite { 0 };

private:
    void applyEssFilters (bool force)
    {
        const float target = params.essFreqHz;
        const float prev = freqSmoothed;
        freqSmoothed = force ? target : freqSmoothed + 0.3f * (target - freqSmoothed);
        if (! force && std::abs (freqSmoothed - prev) < 0.5f && modeApplied == params.essMode) return;
        modeApplied = params.essMode;

        detHf1.set (kDetHfRatio * freqSmoothed, 0.5412f, sr);
        detHf2.set (kDetHfRatio * freqSmoothed, 1.3066f, sr);
        shelfTan = (float) std::tan (kPi * std::min (kWideCornerRatio * freqSmoothed, (float) (sr * 0.45)) / sr);
        lastShelfA = -1;
        for (int c = 0; c < kMaxChannels; ++c)
        {
            if (params.essMode == 0) ess[c].set (freqSmoothed, kBellQ, sr);
            else                     ess[c].setG (shelfTan, 0.7071f);
        }
    }

    void pushHistory (float peak)
    {
        histPeak = std::max (histPeak, peak);
        histGr   = std::max (histGr, sibGr * essMix);
        histPl   = std::max (histPl, plosAmt * plosMix);
        if (++histCounter < historyHop) return;
        const int w = histWrite.load (std::memory_order_relaxed);
        histLevelDb[(size_t) w].store (20.0f * std::log10 (std::max (histPeak, 1.0e-6f)), std::memory_order_relaxed);
        histSibGrDb[(size_t) w].store (histGr, std::memory_order_relaxed);
        histPlosive[(size_t) w].store (histPl, std::memory_order_relaxed);
        histWrite.store ((w + 1) % kHistorySize, std::memory_order_release);
        histCounter = 0; histPeak = 0; histGr = 0; histPl = 0;
    }

    double sr = 48000;
    int chans = 2, latency = 0, writePos = 0;
    std::array<std::vector<float>, kMaxChannels> delay;

    Params params;
    Svf detFull, detHf1, detHf2, detLf1, detLf2, detBodyHp, detBodyLp;
    EnvMs envFull, envHf, envLf, envBody;
    std::array<Svf, kMaxChannels> ess, plos1, plos2;

    float sibGr = 0, plosAmt = 0, sibAtt = 0, sibRel = 0, plosAtt = 0, plosRel = 0;
    float essMix = 1, plosMix = 1, mixStep = 0.001f, outGain = 1, gainCoef = 0.001f;
    float freqSmoothed = 6500, lastFc = -1, shelfTan = 0.4f, lastShelfA = -1;
    int modeApplied = -1;

    Learner learner;
    bool learning = false;

    int historyHop = 480, histCounter = 0;
    float histPeak = 0, histGr = 0, histPl = 0;
};

} // namespace softspoken
