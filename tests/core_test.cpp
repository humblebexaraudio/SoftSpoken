// DSP tests for SoftSpoken. Builds without JUCE:
//   cmake -B build-tests -DSOFTSPOKEN_TESTS_ONLY=ON && cmake --build build-tests && ./build-tests/softspoken_tests
#include "../Source/SoftSpokenDSP.h"

#include <cstdio>
#include <functional>
#include <random>
#include <string>
#include <vector>

using namespace softspoken;

static int failures = 0, checks = 0;
#define CHECK(cond, ...) do { ++checks; if (! (cond)) { ++failures; std::printf ("  FAIL %s:%d: ", __FILE__, __LINE__); std::printf (__VA_ARGS__); std::printf ("\n"); } } while (0)

//==============================================================================
// Synthetic vocal material
enum class Seg { Silence, Vowel, Sibilant, Pop };
struct Segment { Seg type; int start, len; };

struct Voice
{
    double sr = 48000;
    float f0 = 120;           // fundamental
    float vowelRmsDb = -18;
    float sibHz = 7000;       // centre of the S noise
    float sibRmsDb = -20;
    float popPeak = 0.6f;
    uint32_t seed = 1;
};

static float rmsDb (const std::vector<float>& x, int a, int n)
{
    double s = 0; for (int i = a; i < a + n; ++i) s += (double) x[(size_t) i] * x[(size_t) i];
    return 10.0f * (float) std::log10 (std::max (s / std::max (n, 1), 1e-20));
}

static void normalise (std::vector<float>& v, float rmsTargetDb)
{
    const float cur = rmsDb (v, 0, (int) v.size());
    const float g = dbToGain (rmsTargetDb - cur);
    for (auto& s : v) s *= g;
}

static void fadeEdges (std::vector<float>& v, int fade)
{
    const int n = (int) v.size();
    fade = std::min (fade, n / 2);
    for (int i = 0; i < fade; ++i)
    {
        const float w = 0.5f - 0.5f * std::cos (kPi * (float) i / fade);
        v[(size_t) i] *= w; v[(size_t) (n - 1 - i)] *= w;
    }
}

static std::vector<float> makeVowel (const Voice& v, int n, float formantShift)
{
    std::vector<float> out ((size_t) n, 0.0f);
    const float f1 = 700 * formantShift, f2 = 1200 * formantShift, f3 = 2600;
    for (int h = 1; h * v.f0 < 9000; ++h)
    {
        const float f = h * v.f0;
        auto bump = [f] (float c, float bw) { return std::exp (-0.5f * ((f - c) / bw) * ((f - c) / bw)); };
        const float amp = (0.15f + bump (f1, 120) + 0.7f * bump (f2, 150) + 0.4f * bump (f3, 250)) / std::pow ((float) h, 0.9f);
        const float ph = 0.37f * h * h;
        for (int i = 0; i < n; ++i) out[(size_t) i] += amp * std::sin (2 * kPi * f * i / (float) v.sr + ph);
    }
    // light vibrato-free breath noise, like a real mic
    std::mt19937 rng (v.seed * 31 + n);
    std::normal_distribution<float> nd (0, 1);
    Svf hp; hp.set (3000, 0.7f, v.sr);
    for (auto& s : out) { hp.tick (nd (rng)); s += 0.004f * hp.hp; }
    fadeEdges (out, (int) (0.02 * v.sr));
    normalise (out, v.vowelRmsDb);
    return out;
}

static std::vector<float> makeSibilant (const Voice& v, int n, uint32_t seed)
{
    std::vector<float> out ((size_t) n);
    std::mt19937 rng (seed);
    std::normal_distribution<float> nd (0, 1);
    Svf a, b; a.set (v.sibHz, 1.6f, v.sr); b.set (v.sibHz * 1.1f, 1.6f, v.sr);
    for (auto& s : out) { a.tick (nd (rng)); b.tick (a.bandUnity()); s = b.bandUnity(); }
    fadeEdges (out, (int) (0.025 * v.sr));
    normalise (out, v.sibRmsDb);
    return out;
}

