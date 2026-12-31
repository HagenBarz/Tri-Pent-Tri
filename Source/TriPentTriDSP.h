/*
  ==============================================================================

    TriPentTriDSP.h
    HG-2 inspired Triple-Tube Saturation Processor
    (Parallel 12AX7 Triode + Series 6U8A Pentode -> 6U8A Triode)

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <cmath>
#include <cstring>
#include <cstdint>
#include <array>

namespace TriPentTriDSP
{

//==============================================================================
/** Biquad / 1st-Order Filter (Transposed Direct Form II) in double precision */
struct Biquad
{
    double b0 = 1.0, b1 = 0.0, b2 = 0.0;
    double a1 = 0.0, a2 = 0.0;
    double z1 = 0.0, z2 = 0.0;

    void reset() noexcept
    {
        z1 = 0.0;
        z2 = 0.0;
    }

    inline float processSample (float x) noexcept
    {
        const double in = static_cast<double> (x);
        const double out = b0 * in + z1;
        z1 = b1 * in - a1 * out + z2;
        z2 = b2 * in - a2 * out;
        return static_cast<float> (out);
    }

    void makeLowPass1stOrder (double sampleRate, double freq) noexcept
    {
        freq = juce::jlimit (20.0, sampleRate * 0.49, freq);
        const double k = std::tan (juce::MathConstants<double>::pi * freq / sampleRate);
        const double norm = 1.0 / (1.0 + k);
        b0 = k * norm;
        b1 = b0;
        b2 = 0.0;
        a1 = (k - 1.0) * norm;
        a2 = 0.0;
    }

    void makeHighPass1stOrder (double sampleRate, double freq) noexcept
    {
        freq = juce::jlimit (5.0, sampleRate * 0.49, freq);
        const double k = std::tan (juce::MathConstants<double>::pi * freq / sampleRate);
        const double norm = 1.0 / (1.0 + k);
        b0 = norm;
        b1 = -norm;
        b2 = 0.0;
        a1 = (k - 1.0) * norm;
        a2 = 0.0;
    }

    void makeBaxandallHighShelf (double sampleRate, double cornerFreq, double gainDb, double dcGainDb = 0.0) noexcept
    {
        cornerFreq = juce::jlimit (100.0, sampleRate * 0.45, cornerFreq);
        const double G  = std::pow (10.0, gainDb / 20.0);
        const double g0 = (std::abs (dcGainDb) < 1.0e-12) ? 1.0 : std::pow (10.0, dcGainDb / 20.0);
        const double k  = std::tan (juce::MathConstants<double>::pi * cornerFreq / sampleRate);
        const double norm = 1.0 / (1.0 + k);

        b0 = g0 * (G + k) * norm;
        b1 = g0 * (k - G) * norm;
        b2 = 0.0;
        a1 = (k - 1.0) * norm;
        a2 = 0.0;
    }

    void makePeaking (double sampleRate, double freq, double q, double gainDb) noexcept
    {
        freq = juce::jlimit (20.0, sampleRate * 0.49, freq);
        const double A     = std::pow (10.0, gainDb / 40.0);
        const double w0    = juce::MathConstants<double>::twoPi * freq / sampleRate;
        const double cosw  = std::cos (w0);
        const double alpha = std::sin (w0) / (2.0 * q);

        const double a0Inv = 1.0 / (1.0 + alpha / A);
        b0 = (1.0 + alpha * A) * a0Inv;
        b1 = (-2.0 * cosw) * a0Inv;
        b2 = (1.0 - alpha * A) * a0Inv;
        a1 = (-2.0 * cosw) * a0Inv;
        a2 = (1.0 - alpha / A) * a0Inv;
    }

    void makeHighShelf (double sampleRate, double freq, double q, double gainDb) noexcept
    {
        freq = juce::jlimit (20.0, sampleRate * 0.49, freq);
        const double A = std::pow (10.0, gainDb / 40.0);
        const double w0 = juce::MathConstants<double>::twoPi * freq / sampleRate;
        const double cosw = std::cos (w0);
        const double sinw = std::sin (w0);
        const double alpha = sinw / (2.0 * q);
        const double twoSqrtAAlpha = 2.0 * std::sqrt (A) * alpha;

        const double a0 = (A + 1.0) - (A - 1.0) * cosw + twoSqrtAAlpha;
        const double a0Inv = 1.0 / a0;

        b0 = (A * ((A + 1.0) + (A - 1.0) * cosw + twoSqrtAAlpha)) * a0Inv;
        b1 = (-2.0 * A * ((A - 1.0) + (A + 1.0) * cosw)) * a0Inv;
        b2 = (A * ((A + 1.0) + (A - 1.0) * cosw - twoSqrtAAlpha)) * a0Inv;
        a1 = (2.0 * ((A - 1.0) - (A + 1.0) * cosw)) * a0Inv;
        a2 = ((A + 1.0) - (A - 1.0) * cosw - twoSqrtAAlpha) * a0Inv;
    }
};

//==============================================================================
/** Lightweight 1st-order filter (TDF-II) in double precision for ultra-low-cutoff 8x DC-HPF */
struct OnePole
{
    double b0 = 1.0, b1 = 0.0, a1 = 0.0;
    double z1 = 0.0;

    void reset() noexcept { z1 = 0.0; }

    inline float processSample (float x) noexcept
    {
        const double in  = static_cast<double> (x);
        const double out = b0 * in + z1;
        z1 = b1 * in - a1 * out;
        return static_cast<float> (out);
    }

    void makeLowPass (double sampleRate, double freq) noexcept
    {
        freq = juce::jlimit (20.0, sampleRate * 0.49, freq);
        const double k    = std::tan (juce::MathConstants<double>::pi * freq / sampleRate);
        const double norm = 1.0 / (1.0 + k);
        b0 = k * norm;
        b1 = b0;
        a1 = (k - 1.0) * norm;
    }

    void makeHighPass (double sampleRate, double freq) noexcept
    {
        freq = juce::jlimit (1.0, sampleRate * 0.49, freq);
        const double k    = std::tan (juce::MathConstants<double>::pi * freq / sampleRate);
        const double norm = 1.0 / (1.0 + k);
        b0 = norm;
        b1 = -norm;
        a1 = (k - 1.0) * norm;
    }
};

//==============================================================================
/** Fast float32 1st-order filter (TDF-II) for high-cutoff (>= 1.6 kHz) 8x-SR parallel band/Miller filters */
struct OnePoleF
{
    float b0 = 1.0f, b1 = 0.0f, a1 = 0.0f;
    float z1 = 0.0f;

    void reset() noexcept { z1 = 0.0f; }

    inline float processSample (float in) noexcept
    {
        const float out = b0 * in + z1;
        z1 = b1 * in - a1 * out;
        return out;
    }

    void makeLowPass (double sampleRate, double freq) noexcept
    {
        freq = juce::jlimit (20.0, sampleRate * 0.49, freq);
        const double k    = std::tan (juce::MathConstants<double>::pi * freq / sampleRate);
        const double norm = 1.0 / (1.0 + k);
        b0 = static_cast<float> (k * norm);
        b1 = b0;
        a1 = static_cast<float> ((k - 1.0) * norm);
    }

