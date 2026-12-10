#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <vector>

namespace dream
{
constexpr float pi = 3.14159265358979323846f;

enum Param
{
    Dream,
    Size,
    Decay,
    Pre,
    Damp,
    Chorus,
    Drift,
    Width,
    Mix,
    Tone,
    Low,
    High,
    Output,
    Depth,
    Bypass,
    Count
};

struct Spec
{
    const char* id;
    const char* name;
    float lo, hi, step, def;
    const char* unit;
};

inline constexpr std::array<Spec, Count> specs {{
    { "dream",  "Dream",     0.0f,   100.0f, 0.1f, 65.0f,  "%"    },
    { "size",   "Room Size", 0.0f,   100.0f, 0.1f, 72.0f,  "%"    },
    { "decay",  "Decay",     0.2f,    20.0f, 0.01f, 4.2f,  "s"    },
    { "pre",    "Pre-Delay", 0.0f,   250.0f, 0.1f, 24.0f,  "ms"   },
    { "damp",   "Damp",      0.0f,   100.0f, 0.1f, 58.0f,  "%"    },
    { "chorus", "Chorus",    0.0f,   100.0f, 0.1f, 46.0f,  "%"    },
    { "drift",  "Drift",     0.0f,   100.0f, 0.1f, 32.0f,  "%"    },
    { "width",  "Width",     0.0f,   150.0f, 0.1f, 120.0f, "%"    },
    { "mix",    "Mix",       0.0f,   100.0f, 0.1f, 70.0f,  "%"    },
    { "tone",   "Tone",     -9.0f,     9.0f, 0.1f, 0.0f,   "dB"   },
    { "low",    "Low Cut",  20.0f,  1200.0f, 1.0f, 120.0f, "Hz"   },
    { "high",   "High Cut", 1500.0f, 20000.0f, 1.0f, 14500.0f, "Hz" },
    { "output", "Output",  -24.0f,    12.0f, 0.1f, 0.0f,   "dB"   },
    { "depth",  "Depth",     0.0f,   100.0f, 0.1f, 35.0f,  "%"    },
    { "bypass", "Bypass",    0.0f,     1.0f, 1.0f, 0.0f,   ""     }
}};

using Values = std::array<float, Count>;

inline Values defaults()
{
    Values values {};

    for (size_t i = 0; i < values.size(); ++i)
        values[i] = specs[i].def;

    return values;
}

/** Fractional delay line with linear interpolation. */
struct Delay
{
    std::vector<float> buffer;
    size_t writePos = 0;

    void prepare (size_t size)
    {
        buffer.assign (size, 0.0f);
        writePos = 0;
    }

    void clear()
    {
        std::fill (buffer.begin(), buffer.end(), 0.0f);
        writePos = 0;
    }

    float read (float delaySamples) const
    {
        const size_t size = buffer.size();

        if (size < 4)
            return 0.0f;

        if (! std::isfinite (delaySamples))
            delaySamples = 1.0f;

        const float sizeF = (float) size;
        delaySamples = std::clamp (delaySamples, 1.0f, std::max (1.0f, sizeF - 2.0f));

        float position = (float) writePos - delaySamples;

        if (position < 0.0f)
            position += sizeF;

        // Wrapping in float can round a tiny negative position up to exactly
        // the buffer length; without this guard the read below would index one
        // past the end (found with ASan).
        if (position >= sizeF)
            position -= sizeF;

        if (! (position >= 0.0f))
            position = 0.0f;

        auto index = (size_t) position;

        if (index >= size)
            index = size - 1;

        const float fraction = std::max (0.0f, position - (float) index);
        const size_t next = index + 1 < size ? index + 1 : 0;

        return buffer[index] + fraction * (buffer[next] - buffer[index]);
    }

    void push (float value)
    {
        if (buffer.empty())
            return;

        buffer[writePos] = value;

        if (++writePos == buffer.size())
            writePos = 0;
    }
};

struct Filter
{
    float state = 0.0f;

    float lowPass (float x, float a)
    {
        state += (x - state) * a;
        return state;
    }
};

/** Dual modulated delay + eight line orthogonal feedback delay network. */
class Engine
{
public:
    void prepare (double rate)
    {
        sampleRate = std::clamp (rate, 8000.0, 384000.0);
        smoothing = 1.0f - std::exp (-1.0f / (0.025f * (float) sampleRate));

        for (auto& line : lines)
            line.prepare ((size_t) (sampleRate * 0.25) + 8);

        for (auto& line : preDelay)
            line.prepare ((size_t) (sampleRate * 0.26) + 8);

        for (auto& line : modDelay)
            line.prepare ((size_t) (sampleRate * 0.08) + 8);

        reset();
    }