static std::vector<float> makePop (const Voice& v, int n, uint32_t seed)
{
    std::vector<float> out ((size_t) n);
    std::mt19937 rng (seed);
    std::normal_distribution<float> nd (0, 1);
    Svf lp; lp.set (90, 0.7f, v.sr);
    double ph = 0;
    for (int i = 0; i < n; ++i)
    {
        const float t = (float) i / (float) v.sr;
        const float f = 40 + 50 * std::exp (-t / 0.02f);
        ph += 2 * kPi * f / v.sr;
        lp.tick (nd (rng));
        const float env = (1 - std::exp (-t / 0.002f)) * std::exp (-t / 0.03f);
        out[(size_t) i] = v.popPeak * env * (0.8f * (float) std::sin (ph) + 0.6f * lp.lp);
    }
    return out;
}

struct Track { std::vector<float> x; std::vector<Segment> segs; };

// "phrase" = vowel, S, vowel, (pop + vowel), vowel, S ... at varying levels
static Track makeTrack (Voice v, int phrases, bool withPops, bool withSibilants = true)
{
    Track t;
    const int sr = (int) v.sr;
    auto add = [&] (Seg type, const std::vector<float>& s) { t.segs.push_back ({ type, (int) t.x.size(), (int) s.size() }); t.x.insert (t.x.end(), s.begin(), s.end()); };
    auto gap = [&] (float sec) { add (Seg::Silence, std::vector<float> ((size_t) (sec * sr), 0.0f)); };

    uint32_t seed = v.seed;
    for (int p = 0; p < phrases; ++p)
    {
        Voice pv = v;
        pv.vowelRmsDb += (float) ((p % 3) - 1) * 3.0f;   // phrase-to-phrase level changes
        pv.sibRmsDb   += (float) ((p % 3) - 1) * 3.0f;
        gap (0.15f);
        add (Seg::Vowel, makeVowel (pv, (int) (0.35 * sr), 1.0f));
        if (withSibilants) add (Seg::Sibilant, makeSibilant (pv, (int) (0.14 * sr), ++seed));
        add (Seg::Vowel, makeVowel (pv, (int) (0.30 * sr), 0.8f));
        gap (0.08f);
        if (withPops)
        {
            auto pop = makePop (pv, (int) (0.06 * sr), ++seed);
            auto vow = makeVowel (pv, (int) (0.30 * sr), 1.1f);
            add (Seg::Pop, pop);
            add (Seg::Vowel, vow);
        }
        add (Seg::Vowel, makeVowel (pv, (int) (0.25 * sr), 0.9f));
        if (withSibilants) add (Seg::Sibilant, makeSibilant (pv, (int) (0.12 * sr), ++seed));
    }
    gap (0.2f);
    return t;
}

//==============================================================================
static std::vector<float> run (Core& core, const std::vector<float>& in, int block = 256)
{
    std::vector<float> l = in, r = in;
    for (size_t pos = 0; pos < in.size(); pos += (size_t) block)
    {
        const int n = (int) std::min ((size_t) block, in.size() - pos);
        float* ch[2] = { l.data() + pos, r.data() + pos };
        core.process (ch, 2, n);
    }
    return l;
}

static Suggestion learn (const Track& t, double sr, Params p = {})
{
    Core core; core.prepare (sr, 2); core.setParams (p);
    core.startLearning();
    run (core, t.x);
    return core.stopLearning();
}

static Params apply (Params p, const Suggestion& s)
{
    p.essFreqHz = s.essFreqHz; p.essThresholdDb = s.essThresholdDb; p.essRangeDb = s.essRangeDb;
    p.plosThresholdDb = s.plosThresholdDb; p.plosCutoffHz = s.plosCutoffHz;
    return p;
}

// filtered copy (for band measurements)
static std::vector<float> filt (const std::vector<float>& x, double sr, float fc, bool high, int order4 = 1)
{
    Svf a, b; a.set (fc, 0.5412f, sr); b.set (fc, 1.3066f, sr);
    std::vector<float> y (x.size());
    for (size_t i = 0; i < x.size(); ++i)
    {
        a.tick (x[i]); b.tick (high ? a.hp : a.lp);
        y[i] = high ? b.hp : b.lp;
    }
    (void) order4;
    return y;
}