    void makeHighPass (double sampleRate, double freq) noexcept
    {
        freq = juce::jlimit (1.0, sampleRate * 0.49, freq);
        const double k    = std::tan (juce::MathConstants<double>::pi * freq / sampleRate);
        const double norm = 1.0 / (1.0 + k);
        b0 = static_cast<float> (norm);
        b1 = static_cast<float> (-norm);
        a1 = static_cast<float> ((k - 1.0) * norm);
    }
};

//==============================================================================
/**
    Ultra-low-cutoff (2 Hz) DC Blocker with exact passband gain normalization
    so 20 Hz - 20 kHz has 0.00 dB gain deviation.
*/
struct SubsonicDCBlocker
{
    double R = 0.9999;
    double gain = 0.99995;
    double x1 = 0.0, y1 = 0.0;

    void prepare (double sampleRate, double cutoffHz = 2.0) noexcept
    {
        R = std::exp (-juce::MathConstants<double>::twoPi * cutoffHz / sampleRate);
        gain = 0.5 * (1.0 + R);
        reset();
    }

    void reset() noexcept
    {
        x1 = 0.0;
        y1 = 0.0;
    }

    inline float processSample (float x) noexcept
    {
        const double in = static_cast<double> (x);
        const double out = gain * (in - x1) + R * y1;
        x1 = in;
        y1 = out;
        return static_cast<float> (out);
    }
};

//==============================================================================
/**
    Polyphase Doubled-Buffer Linear-Phase Symmetric FIR 2x Half-Band Oversampler.
    - Uses mirror-written delay lines (size 2*N) so FIR inner loops have ZERO bitmask wrap-around
      and vectorize cleanly into contiguous SSE/AVX loads.
    - Downsample exploits half-band polyphase structure: in0 goes to a pure (M-1)-sample delay
      and only in1 enters the stride-1 symmetric FIR buffer.
*/
template <int M, int N>
struct LinearPhaseHalfBand
{
    static_assert ((N & (N - 1)) == 0 && N >= 2 * M, "N must be a power of 2 >= 2*M");
    static constexpr size_t kM = static_cast<size_t> (M);
    static constexpr size_t kN = static_cast<size_t> (N);

    alignas (32) std::array<float, 2 * kN> upHist {};
    alignas (32) std::array<float, kN>     downIn0 {};
    alignas (32) std::array<float, 2 * kN> downIn1 {};
    int upIdx = 0;
    int downIdx = 0;

    void reset() noexcept
    {
        upHist.fill (0.0f);
        downIn0.fill (0.0f);
        downIn1.fill (0.0f);
        upIdx = 0;
        downIdx = 0;
    }

    inline void upsample (float input, const std::array<float, kM>& c, float& out0, float& out1) noexcept
    {
        const int idx = upIdx;
        upHist[static_cast<size_t> (idx)]     = input;
        upHist[static_cast<size_t> (idx + N)] = input;

        const float* __restrict pa = &upHist[static_cast<size_t> (idx + N - (M - 1))];
        const float* __restrict pb = &upHist[static_cast<size_t> (idx + N - (2 * M - 1))];

        float sum = 0.0f;
        for (int p = 0; p < M; ++p)
            sum += c[static_cast<size_t> (p)] * (pa[p] + pb[(M - 1) - p]);

        out0 = 2.0f * sum;
        out1 = pa[0];

        upIdx = (idx + 1) & (N - 1);
    }

    inline float downsample (float in0, float in1, const std::array<float, kM>& c) noexcept
    {
        const int idx = downIdx;
        downIn0[static_cast<size_t> (idx)]     = in0;
        downIn1[static_cast<size_t> (idx)]     = in1;
        downIn1[static_cast<size_t> (idx + N)] = in1;

        const float* __restrict pa = &downIn1[static_cast<size_t> (idx + N - (M - 1))];
        const float* __restrict pb = &downIn1[static_cast<size_t> (idx + N - (2 * M - 1))];

        float acc = 0.5f * downIn0[static_cast<size_t> ((idx - (M - 1)) & (N - 1))];
        for (int p = 0; p < M; ++p)
            acc += c[static_cast<size_t> (p)] * (pa[p] + pb[(M - 1) - p]);

        downIdx = (idx + 1) & (N - 1);
        return acc;
    }

    /** Vertical-SIMD block 2x upsampler (bit-equivalent to calling upsample() count times) */
    template <int MaxCount>
    void upsampleBlock (const float* __restrict in, int count,
                        const std::array<float, kM>& c,
                        float* __restrict out) noexcept
    {
        constexpr int histLen = 2 * M - 1;
        alignas (32) float work[static_cast<size_t> (histLen + MaxCount)];
        alignas (32) float even[static_cast<size_t> (MaxCount)];

        // Load contiguous history tail from circular buffer
        const int start = upIdx + N - histLen;
        for (int i = 0; i < histLen; ++i)
            work[i] = upHist[static_cast<size_t> (start + i)];

        for (int k = 0; k < count; ++k)
            work[histLen + k] = in[k];

        // Vertical unit-stride SIMD FIR across k
        {
            const float c0 = 2.0f * c[0];
            const float* __restrict a = &work[M];
            const float* __restrict b = &work[M - 1];
            for (int k = 0; k < count; ++k)
                even[k] = c0 * (a[k] + b[k]);
        }
        for (int p = 1; p < M; ++p)
        {
            const float cp = 2.0f * c[static_cast<size_t> (p)];
            const float* __restrict a = &work[M + p];
            const float* __restrict b = &work[M - 1 - p];
            for (int k = 0; k < count; ++k)
                even[k] += cp * (a[k] + b[k]);
        }

        // Interleave even (filtered) and odd (delayed) outputs
        const float* __restrict odd = &work[M];
        for (int k = 0; k < count; ++k)
        {
            out[2 * k]     = even[k];
            out[2 * k + 1] = odd[k];
        }

        // Write updated tail back into circular buffer (seamless switching with scalar path)
        int idx = (upIdx + count - histLen) & (N - 1);
        for (int i = 0; i < histLen; ++i)
        {
            const float v = work[count + i];
            upHist[static_cast<size_t> (idx)]     = v;
            upHist[static_cast<size_t> (idx + N)] = v;
            idx = (idx + 1) & (N - 1);
        }
        upIdx = idx;
    }