    void reset()
    {
        for (auto& line : lines)    line.clear();
        for (auto& line : preDelay) line.clear();
        for (auto& line : modDelay) line.clear();

        dampers = {};
        lowCut = {};
        highCut = {};
        tilt = {};

        for (size_t i = 0; i < phases.size(); ++i)
            phases[i] = (float) i * 0.78f;

        lfo = 0.0f;
        slowLfo = 0.0f;
        current = target;
        bypass = current[Bypass];
        tick = 0;
        updateCoefficients();
    }

    void set (const Values& values)
    {
        for (size_t i = 0; i < values.size(); ++i)
            target[i] = std::isfinite (values[i]) ? std::clamp (values[i], specs[i].lo, specs[i].hi)
                                                  : specs[i].def;
    }

    void snap()
    {
        current = target;
        bypass = current[Bypass];
        updateCoefficients();
    }

    float modulation() const
    {
        return std::sin (lfo) * current[Depth] * 0.01f;
    }

    void process (float& left, float& right)
    {
        const float dryL = sanitise (left);
        const float dryR = sanitise (right);

        for (size_t i = 0; i < current.size(); ++i)
            current[i] += (target[i] - current[i]) * smoothing;

        if ((tick++ & 31u) == 0u)
            updateCoefficients();

        const float dreamAmount = current[Dream] * 0.01f;
        const float depthAmount = current[Depth] * 0.01f;
        const float scale = 0.55f + 1.65f * current[Size] * 0.01f;

        lfo += 2.0f * pi * (0.18f + 0.13f * dreamAmount) / (float) sampleRate;

        if (lfo > 2.0f * pi)
            lfo -= 2.0f * pi;

        slowLfo += 2.0f * pi * 0.083f / (float) sampleRate;

        if (slowLfo > 2.0f * pi)
            slowLfo -= 2.0f * pi;

        const float dry[2] = { dryL, dryR };
        float wetInput[2] {};

        for (int channel = 0; channel < 2; ++channel)
        {
            float x = dry[channel];
            preDelay[(size_t) channel].push (x);

            const float preSamples = current[Pre] * 0.001f * (float) sampleRate;
            const float delayed = preDelay[(size_t) channel].read (std::max (1.0f, preSamples + 1.0f));
            x = preSamples < 1.0f ? x + (delayed - x) * preSamples : delayed;

            modDelay[(size_t) channel].push (x);

            const float chorusAmount = current[Chorus] * 0.01f * depthAmount * (0.35f + 0.65f * dreamAmount);
            const float driftAmount = current[Drift] * 0.01f * depthAmount * (0.5f + 0.5f * dreamAmount);
            const float drift = std::sin (slowLfo + (float) channel * 0.8f);

            const float tapA = modDelay[(size_t) channel].read (
                (float) sampleRate * (0.014f + 0.005f * chorusAmount * std::sin (lfo + (float) channel * 1.57f)
                                      + 0.004f * driftAmount * drift));

            const float tapB = modDelay[(size_t) channel].read (
                (float) sampleRate * (0.023f + 0.006f * chorusAmount * std::sin (lfo + (float) channel * 2.1f + 2.0f)
                                      - 0.003f * driftAmount * drift));

            wetInput[channel] = x * (1.0f - 0.5f * chorusAmount - 0.3f * driftAmount)
                                + (tapA + tapB) * (0.25f * chorusAmount + 0.15f * driftAmount);
        }

        std::array<float, 8> taps {};
        std::array<float, 8> filtered {};
        float sumL = 0.0f;
        float sumR = 0.0f;

        for (size_t i = 0; i < 8; ++i)
        {
            phases[i] += 2.0f * pi * (0.11f + 0.037f * (float) i) / (float) sampleRate;

            if (phases[i] > 2.0f * pi)
                phases[i] -= 2.0f * pi;

            const float movement = (0.00012f + 0.0013f * current[Drift] * 0.01f)
                                   * depthAmount * dreamAmount * std::sin (phases[i]);

            taps[i] = lines[i].read ((float) sampleRate * (times[i] * scale + movement));
            filtered[i] = dampers[i].lowPass (taps[i], dampCoefficient);

            sumL += taps[i] * ((i & 1u) != 0u ? -1.0f : 1.0f);
            sumR += taps[i] * ((i & 2u) != 0u ? -1.0f : 1.0f);
        }

        // Orthonormal Hadamard feedback matrix (1 / sqrt (8) scaling below).
        for (size_t stride = 1; stride < 8; stride *= 2)
        {
            for (size_t base = 0; base < 8; base += stride * 2)
            {
                for (size_t j = 0; j < stride; ++j)
                {
                    const float a = filtered[base + j];
                    const float b = filtered[base + j + stride];
                    filtered[base + j] = a + b;
                    filtered[base + j + stride] = a - b;
                }
            }
        }

        for (size_t i = 0; i < 8; ++i)
        {
            const float inject = ((i & 1u) != 0u ? -wetInput[0] : wetInput[0])
                                 + ((i & 2u) != 0u ? -wetInput[1] : wetInput[1]);

            lines[i].push (sanitise (inject * 0.19f + filtered[i] * 0.35355339f * feedback[i]));
        }

        float wet[2] {
            sumL * 0.25f + wetInput[0] * 0.15f,
            sumR * 0.25f + wetInput[1] * 0.15f
        };

        const float mid = (wet[0] + wet[1]) * 0.5f;
        const float side = (wet[0] - wet[1]) * 0.5f * current[Width] * 0.01f;
        wet[0] = mid + side;
        wet[1] = mid - side;

        bypass += (target[Bypass] - bypass) * smoothing;

        // Equal power crossfade. The wet path is made up so that a 100% wet signal
        // has roughly the same loudness as the dry input (the raw FDN is very quiet).
        const float mix = current[Mix] * 0.01f;
        const float dryGain = std::cos (mix * pi * 0.5f);
        const float wetGain = std::sin (mix * pi * 0.5f) * wetMakeup;

        float output[2] {};

        for (int channel = 0; channel < 2; ++channel)
        {
            float x = wet[channel];
            x -= lowCut[(size_t) channel].lowPass (x, lowCutCoefficient);
            x = highCut[(size_t) channel].lowPass (x, highCutCoefficient);

            const float low = tilt[(size_t) channel].lowPass (x, tiltCoefficient);
            x = low / toneGain + (x - low) * toneGain;

            float out = (dry[channel] * dryGain + x * wetGain) * outputGain;
            out = out + (dry[channel] - out) * bypass;
            output[channel] = sanitise (out);
        }

        left = output[0];
        right = output[1];
    }

private:
    static constexpr std::array<float, 8> times {
        { 0.0297f, 0.0371f, 0.0411f, 0.0437f, 0.0533f, 0.0593f, 0.0677f, 0.0719f }
    };