// average level change (dB) of a band over all segments of a type; out is latency-compensated
static float bandChange (const Track& t, const std::vector<float>& out, int lat, Seg type, double sr, float fc, bool high, float* worst = nullptr)
{
    const auto a = filt (t.x, sr, fc, high);
    std::vector<float> o (out.begin() + lat, out.end()); o.resize (out.size(), 0.0f);
    const auto b = filt (o, sr, fc, high);
    double sum = 0; int n = 0; float w = 0;
    for (auto& s : t.segs)
        if (s.type == type)
        {
            const float d = rmsDb (b, s.start, s.len) - rmsDb (a, s.start, s.len);
            sum += d; ++n;
            if (std::abs (d) > std::abs (w)) w = d;
        }
    if (worst) *worst = w;
    return n ? (float) (sum / n) : 0.0f;
}

static float fullChange (const Track& t, const std::vector<float>& out, int lat, Seg type, float* worst = nullptr)
{
    std::vector<float> o (out.begin() + lat, out.end()); o.resize (out.size(), 0.0f);
    double sum = 0; int n = 0; float w = 0;
    for (auto& s : t.segs)
        if (s.type == type)
        {
            const float d = rmsDb (o, s.start, s.len) - rmsDb (t.x, s.start, s.len);
            sum += d; ++n;
            if (std::abs (d) > std::abs (w)) w = d;
        }
    if (worst) *worst = w;
    return n ? (float) (sum / n) : 0.0f;
}

//==============================================================================
static void test (const char* name, const std::function<void()>& f)
{
    const int before = failures;
    f();
    std::printf ("%s %s\n", failures == before ? "ok  " : "FAIL", name);
}