    /** Vertical-SIMD block 2x downsampler (bit-equivalent to calling downsample() count times) */
    template <int MaxCount>
    void downsampleBlock (const float* __restrict inPairs, int count,
                          const std::array<float, kM>& c,
                          float* __restrict out) noexcept
    {
        constexpr int hist0Len = M - 1;
        constexpr int hist1Len = 2 * M - 1;
        alignas (32) float work0[static_cast<size_t> (hist0Len + MaxCount)];
        alignas (32) float work1[static_cast<size_t> (hist1Len + MaxCount)];

        // Load history tails from circular buffers
        for (int i = 0; i < hist0Len; ++i)
            work0[i] = downIn0[static_cast<size_t> ((downIdx - hist0Len + i) & (N - 1))];

        const int start1 = downIdx + N - hist1Len;
        for (int i = 0; i < hist1Len; ++i)
            work1[i] = downIn1[static_cast<size_t> (start1 + i)];

        // De-interleave incoming stereo-rate pairs into even (pure delay) and odd (FIR) streams
        for (int k = 0; k < count; ++k)
        {
            work0[hist0Len + k] = inPairs[2 * k];
            work1[hist1Len + k] = inPairs[2 * k + 1];
        }

        // Vertical unit-stride SIMD FIR across k
        for (int k = 0; k < count; ++k)
            out[k] = 0.5f * work0[k];

        for (int p = 0; p < M; ++p)
        {
            const float cp = c[static_cast<size_t> (p)];
            const float* __restrict a = &work1[M + p];
            const float* __restrict b = &work1[M - 1 - p];
            for (int k = 0; k < count; ++k)
                out[k] += cp * (a[k] + b[k]);
        }

        // Write updated tails back into circular buffers
        int idx0 = (downIdx + count - hist0Len) & (N - 1);
        for (int i = 0; i < hist0Len; ++i)
        {
            downIn0[static_cast<size_t> (idx0)] = work0[count + i];
            idx0 = (idx0 + 1) & (N - 1);
        }

        int idx1 = (downIdx + count - hist1Len) & (N - 1);
        for (int i = 0; i < hist1Len; ++i)
        {
            const float v = work1[count + i];
            downIn1[static_cast<size_t> (idx1)]     = v;
            downIn1[static_cast<size_t> (idx1 + N)] = v;
            idx1 = (idx1 + 1) & (N - 1);
        }
        downIdx = idx1;
    }
};

struct LinearPhaseHalfBand47 : LinearPhaseHalfBand<12, 32>
{
    static constexpr std::array<float, 12> c {
         0.3157623650f, -0.0986855339f,  0.0519782907f, -0.0304242852f,
         0.0180125032f, -0.0103420848f,  0.0055966590f, -0.0027766573f,
         0.0012182510f, -0.0004449982f,  0.0001181455f, -0.0000126550f
    };

    inline void upsample (float input, float& out0, float& out1) noexcept
    {
        LinearPhaseHalfBand<12, 32>::upsample (input, c, out0, out1);
    }

    inline float downsample (float in0, float in1) noexcept
    {
        return LinearPhaseHalfBand<12, 32>::downsample (in0, in1, c);
    }
};

struct LinearPhaseHalfBand23 : LinearPhaseHalfBand<6, 16>
{
    static constexpr std::array<float, 6> c {
         0.3066854168f, -0.0755042511f,  0.0239305762f,
        -0.0059274144f,  0.0008321752f, -0.0000165027f
    };

    inline void upsample (float input, float& out0, float& out1) noexcept
    {
        LinearPhaseHalfBand<6, 16>::upsample (input, c, out0, out1);
    }

    inline float downsample (float in0, float in1) noexcept
    {
        return LinearPhaseHalfBand<6, 16>::downsample (in0, in1, c);
    }
};

struct LinearPhaseHalfBand15 : LinearPhaseHalfBand<4, 8>
{
    static constexpr std::array<float, 4> c {
         0.2912150594f, -0.0460239617f,  0.0048433370f, -0.0000344348f
    };

    inline void upsample (float input, float& out0, float& out1) noexcept
    {
        LinearPhaseHalfBand<4, 8>::upsample (input, c, out0, out1);
    }

    inline float downsample (float in0, float in1) noexcept
    {
        return LinearPhaseHalfBand<4, 8>::downsample (in0, in1, c);
    }
};

//==============================================================================
/**
    Models a single channel of the HG-2 "Tri-Pent-Tri" signal chain (8x Oversampled):
    Calibration -> Density Pre-Trim
       |---> [Main Path: Pentode Gain -> 6U8A Pentode] --------------\
       |---> [Parallel Path: 12AX7 Tube -> Coupling/Band Filters] ---> (+)
    -> [Triode Pot -> 6U8A Triode (inter-stage Pentode-Triode interaction)]
    -> Density Post-Trim -> Air -> Output Level
*/
class ChannelProcessor
{
public:
    static constexpr int getLatencySamples() noexcept { return 29; }

    struct ProcessParams
    {
        float densityPreGain = 1.0f;
        float densityPostGain = 1.0f;
        float pentodeKnob = 0.5f;       // 0..1 (0% = -90dB/mute, 50% = 0dB, 100% = +6dB)
        float triodeKnob = 0.5f;        // 0..1 (0% = -90dB/mute, 50% = 0dB, 100% = +6dB)
        float saturationAmount = 0.0f;  // 0..1
        bool saturationEnabled = false;
        int harmonicsBand = 1;          // 0 = Low, 1 = Flat, 2 = High
        bool altTube = false;
        bool airEnabled = false;
        float airAmount = 0.0f;
        float outputGainLin = 1.0f;
    };

    /**
        Precomputed per-block (or per-sample while smoothing) tube stage coefficients.
        Hoists all parameter-only math, transcendentals, and algebraic rail slopes/offsets
        out of the 8x-oversampled stereo inner loop and shares them across L and R channels.
    */
    struct StageCoeffs
    {
        float densityPreGain  = 1.0f;
        float densityPostGain = 1.0f;
        float outputGainLin   = 1.0f;
        float pentodeGain     = 1.0f;
        float triodeGain      = 1.0f;
        bool  airActive       = false;

        // 6U8A Pentode & Triode pre-folded linear slopes, rail gains & DC offsets
        float pentLinSlope = -1.0f, pentGainP = 0.0f, pentGainN = 0.0f, pentDcOff = 0.0f;
        float triLinSlope  = -1.0f, triGainP  = 0.0f, triGainN  = 0.0f, triDcOff  = 0.0f;
        float triC2        = 0.00200f;

        // 12AX7 Parallel Triode coefficients (fixed-drive inverting dual-rail tube + parallel mix)
        bool  satActive    = false;
        float mainBusLoad  = 1.0f;
        float satMix       = 0.0f;
        float satC2 = 0.0f, satC3 = 0.0f;
        float satGP = 48.0101f, satNegGPTP = 0.0f;
        float satNegGN = -36.5256f, satNegGNTN = 0.0f;
        float satLinSlope = -1.0f, satGainP = 0.0f, satGainN = 0.0f, satDcOff = 0.0f;
    };

    /**
        Maps a 0..1 percentage knob:
        - 0%   (0.0) -> -90 dB (or 0.0 for tube pots at full zero)
        - 50%  (0.5) ->   0 dB (unity gain 1.0)
        - 100% (1.0) ->  +6 dB (1.99526)
    */
    static inline float mapPercentToGain (float knob01, bool muteAtZero = false) noexcept
    {
        if (knob01 <= 0.0001f)
            return muteAtZero ? 0.0f : 0.00003162277f; // -90 dB

        if (knob01 <= 0.5f)
        {
            const float u = (0.5f - knob01) * 2.0f; // 0 at 50%, 1 at 0%
            const float u2 = u * u;
            const float db = -12.0f * u - 78.0f * (u2 * u2);
            float lin = std::pow (10.0f, db * 0.05f);
            if (muteAtZero && knob01 < 0.02f)
                lin *= (knob01 / 0.02f);
            return lin;
        }

        const float above = (knob01 - 0.5f) * 2.0f; // 0 at 50%, 1 at 100%
        const float db = above * 6.0f;              // 0 dB .. +6 dB
        return std::pow (10.0f, db * 0.05f);
    }