    static constexpr float wetMakeup = 3.5f;

    static float sanitise (float x)
    {
        return std::isfinite (x) ? std::clamp (x, -32.0f, 32.0f) : 0.0f;
    }

    float coefficient (float hertz) const
    {
        const float limited = std::min (hertz, (float) sampleRate * 0.45f);
        return 1.0f - std::exp (-2.0f * pi * limited / (float) sampleRate);
    }

    void updateCoefficients()
    {
        lowCutCoefficient  = coefficient (current[Low]);
        highCutCoefficient = coefficient (current[High]);
        tiltCoefficient    = coefficient (950.0f);
        dampCoefficient    = coefficient (16000.0f * std::pow (0.075f, current[Damp] * 0.01f));
        toneGain           = std::pow (10.0f, current[Tone] / 40.0f);
        outputGain         = std::pow (10.0f, current[Output] / 20.0f);

        const float scale = 0.55f + 1.65f * current[Size] * 0.01f;
        const float decay = std::min (25.0f, current[Decay] * (0.65f + 0.7f * current[Dream] * 0.01f));

        for (size_t i = 0; i < 8; ++i)
            feedback[i] = std::min (0.998f, std::pow (10.0f, -3.0f * times[i] * scale / decay));
    }

    double sampleRate = 48000.0;
    float smoothing = 0.001f;
    Values current = defaults();
    Values target = defaults();

    std::array<Delay, 8> lines;
    std::array<Delay, 2> preDelay;
    std::array<Delay, 2> modDelay;

    std::array<Filter, 8> dampers;
    std::array<Filter, 2> lowCut, highCut, tilt;
    std::array<float, 8> phases {};
    std::array<float, 8> feedback {};

    float lfo = 0.0f;
    float slowLfo = 0.0f;
    float bypass = 0.0f;
    unsigned tick = 0;

    float lowCutCoefficient = 0.0f;
    float highCutCoefficient = 0.0f;
    float tiltCoefficient = 0.0f;
    float dampCoefficient = 0.0f;
    float toneGain = 1.0f;
    float outputGain = 1.0f;
};
}