int main()
{
    test ("latency is exactly 5 ms and idle path is bit-exact", [] {
        for (double sr : { 44100.0, 48000.0, 96000.0 })
        {
            Core c; c.prepare (sr, 2);
            Params p; p.plosOn = false; c.setParams (p); c.reset();
            const int lat = c.getLatencySamples();
            CHECK (lat == (int) std::lround (0.005 * sr), "latency %d at %.0f", lat, sr);
            std::vector<float> x (4096, 0.0f); x[100] = 0.001f; x[1000] = -0.0005f;
            auto y = run (c, x, 333);
            for (int i = 0; i < 4096; ++i)
            {
                const float expect = i >= lat ? x[(size_t) (i - lat)] : 0.0f;
                if (y[(size_t) i] != expect) { CHECK (false, "sample %d: %g vs %g", i, y[(size_t) i], expect); break; }
            }
        }
    });

    test ("Learn finds a 7 kHz sibilance peak", [] {
        Voice v; v.sibHz = 7000;
        auto t = makeTrack (v, 8, true);
        auto s = learn (t, v.sr);
        std::printf ("    freq %.0f Hz  thr %.1f dB  range %.1f dB  S frames %d  pops %d  plosThr %.1f  cutoff %.0f\n",
                     s.essFreqHz, s.essThresholdDb, s.essRangeDb, s.sibilantFrames, s.plosiveEvents, s.plosThresholdDb, s.plosCutoffHz);
        CHECK (s.hasSibilance, "no sibilance found");
        CHECK (std::abs (s.essFreqHz / 7000.0f - 1.0f) < 0.15f, "freq %.0f", s.essFreqHz);
        CHECK (s.hasPlosives && s.plosiveEvents >= 6 && s.plosiveEvents <= 12, "pops %d (8 in track)", s.plosiveEvents);
        CHECK (s.plosCutoffHz >= 60 && s.plosCutoffHz <= 250, "cutoff %.0f", s.plosCutoffHz);
    });

    test ("Learn finds a 4.5 kHz (\"sh\"-like) peak", [] {
        Voice v; v.sibHz = 4500; v.seed = 7;
        auto s = learn (makeTrack (v, 8, false), v.sr);
        std::printf ("    freq %.0f Hz  thr %.1f dB  pops %d\n", s.essFreqHz, s.essThresholdDb, s.plosiveEvents);
        CHECK (std::abs (s.essFreqHz / 4500.0f - 1.0f) < 0.15f, "freq %.0f", s.essFreqHz);
        CHECK (s.plosiveEvents == 0, "false pops %d", s.plosiveEvents);
    });

    test ("Learn finds a 9 kHz peak at 44.1 kHz", [] {
        Voice v; v.sibHz = 9000; v.sr = 44100; v.seed = 3;
        auto s = learn (makeTrack (v, 8, true), v.sr);
        std::printf ("    freq %.0f Hz\n", s.essFreqHz);
        CHECK (std::abs (s.essFreqHz / 9000.0f - 1.0f) < 0.15f, "freq %.0f", s.essFreqHz);
    });

    test ("learned settings cut S sounds and leave vowels alone (male)", [] {
        Voice v; v.sibHz = 7000;
        auto t = makeTrack (v, 8, true);
        auto s = learn (t, v.sr);
        Core c; c.prepare (v.sr, 2); c.setParams (apply ({}, s));
        auto y = run (c, t.x);
        const int lat = c.getLatencySamples();
        float worstS = 0, worstV = 0, worstVhf = 0;
        const float sCut  = bandChange (t, y, lat, Seg::Sibilant, v.sr, 4000, true, &worstS);
        const float vFull = fullChange (t, y, lat, Seg::Vowel, &worstV);
        const float vHf   = bandChange (t, y, lat, Seg::Vowel, v.sr, 4000, true, &worstVhf);
        std::printf ("    S band %.1f dB (least %.1f)  vowels %.2f dB (worst %.2f)  vowel HF %.2f dB (worst %.2f)\n", sCut, worstS, vFull, worstV, vHf, worstVhf);
        CHECK (sCut < -4.0f, "S only cut %.1f dB", sCut);
        CHECK (worstS < -1.5f, "an S was barely touched (%.1f dB)", worstS);
        CHECK (std::abs (worstV) < 0.5f, "vowel level changed %.2f dB", worstV);
        CHECK (std::abs (vHf) < 1.5f, "vowel HF changed %.2f dB", vHf);
    });

    test ("learned settings remove pops but keep the voice's low end", [] {
        Voice v; v.sibHz = 7000;
        auto t = makeTrack (v, 8, true);
        auto s = learn (t, v.sr);
        Core c; c.prepare (v.sr, 2); c.setParams (apply ({}, s));
        auto y = run (c, t.x);
        const int lat = c.getLatencySamples();
        float worstP = 0, worstVlf = 0;
        const float pCut = bandChange (t, y, lat, Seg::Pop, v.sr, 100, false, &worstP);
        const float vLf  = bandChange (t, y, lat, Seg::Vowel, v.sr, 200, false, &worstVlf);
        std::printf ("    pop LF %.1f dB (least %.1f)  vowel LF %.2f dB (worst %.2f)\n", pCut, worstP, vLf, worstVlf);
        CHECK (pCut < -8.0f, "pops only cut %.1f dB", pCut);
        CHECK (worstP < -4.0f, "a pop was barely touched (%.1f dB)", worstP);
        CHECK (std::abs (vLf) < 1.0f, "vowel low end changed %.2f dB (worst %.2f)", vLf, worstVlf);
    });

    test ("deep voice (85 Hz) without pops: low end untouched", [] {
        Voice v; v.f0 = 85; v.seed = 11;
        auto t = makeTrack (v, 8, false);
        auto s = learn (t, v.sr);
        Core c; c.prepare (v.sr, 2); c.setParams (apply ({}, s));
        auto y = run (c, t.x);
        float worst = 0;
        bandChange (t, y, c.getLatencySamples(), Seg::Vowel, v.sr, 200, false, &worst);
        std::printf ("    pops found %d  worst vowel LF %.2f dB\n", s.plosiveEvents, worst);
        CHECK (s.plosiveEvents <= 1, "false pops %d", s.plosiveEvents);
        CHECK (std::abs (worst) < 0.5f, "vowel LF changed %.2f dB", worst);

        // Also with the factory defaults, no Learn
        Core d; d.prepare (v.sr, 2); d.setParams ({});
        auto z = run (d, t.x);
        bandChange (t, z, d.getLatencySamples(), Seg::Vowel, v.sr, 200, false, &worst);
        CHECK (std::abs (worst) < 0.5f, "defaults: vowel LF changed %.2f dB", worst);
    });

    test ("female voice (220 Hz), quieter take: works after Learn", [] {
        Voice v; v.f0 = 220; v.vowelRmsDb = -26; v.sibRmsDb = -27; v.sibHz = 8000; v.popPeak = 0.35f; v.seed = 5;
        auto t = makeTrack (v, 8, true);
        auto s = learn (t, v.sr);
        Core c; c.prepare (v.sr, 2); c.setParams (apply ({}, s));
        auto y = run (c, t.x);
        const int lat = c.getLatencySamples();
        float wv = 0;
        const float sCut = bandChange (t, y, lat, Seg::Sibilant, v.sr, 4000, true);
        const float pCut = bandChange (t, y, lat, Seg::Pop, v.sr, 100, false);
        fullChange (t, y, lat, Seg::Vowel, &wv);
        std::printf ("    freq %.0f  S %.1f dB  pops %.1f dB  worst vowel %.2f dB\n", s.essFreqHz, sCut, pCut, wv);
        CHECK (sCut < -4.0f, "S cut %.1f", sCut);
        CHECK (pCut < -8.0f, "pop cut %.1f", pCut);
        CHECK (std::abs (wv) < 0.5f, "vowel %.2f", wv);
    });

    test ("Range limits the cut", [] {
        Voice v;
        auto t = makeTrack (v, 4, false);
        for (float range : { 3.0f, 6.0f, 12.0f })
        {
            Params p; p.essThresholdDb = -60; p.essRangeDb = range; p.plosOn = false;
            Core c; c.prepare (v.sr, 2); c.setParams (p);
            auto y = run (c, t.x);
            float worst = 0;
            const float cut = bandChange (t, y, c.getLatencySamples(), Seg::Sibilant, v.sr, 5000, true, &worst);
            CHECK (cut > -range - 1.0f && cut < -range * 0.5f, "range %.0f gave %.1f dB", range, cut);
        }
    });

    test ("Wide mode also cuts S sounds", [] {
        Voice v;
        auto t = makeTrack (v, 6, false);
        auto s = learn (t, v.sr);
        Params p = apply ({}, s); p.essMode = 1;
        Core c; c.prepare (v.sr, 2); c.setParams (p);
        auto y = run (c, t.x);
        float wv = 0;
        const float sCut = bandChange (t, y, c.getLatencySamples(), Seg::Sibilant, v.sr, 4000, true);
        fullChange (t, y, c.getLatencySamples(), Seg::Vowel, &wv);
        std::printf ("    S %.1f dB  worst vowel %.2f dB\n", sCut, wv);
        CHECK (sCut < -4.0f, "S cut %.1f", sCut);
        CHECK (std::abs (wv) < 0.5f, "vowel %.2f", wv);
    });

    test ("Listen outputs exactly what was removed", [] {
        Voice v;
        auto t = makeTrack (v, 4, true);
        Params p; p.essThresholdDb = -45;
        for (int mode : { 1, 2 })
        {
            Params pn = p, pl = p; pl.listen = mode;
            Core a; a.prepare (v.sr, 2); a.setParams (pn);
            Core b; b.prepare (v.sr, 2); b.setParams (pl);
            Core ref; ref.prepare (v.sr, 2);
            Params pr = p;
            if (mode == 1) pr.plosOn = false;     // listen S compares against the de-essed signal
            ref.setParams (pr);
            auto y = run (mode == 1 ? ref : a, t.x);
            auto z = run (b, t.x);
            const int lat = a.getLatencySamples();
            double err = 0, energy = 0;
            for (size_t i = (size_t) lat; i < t.x.size(); ++i)
            {
                // mode 1: x − y_ess = removed ; mode 2: y_ess − y = removed
                float sum;
                if (mode == 1) sum = y[i] + z[i] - t.x[i - (size_t) lat];
                else
                {
                    sum = 0; // checked below via reference without plosive
                }
                err += (double) sum * sum; energy += (double) z[i] * z[i];
            }
            if (mode == 1) CHECK (err < 1e-9, "listen S does not null (%g)", err);
            if (mode == 2)
            {
                Core e; e.prepare (v.sr, 2); Params pe = p; pe.plosOn = false; e.setParams (pe);
                auto ye = run (e, t.x);   // de-essed only
                double err2 = 0;
                for (size_t i = 0; i < t.x.size(); ++i) { const double d = (double) ye[i] - y[i] - z[i]; err2 += d * d; }
                CHECK (err2 < 1e-9, "listen P does not null (%g)", err2);
                CHECK (energy > 1e-3, "listen P is silent although pops are present");
            }
        }
    });

    test ("both sections off is bit-exact (after fades)", [] {
        Voice v;
        auto t = makeTrack (v, 3, true);
        Params p; p.essOn = false; p.plosOn = false;
        Core c; c.prepare (v.sr, 2); c.setParams (p); c.reset();
        auto y = run (c, t.x);
        const int lat = c.getLatencySamples();
        bool same = true;
        for (size_t i = (size_t) lat; i < t.x.size(); ++i) if (y[i] != t.x[i - (size_t) lat]) { same = false; break; }
        CHECK (same, "off is not transparent");
    });

    test ("output trim", [] {
        Params p; p.essOn = false; p.plosOn = false; p.outputDb = 6.0f;
        Core c; c.prepare (48000, 2); c.setParams (p);
        std::vector<float> x (48000);
        for (size_t i = 0; i < x.size(); ++i) x[i] = 0.1f * std::sin (2 * kPi * 440 * i / 48000.0f);
        auto y = run (c, x);
        const float d = rmsDb (y, 24000, 20000) - rmsDb (x, 24000, 20000);
        CHECK (std::abs (d - 6.0f) < 0.05f, "trim %.2f dB", d);
    });

    test ("Learn then stop with nothing played keeps current settings", [] {
        Core c; c.prepare (48000, 2);
        Params p; p.essFreqHz = 5000; p.essThresholdDb = -20; c.setParams (p);
        c.startLearning();
        std::vector<float> x (48000, 0.0f); run (c, x);
        auto s = c.stopLearning();
        CHECK (! s.hasSibilance && ! s.hasPlosives, "found something in silence");
        CHECK (s.essFreqHz == 5000 && s.essThresholdDb == -20, "changed settings");
        CHECK (s.activeSeconds == 0, "active %.2f", s.activeSeconds);
    });

    test ("stable at extreme settings, sample rates and signals", [] {
        std::mt19937 rng (99);
        std::uniform_real_distribution<float> u (0, 1);
        for (double sr : { 22050.0, 44100.0, 48000.0, 88200.0, 96000.0, 192000.0 })
        {
            Core c; c.prepare (sr, 2);
            std::vector<float> x ((size_t) (sr * 0.5));
            for (int trial = 0; trial < 6; ++trial)
            {
                Params p;
                p.essThresholdDb = -60 + 60 * u (rng); p.essRangeDb = 24 * u (rng); p.essFreqHz = 2000 + 10000 * u (rng);
                p.essMode = trial & 1; p.plosThresholdDb = -60 + 60 * u (rng); p.plosCutoffHz = 60 + 340 * u (rng);
                p.listen = trial % 3; p.outputDb = -24 + 48 * u (rng);
                c.setParams (p);
                if (trial == 2) c.startLearning();
                for (size_t i = 0; i < x.size(); ++i)
                {
                    switch (trial % 3)
                    {
                        case 0: x[i] = 2 * u (rng) - 1; break;                         // full-scale noise
                        case 1: x[i] = (i / 50) % 2 ? 1.0f : -1.0f; break;              // square
                        default: x[i] = i < 10 ? 1.0f : 1e-30f; break;                  // impulse + denormal tail
                    }
                }
                auto y = run (c, x, 1 + trial * 97);
                for (float s : y) if (! std::isfinite (s) || std::abs (s) > 40.0f) { CHECK (false, "unstable at %.0f trial %d (%g)", sr, trial, s); break; }
            }
            auto s = c.stopLearning();
            CHECK (std::isfinite (s.essFreqHz) && std::isfinite (s.essThresholdDb) && std::isfinite (s.plosCutoffHz), "bad suggestion");
        }
    });

    std::printf ("\n%d checks, %d failed\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