    /**
        Maps Density (-1.0 .. +1.0) to pre-tube drive and post-tube compensation gains.
    */
    static inline void computeDensityGains (float densityNorm, float& outPreGain, float& outPostGain) noexcept
    {
        const float d = juce::jlimit (-1.0f, 1.0f, densityNorm);
        outPreGain = juce::jmax (0.124f, 1.0f + 0.893f * d + 0.017f * d * d);

        float makeupDb = 0.0f;
        if (d < 0.0f)
        {
            makeupDb = -0.10f * d;
        }
        else
        {
            const float baseDip = -0.16f * juce::jmin (d, 0.50f);
            const float t       = juce::jmax (0.0f, (d - 0.50f) * 2.0f);
            makeupDb = baseDip + 1.93f * (0.844f * t + 0.156f * t * t);
        }

        outPostGain = std::pow (10.0f, makeupDb * 0.05f) / outPreGain;
    }

    /** Maps the 6U8A Pentode input gain potentiometer (0..1) */
    static inline float mapPentodeKnobToGain (float knob01) noexcept
    {
        if (knob01 <= 0.0001f)
            return 0.0f;

        if (knob01 <= 0.5f)
        {
            const float u  = (0.5f - knob01) * 2.0f;
            const float u2 = u * u;
            const float u6 = u2 * u2 * u2;
            const float db = -11.46f * u - 78.54f * u6;
            float lin = std::pow (10.0f, db * 0.05f);
            if (knob01 < 0.02f)
                lin *= (knob01 / 0.02f);
            return lin;
        }

        const float above = (knob01 - 0.5f) * 2.0f;
        constexpr float k  = 6.41006f;
        constexpr float m  = 0.36749f;
        constexpr float s0 = 0.086619f;
        constexpr float invSpan = 1.0f / (0.982950f - 0.086619f);
        const float sa = 1.0f / (1.0f + std::exp (-k * (above - m)));
        const float db = 16.53f * (sa - s0) * invSpan;
        return std::pow (10.0f, db * 0.05f);
    }

    /** Maps the inter-stage 6U8A Triode potentiometer (0..1) */
    static inline void computeTriodeStageParams (float knob01, float& outGain, float& outTriC2) noexcept
    {
        constexpr float kC2Base = 0.00200f;
        const float above = juce::jmax (0.0f, (knob01 - 0.5f) * 2.0f);
        outTriC2 = kC2Base + 0.11800f * above;

        if (knob01 <= 0.0001f)
        {
            outGain = 0.0f;
            return;
        }

        constexpr float B   = 38.93650f;
        constexpr float c   =  9.53007f;
        constexpr float m   =  0.31430f;
        constexpr float s50 =  0.854425f;
        const float sk = 1.0f / (1.0f + std::exp (-c * (knob01 - m)));
        float db = B * (sk - s50);

        if (knob01 < 0.15f)
        {
            const float u = (0.15f - knob01) * (1.0f / 0.15f);
            db -= 60.0f * (u * u);
        }

        float lin = std::pow (10.0f, db * 0.05f);
        if (knob01 < 0.02f)
            lin *= (knob01 * 50.0f);
        outGain = lin;
    }

    /** Precomputes all stage coefficients once for a given ProcessParams snapshot */
    static inline StageCoeffs computeStageCoeffs (const ProcessParams& p) noexcept
    {
        StageCoeffs sc;
        sc.densityPreGain  = p.densityPreGain;
        sc.densityPostGain = p.densityPostGain;
        sc.outputGainLin   = p.outputGainLin;
        sc.pentodeGain     = mapPentodeKnobToGain (p.pentodeKnob);
        computeTriodeStageParams (p.triodeKnob, sc.triodeGain, sc.triC2);
        sc.airActive       = p.airEnabled;

        // Pre-fold dual-rail softplus constants into:
        //   out = linSlope * z + gainP * softplus(gP*z - gP*tP) + gainN * softplus(-gN*z - gN*tN) + dcOff
        auto foldDualRail = [] (double gP, double tP, double mP,
                                double gN, double tN, double mN,
                                float& linSlope, float& gainP, float& gainN, float& dcOff) noexcept
        {
            const double eP   = std::exp (-gP * tP);
            const double sp0P = std::log1p (eP);
            const double sg0P = eP / (1.0 + eP);

            const double eN   = std::exp (-gN * tN);
            const double sp0N = std::log1p (eN);
            const double sg0N = eN / (1.0 + eN);

            const double kP = mP / gP;
            const double kN = mN / gN;

            linSlope = static_cast<float> (-(1.0 + mP * sg0P + mN * sg0N));
            gainP    = static_cast<float> ( kP);
            gainN    = static_cast<float> (-kN);
            dcOff    = static_cast<float> (-kP * sp0P + kN * sp0N);
        };

        // 1 & 2. Fixed physical 6U8A Pentode & Triode dual-rail parameters
        foldDualRail ( 3.18334, 2.05139, 0.23913,
                       2.00000, 2.41268, 0.19825,
                       sc.pentLinSlope, sc.pentGainP, sc.pentGainN, sc.pentDcOff);

        foldDualRail (15.45222, 0.77738, 0.92388,
                       5.87432, 1.13170, 0.74921,
                       sc.triLinSlope, sc.triGainP, sc.triGainN, sc.triDcOff);

        // 3. 12AX7 Parallel Triode Coefficients (Standard vs Alt-Tube)
        if (p.saturationEnabled && p.saturationAmount > 0.0001f)
        {
            sc.satActive = true;
            const float amt      = juce::jlimit (0.0f, 1.0f, p.saturationAmount);
            const float satCurve = 1.140f * amt - 0.140f * amt * amt;
            const float baseGain = p.altTube ? 1.94564f : 1.21783f;

            sc.satMix      = baseGain * satCurve;
            sc.mainBusLoad = 1.0f - (p.altTube ? 0.055f : 0.023f) * amt;

            double gP, tP, mP, gN, tN, mN;
            if (p.altTube)
            {
                sc.satC2 = -0.39048f;
                sc.satC3 = -0.10521f;
                gP = 50.00000; tP = 0.28309; mP = 0.99000;
                gN = 50.00000; tN = 0.26212; mN = 0.76772;
            }
            else
            {
                sc.satC2 = -0.18583f;
                sc.satC3 = -0.24891f;
                gP = 48.01010; tP = 0.42057; mP = 0.81027;
                gN = 36.52560; tN = 0.24675; mN = 0.98309;
            }

            sc.satGP      = static_cast<float> ( gP);
            sc.satNegGPTP = static_cast<float> (-gP * tP);
            sc.satNegGN   = static_cast<float> (-gN);
            sc.satNegGNTN = static_cast<float> (-gN * tN);

            foldDualRail (gP, tP, mP, gN, tN, mN,
                          sc.satLinSlope, sc.satGainP, sc.satGainN, sc.satDcOff);
        }

        return sc;
    }

    void prepare (double newSampleRate) noexcept
    {
        sampleRate = newSampleRate;
        oversampledRate = sampleRate * 8.0;

        hbStage1.reset();
        hbStage2.reset();
        hbStage3.reset();
        dcBlocker.prepare (sampleRate, 2.0);
        calPeak.reset();
        calShelf.reset();
        airShelf.reset();

        parDcHp.makeHighPass (oversampledRate, 3.2);
        parLowPass.makeLowPass (oversampledRate, 1660.0);
        parHighPass.makeHighPass (oversampledRate, 4669.0);
        parMillerLp.makeLowPass (oversampledRate, 13300.0);
        parDcHp.reset();
        parLowPass.reset();
        parHighPass.reset();
        parMillerLp.reset();

        lastCalMode = -1;
        lastAltTube = false;
        lastMillerBand = -1;
        lastAirEnabled = false;
        lastAirAmount = -1.0f;
    }

    void reset() noexcept
    {
        hbStage1.reset();
        hbStage2.reset();
        hbStage3.reset();
        dcBlocker.reset();
        calPeak.reset();
        calShelf.reset();
        parDcHp.reset();
        parLowPass.reset();
        parHighPass.reset();
        parMillerLp.reset();
        airShelf.reset();
    }

    void updateFilters (int calibrationMode, int harmonicsBand, float airAmount, bool airEnabled, bool altTube = false) noexcept
    {
        if (calibrationMode != lastCalMode)
        {
            lastCalMode = calibrationMode;
            if (calibrationMode == 0)      // Dark
            {
                calPeak.makePeaking             (sampleRate,  3550.0, 0.238, +0.369);
                calShelf.makeBaxandallHighShelf (sampleRate, 11720.0, -2.293, -0.264);
            }
            else if (calibrationMode == 2) // Bright
            {
                calPeak.makePeaking             (sampleRate,  9279.0, 0.462, +1.435);
                calShelf.makeBaxandallHighShelf (sampleRate, 13088.0, +0.719, -0.316);
            }
            else                           // Normal
            {
                calPeak.makePeaking             (sampleRate,  6829.0, 0.373, +1.079);
                calShelf.makeBaxandallHighShelf (sampleRate, 12006.0, -1.150, -0.290);
            }
        }

        if (harmonicsBand != currentHarmonicsBand)
        {
            currentHarmonicsBand = harmonicsBand;
            parLowPass.reset();
            parHighPass.reset();
        }

        if (altTube != lastAltTube || lastMillerBand < 0)
        {
            lastAltTube = altTube;
            lastMillerBand = 0;
            parMillerLp.makeLowPass (oversampledRate, altTube ? 20500.0 : 13300.0);
        }

        if (airEnabled != lastAirEnabled || (airEnabled && std::abs (airAmount - lastAirAmount) > 1.0e-4f))
        {
            if (airEnabled && ! lastAirEnabled)
                airShelf.reset();

            lastAirEnabled = airEnabled;
            lastAirAmount  = airAmount;

            if (airEnabled)
            {
                const double a = juce::jlimit (0.0, 1.0, static_cast<double> (airAmount));
                constexpr double k = 9.5658;
                constexpr double m = 0.7456;
                const double s0 = 1.0 / (1.0 + std::exp (k * m));
                const double s1 = 1.0 / (1.0 + std::exp (-k * (1.0 - m)));
                const double sa = 1.0 / (1.0 + std::exp (-k * (a - m)));
                const double u  = (sa - s0) / (s1 - s0);

                const double dcGainDb = -0.039 + (-0.218 - (-0.039)) * u;
                const double fcHz     = 1406.5 + (9437.1 - 1406.5) * u;
                const double shelfDb  =  0.707 + ( 4.469 -  0.707) * u;
                airShelf.makeBaxandallHighShelf (sampleRate, fcHz, shelfDb, dcGainDb);
            }
        }
    }

    /** Convenience overload computing StageCoeffs on the fly (used by unit tests) */
    inline float processSample (float inputSample,
                                const ProcessParams& p,
                                float& outParTriodeActivity,
                                float& outPentodeActivity,
                                float& outMainTriodeActivity) noexcept
    {
        const StageCoeffs sc = computeStageCoeffs (p);
        return processSampleWithCoeffs (inputSample, sc, outParTriodeActivity, outPentodeActivity, outMainTriodeActivity);
    }

    /** Steady-state sub-blocked channel processor: vertical-SIMD FIRs + zero-spill 256-float tube loops */
    void processBlockWithCoeffs (float* __restrict samples,
                                 int numSamples,
                                 const StageCoeffs& sc,
                                 float& ioInPeak,
                                 float& ioOutPeak,
                                 float& ioMaxParAct,
                                 float& ioMaxPentAct,
                                 float& ioMaxTriAct) noexcept
    {
        constexpr int kSubBlock = 32;
        alignas (32) float buf1x[kSubBlock];
        alignas (32) float buf2x[kSubBlock * 2];
        alignas (32) float buf4x[kSubBlock * 4];
        alignas (32) float buf8x[kSubBlock * 8];
        alignas (32) float bus8x[kSubBlock * 8];
        alignas (32) float par8x[kSubBlock * 8];

        float inPk   = ioInPeak;
        float outPk  = ioOutPeak;
        float maxPar = ioMaxParAct;
        float maxPnt = ioMaxPentAct;
        float maxTri = ioMaxTriAct;

        const bool pentActive = (sc.pentodeGain > 0.0f);
        const bool triActive  = (sc.triodeGain  > 0.0f);
        const bool satActive  = sc.satActive;
        const bool airActive  = sc.airActive;
        const int  harmBand   = currentHarmonicsBand;

        int pos = 0;
        while (pos < numSamples)
        {
            const int n   = juce::jmin (kSubBlock, numSamples - pos);
            const int n2  = n * 2;
            const int n4  = n * 4;
            const int n8  = n * 8;
            float* __restrict blk = samples + pos;

            // 1. Calibration + Density Pre-Gain (1x)
            for (int s = 0; s < n; ++s)
            {
                const float in = blk[s];
                const float aIn = std::abs (in);
                if (aIn > inPk) inPk = aIn;
                buf1x[s] = calShelf.processSample (calPeak.processSample (in)) * sc.densityPreGain;
            }

            // 2. Vertical-SIMD 8x Linear-Phase Polyphase FIR Upsampling
            hbStage1.upsampleBlock<kSubBlock>     (buf1x, n,  LinearPhaseHalfBand47::c, buf2x);
            hbStage2.upsampleBlock<kSubBlock * 2> (buf2x, n2, LinearPhaseHalfBand23::c, buf4x);
            hbStage3.upsampleBlock<kSubBlock * 4> (buf4x, n4, LinearPhaseHalfBand15::c, buf8x);

            // 3A. 6U8A Pentode Stage (tight 8x SIMD loop, zero register spills)
            if (pentActive)
            {
                runPentodeLoop (buf8x, bus8x, n8, sc, maxPnt);
            }
            else
            {
                for (int i = 0; i < n8; ++i)
                    bus8x[i] = 0.0f;
            }

            // 3B. Parallel 12AX7 Stage + Post-Tube Filters
            if (satActive)
            {
                run12AX7Loop (buf8x, par8x, n8, sc);

                const float busLoad = sc.mainBusLoad;
                const float mix     = sc.satMix;

                if (harmBand == 0)
                {
                    const double dcB0 = parDcHp.b0, dcB1 = parDcHp.b1, dcA1 = parDcHp.a1;
                    double dcZ1 = parDcHp.z1;
                    const float lpB0 = parLowPass.b0, lpB1 = parLowPass.b1, lpA1 = parLowPass.a1;
                    float lpZ1 = parLowPass.z1;
                    const float mlB0 = parMillerLp.b0, mlB1 = parMillerLp.b1, mlA1 = parMillerLp.a1;
                    float mlZ1 = parMillerLp.z1;

                    for (int s = 0; s < n; ++s)
                    {
                        float acc = 0.0f;
                        const int base = s * 8;
                        for (int i = 0; i < 8; ++i)
                        {
                            const double inD = static_cast<double> (par8x[base + i]);
                            const double dcO = dcB0 * inD + dcZ1;
                            dcZ1 = dcB1 * inD - dcA1 * dcO;

                            const float s1  = static_cast<float> (dcO);
                            const float lpO = lpB0 * s1 + lpZ1;
                            lpZ1 = lpB1 * s1 - lpA1 * lpO;

                            const float mlO = mlB0 * lpO + mlZ1;
                            mlZ1 = mlB1 * lpO - mlA1 * mlO;

                            const float pf = mlO * mix;
                            bus8x[base + i] = bus8x[base + i] * busLoad + pf;
                            acc += std::abs (pf);
                        }
                        const float act = acc * 0.125f;
                        if (act > maxPar) maxPar = act;
                    }

                    parDcHp.z1     = dcZ1;
                    parLowPass.z1  = lpZ1;
                    parMillerLp.z1 = mlZ1;
                }
                else if (harmBand == 2)
                {
                    const float hpB0 = parHighPass.b0, hpB1 = parHighPass.b1, hpA1 = parHighPass.a1;
                    float hpZ1 = parHighPass.z1;
                    const float mlB0 = parMillerLp.b0, mlB1 = parMillerLp.b1, mlA1 = parMillerLp.a1;
                    float mlZ1 = parMillerLp.z1;

                    for (int s = 0; s < n; ++s)
                    {
                        float acc = 0.0f;
                        const int base = s * 8;
                        for (int i = 0; i < 8; ++i)
                        {
                            const float s0  = par8x[base + i];
                            const float hpO = hpB0 * s0 + hpZ1;
                            hpZ1 = hpB1 * s0 - hpA1 * hpO;

                            const float mlO = mlB0 * hpO + mlZ1;
                            mlZ1 = mlB1 * hpO - mlA1 * mlO;

                            const float pf = mlO * mix;
                            bus8x[base + i] = bus8x[base + i] * busLoad + pf;
                            acc += std::abs (pf);
                        }
                        const float act = acc * 0.125f;
                        if (act > maxPar) maxPar = act;
                    }

                    parHighPass.z1 = hpZ1;
                    parMillerLp.z1 = mlZ1;
                }
                else
                {
                    const double dcB0 = parDcHp.b0, dcB1 = parDcHp.b1, dcA1 = parDcHp.a1;
                    double dcZ1 = parDcHp.z1;
                    const float mlB0 = parMillerLp.b0, mlB1 = parMillerLp.b1, mlA1 = parMillerLp.a1;
                    float mlZ1 = parMillerLp.z1;

                    for (int s = 0; s < n; ++s)
                    {
                        float acc = 0.0f;
                        const int base = s * 8;
                        for (int i = 0; i < 8; ++i)
                        {
                            const double inD = static_cast<double> (par8x[base + i]);
                            const double dcO = dcB0 * inD + dcZ1;
                            dcZ1 = dcB1 * inD - dcA1 * dcO;

                            const float s1  = static_cast<float> (dcO);
                            const float mlO = mlB0 * s1 + mlZ1;
                            mlZ1 = mlB1 * s1 - mlA1 * mlO;

                            const float pf = mlO * mix;
                            bus8x[base + i] = bus8x[base + i] * busLoad + pf;
                            acc += std::abs (pf);
                        }
                        const float act = acc * 0.125f;
                        if (act > maxPar) maxPar = act;
                    }

                    parDcHp.z1     = dcZ1;
                    parMillerLp.z1 = mlZ1;
                }
            }

            // 3C. 6U8A Triode Stage (tight 8x SIMD loop, zero register spills)
            if (triActive)
            {
                runTriodeLoop (bus8x, buf8x, n8, sc, maxTri);
            }
            else
            {
                for (int i = 0; i < n8; ++i)
                    buf8x[i] = 0.0f;
            }

            // 4. Vertical-SIMD 8x Linear-Phase Polyphase FIR Downsampling
            hbStage3.downsampleBlock<kSubBlock * 4> (buf8x, n4, LinearPhaseHalfBand15::c, buf4x);
            hbStage2.downsampleBlock<kSubBlock * 2> (buf4x, n2, LinearPhaseHalfBand23::c, buf2x);
            hbStage1.downsampleBlock<kSubBlock>     (buf2x, n,  LinearPhaseHalfBand47::c, buf1x);

            // 5. Subsonic DC Blocker -> Density Post-Gain -> Air -> Output Level (1x)
            const float dPost = sc.densityPostGain;
            const float outG  = sc.outputGainLin;
            if (airActive)
            {
                for (int s = 0; s < n; ++s)
                {
                    const float wet = airShelf.processSample (dcBlocker.processSample (buf1x[s]) * dPost) * outG;
                    blk[s] = wet;
                    const float aOut = std::abs (wet);
                    if (aOut > outPk) outPk = aOut;
                }
            }
            else
            {
                const float totalG = dPost * outG;
                for (int s = 0; s < n; ++s)
                {
                    const float wet = dcBlocker.processSample (buf1x[s]) * totalG;
                    blk[s] = wet;
                    const float aOut = std::abs (wet);
                    if (aOut > outPk) outPk = aOut;
                }
            }

            pos += n;
        }

        ioInPeak     = inPk;
        ioOutPeak    = outPk;
        ioMaxParAct  = maxPar;
        ioMaxPentAct = maxPnt;
        ioMaxTriAct  = maxTri;
    }

    /** Hot-path sample processor using precomputed StageCoeffs */
    inline float processSampleWithCoeffs (float inputSample,
                                          const StageCoeffs& sc,
                                          float& outParTriodeActivity,
                                          float& outPentodeActivity,
                                          float& outMainTriodeActivity) noexcept
    {
        // 1. Calibration & Density Pre-Gain
        const float x = calShelf.processSample (calPeak.processSample (inputSample)) * sc.densityPreGain;

        // 8x Linear-Phase Polyphase FIR Upsampling (1x -> 2x -> 4x -> 8x)
        float up2_0 = 0.0f, up2_1 = 0.0f;
        hbStage1.upsample (x, up2_0, up2_1);

        alignas (16) std::array<float, 4> up4;
        hbStage2.upsample (up2_0, up4[0], up4[1]);
        hbStage2.upsample (up2_1, up4[2], up4[3]);

        alignas (32) std::array<float, 8> os;
        for (size_t k = 0; k < 4; ++k)
            hbStage3.upsample (up4[k], os[2 * k], os[2 * k + 1]);

        //======================================================================
        // A. 6U8A Pentode Stage (branchless SIMD loop — skip entirely if muted at 0%)
        alignas (32) std::array<float, 8> stageBus;
        float pentActAcc = 0.0f;
        if (sc.pentodeGain > 0.0f)
        {
            const float pGain = sc.pentodeGain;
            for (size_t i = 0; i < 8; ++i)
            {
                const float po = process6U8APentode (os[i] * pGain, sc);
                stageBus[i] = po;
                pentActAcc += std::abs (po);
            }
        }
        else
        {
            stageBus.fill (0.0f);
        }

        //======================================================================
        // B. Parallel 12AX7 Stage (fixed-drive inverting tube -> post-tube filters -> sum before Triode)
        float parActAcc = 0.0f;
        if (sc.satActive)
        {
            alignas (32) std::array<float, 8> parRaw;
            for (size_t i = 0; i < 8; ++i)
                parRaw[i] = process12AX7Triode (os[i], sc);

            const float busLoad = sc.mainBusLoad;
            const float mix     = sc.satMix;

            if (currentHarmonicsBand == 0) // LOW: DC-HPF -> 1660 Hz LPF -> Miller LPF
            {
                const double dcB0 = parDcHp.b0, dcB1 = parDcHp.b1, dcA1 = parDcHp.a1;
                double dcZ1 = parDcHp.z1;
                const float lpB0 = parLowPass.b0, lpB1 = parLowPass.b1, lpA1 = parLowPass.a1;
                float lpZ1 = parLowPass.z1;
                const float mlB0 = parMillerLp.b0, mlB1 = parMillerLp.b1, mlA1 = parMillerLp.a1;
                float mlZ1 = parMillerLp.z1;

                for (size_t i = 0; i < 8; ++i)
                {
                    const double inD = static_cast<double> (parRaw[i]);
                    const double dcO = dcB0 * inD + dcZ1;
                    dcZ1 = dcB1 * inD - dcA1 * dcO;

                    const float s1 = static_cast<float> (dcO);
                    const float lpO = lpB0 * s1 + lpZ1;
                    lpZ1 = lpB1 * s1 - lpA1 * lpO;

                    const float mlO = mlB0 * lpO + mlZ1;
                    mlZ1 = mlB1 * lpO - mlA1 * mlO;

                    const float pf = mlO * mix;
                    stageBus[i] = stageBus[i] * busLoad + pf;
                    parActAcc += std::abs (pf);
                }

                parDcHp.z1     = dcZ1;
                parLowPass.z1  = lpZ1;
                parMillerLp.z1 = mlZ1;
            }
            else if (currentHarmonicsBand == 2) // HIGH: 4669 Hz HPF -> Miller LPF
            {
                const float hpB0 = parHighPass.b0, hpB1 = parHighPass.b1, hpA1 = parHighPass.a1;
                float hpZ1 = parHighPass.z1;
                const float mlB0 = parMillerLp.b0, mlB1 = parMillerLp.b1, mlA1 = parMillerLp.a1;
                float mlZ1 = parMillerLp.z1;

                for (size_t i = 0; i < 8; ++i)
                {
                    const float s0 = parRaw[i];
                    const float hpO = hpB0 * s0 + hpZ1;
                    hpZ1 = hpB1 * s0 - hpA1 * hpO;

                    const float mlO = mlB0 * hpO + mlZ1;
                    mlZ1 = mlB1 * hpO - mlA1 * mlO;

                    const float pf = mlO * mix;
                    stageBus[i] = stageBus[i] * busLoad + pf;
                    parActAcc += std::abs (pf);
                }

                parHighPass.z1 = hpZ1;
                parMillerLp.z1 = mlZ1;
            }
            else // FLAT: DC-HPF -> Miller LPF (13.3 kHz Std / 20.5 kHz Alt)
            {
                const double dcB0 = parDcHp.b0, dcB1 = parDcHp.b1, dcA1 = parDcHp.a1;
                double dcZ1 = parDcHp.z1;
                const float mlB0 = parMillerLp.b0, mlB1 = parMillerLp.b1, mlA1 = parMillerLp.a1;
                float mlZ1 = parMillerLp.z1;

                for (size_t i = 0; i < 8; ++i)
                {
                    const double inD = static_cast<double> (parRaw[i]);
                    const double dcO = dcB0 * inD + dcZ1;
                    dcZ1 = dcB1 * inD - dcA1 * dcO;

                    const float s1 = static_cast<float> (dcO);
                    const float mlO = mlB0 * s1 + mlZ1;
                    mlZ1 = mlB1 * s1 - mlA1 * mlO;

                    const float pf = mlO * mix;
                    stageBus[i] = stageBus[i] * busLoad + pf;
                    parActAcc += std::abs (pf);
                }

                parDcHp.z1     = dcZ1;
                parMillerLp.z1 = mlZ1;
            }
        }

        //======================================================================
        // C. 6U8A Triode Stage (branchless SIMD loop — skip entirely if muted at 0%)
        float triActAcc = 0.0f;
        if (sc.triodeGain > 0.0f)
        {
            const float tGain = sc.triodeGain;
            for (size_t i = 0; i < 8; ++i)
            {
                const float to = process6U8ATriode (stageBus[i] * tGain, sc);
                os[i] = to;
                triActAcc += std::abs (to);
            }
        }
        else
        {
            os.fill (0.0f);
        }

        outParTriodeActivity  = parActAcc  * 0.125f;
        outPentodeActivity    = pentActAcc * 0.125f;
        outMainTriodeActivity = triActAcc  * 0.125f;

        // 8x Linear-Phase Polyphase FIR Downsampling (8x -> 4x -> 2x -> 1x)
        alignas (16) std::array<float, 4> down4;
        for (size_t k = 0; k < 4; ++k)
            down4[k] = hbStage3.downsample (os[2 * k], os[2 * k + 1]);

        const float down2_0 = hbStage2.downsample (down4[0], down4[1]);
        const float down2_1 = hbStage2.downsample (down4[2], down4[3]);
        float wet = hbStage1.downsample (down2_0, down2_1);

        // Subsonic 2 Hz DC blocker
        wet = dcBlocker.processSample (wet);

        // Density post-compensation
        wet *= sc.densityPostGain;

        // Passive Air circuit
        if (sc.airActive)
            wet = airShelf.processSample (wet);

        return wet * sc.outputGainLin;
    }

private:
    //==========================================================================
    /**
        Exact float32-precision (max rel err < 6e-8) branchless inline exp(-y) for y >= 0.
        Uses IEEE-754 exponent scaling + Estrin 5th-order minimax polynomial on [0, 1]; zero libm calls.
    */
    static inline float fastExpNeg (float y) noexcept
    {
        // Clamp at 20.0f: exp(-20) ~ 2.06e-9 (-174 dB, below float32 eps) and prevents e^4 subnormals
        const float yc = (y < 20.0f) ? y : 20.0f;
        const float t  = yc * 1.4426950408889634f; // yc / ln(2)
        const int   k  = static_cast<int> (t);
        const float f  = t - static_cast<float> (k); // in [0, 1)

        const float f2   = f * f;
        const float f4   = f2 * f2;
        const float q01  = 0.99999994f + f * -0.69314313f;
        const float q23  = 0.24017896f + f * -0.05529812f;
        const float q45  = 0.00920918f + f * -0.00094688f;
        const float poly = (q01 + f2 * q23) + f4 * q45;

        const uint32_t bits = static_cast<uint32_t> (127 - k) << 23;
        float pow2NegK;
        std::memcpy (&pow2NegK, &bits, sizeof (float));
        return pow2NegK * poly;
    }

    /**
        Exact float32-precision (max err < 8e-7, ~ -122 dB) division-free branchless
        inline softplus(u) = ln(1 + exp(u)) = max(u, 0) + ln(1 + exp(-|u|)).
        Uses Estrin 7th-order minimax polynomial for ln(1 + e) on [0, 1] with ZERO divisions.
    */
    static inline float fastSoftplus (float u) noexcept
    {
        const float au = std::abs (u);
        const float e  = fastExpNeg (au);
        const float e2 = e * e;
        const float e4 = e2 * e2;

        const float p01 = 0.99999857f + e * -0.49985899f;
        const float p23 = 0.33097526f + e * -0.23454520f;
        const float p45 = 0.14829413f + e * -0.06559031f;

        const float log1pE  = e * ((p01 + e2 * p23) + e4 * (p45 + e2 * 0.01387448f));
        const float posPart = (u > 0.0f) ? u : 0.0f;
        return posPart + log1pE;
    }

    //==========================================================================
    /** Stage 1 — 6U8A Pentode (INVERTING, high-headroom, strictly monotonic, C-infinity smooth) */
    static inline float process6U8APentode (float x, const StageCoeffs& sc) noexcept
    {
        const float x2    = x * x;
        const float x3    = x2 * x;
        const float damp  = 1.0f / (1.0f + 0.02000f * x2);
        const float damp2 = damp * damp;

        const float z = x + (-0.03835f * x2) * damp + (-0.01509f * x3) * damp2;

        const float spP = fastSoftplus ( 3.18334f * z + (-3.18334f * 2.05139f));
        const float spN = fastSoftplus (-2.00000f * z + (-2.00000f * 2.41268f));

        return sc.pentLinSlope * z + sc.pentGainP * spP + sc.pentGainN * spN + sc.pentDcOff;
    }

    //==========================================================================
    /** Stage 2 — 6U8A Triode (INVERTING, strictly monotonic, C-infinity smooth) */
    static inline float process6U8ATriode (float x, const StageCoeffs& sc) noexcept
    {
        const float x2      = x * x;
        const float x3      = x2 * x;
        const float x4      = x2 * x2;
        // Montgomery batch inversion: 1 single division instead of 2 for dampLo & dampHi
        const float denomLo = 1.0f + 0.05f * x2;
        const float denomHi = 1.0f + 8.00000f * x2;
        const float invBoth = 1.0f / (denomLo * denomHi);
        const float dampLo  = denomHi * invBoth;
        const float dampHi  = denomLo * invBoth;

        const float z = x + (sc.triC2 * x2) * dampLo
                          + (-0.01893f * x3) * (dampLo * dampLo)
                          + (0.00858f * x4) * (dampHi * dampHi);

        const float spP = fastSoftplus ( 15.45222f * z + (-15.45222f * 0.77738f));
        const float spN = fastSoftplus ( -5.87432f * z + ( -5.87432f * 1.13170f));

        return sc.triLinSlope * z + sc.triGainP * spP + sc.triGainN * spN + sc.triDcOff;
    }

    //==========================================================================
    /** Parallel 12AX7 Triode Stage (INVERTING, strictly monotonic, C-infinity smooth) */
    static inline float process12AX7Triode (float x, const StageCoeffs& sc) noexcept
    {
        const float x2    = x * x;
        const float x3    = x2 * x;
        const float damp  = 1.0f / (1.0f + 0.15f * x2);
        const float damp2 = damp * damp;

        const float z = x + (sc.satC2 * x2) * damp + (sc.satC3 * x3) * damp2;

        const float spP = fastSoftplus (sc.satGP    * z + sc.satNegGPTP);
        const float spN = fastSoftplus (sc.satNegGN * z + sc.satNegGNTN);

        return sc.satLinSlope * z + sc.satGainP * spP + sc.satGainN * spN + sc.satDcOff;
    }

    //==========================================================================
    /** Isolated noinline SIMD tube loops prevent XMM register spilling across stages */
   #if defined(__GNUC__) || defined(__clang__)
    __attribute__((noinline))
   #endif
    static void runPentodeLoop (const float* __restrict in, float* __restrict out,
                                int n8, const StageCoeffs& sc, float& ioMaxAct) noexcept
    {
        const float pGain = sc.pentodeGain;
        float maxA = ioMaxAct;
        for (int base = 0; base < n8; base += 8)
        {
            float acc = 0.0f;
            for (int i = 0; i < 8; ++i)
            {
                const float po = process6U8APentode (in[base + i] * pGain, sc);
                out[base + i] = po;
                acc += std::abs (po);
            }
            const float act = acc * 0.125f;
            if (act > maxA) maxA = act;
        }
        ioMaxAct = maxA;
    }

   #if defined(__GNUC__) || defined(__clang__)
    __attribute__((noinline))
   #endif
    static void run12AX7Loop (const float* __restrict in, float* __restrict out,
                              int n8, const StageCoeffs& sc) noexcept
    {
        for (int i = 0; i < n8; ++i)
            out[i] = process12AX7Triode (in[i], sc);
    }

   #if defined(__GNUC__) || defined(__clang__)
    __attribute__((noinline))
   #endif
    static void runTriodeLoop (const float* __restrict in, float* __restrict out,
                               int n8, const StageCoeffs& sc, float& ioMaxAct) noexcept
    {
        const float tGain = sc.triodeGain;
        float maxA = ioMaxAct;
        for (int base = 0; base < n8; base += 8)
        {
            float acc = 0.0f;
            for (int i = 0; i < 8; ++i)
            {
                const float to = process6U8ATriode (in[base + i] * tGain, sc);
                out[base + i] = to;
                acc += std::abs (to);
            }
            const float act = acc * 0.125f;
            if (act > maxA) maxA = act;
        }
        ioMaxAct = maxA;
    }

    //==========================================================================
    double sampleRate = 44100.0;
    double oversampledRate = 352800.0;
    int currentHarmonicsBand = 1;
    int lastCalMode = -1;
    bool lastAltTube = false;
    int lastMillerBand = -1;
    bool lastAirEnabled = false;
    float lastAirAmount = -1.0f;

    LinearPhaseHalfBand47 hbStage1;
    LinearPhaseHalfBand23 hbStage2;
    LinearPhaseHalfBand15 hbStage3;
    SubsonicDCBlocker dcBlocker;
    Biquad calPeak, calShelf;
    OnePole parDcHp;
    OnePoleF parLowPass, parHighPass, parMillerLp;
    Biquad airShelf;
};

} // namespace TriPentTriDSP
