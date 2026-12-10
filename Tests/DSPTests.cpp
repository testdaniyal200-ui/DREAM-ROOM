#include "DreamEngine.h"
#include "FactoryPresets.h"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <random>
#include <string>

namespace
{
    constexpr int numPresets = (int) (sizeof (factoryPresets) / sizeof (factoryPresets[0]));
    constexpr double pi = 3.14159265358979323846;

    void check (bool condition, const std::string& what)
    {
        if (! condition)
        {
            std::cerr << "FAIL " << what << '\n';
            std::exit (1);
        }

        std::cout << "PASS " << what << '\n';
    }

    double dbToLinear (double db) { return std::pow (10.0, db / 20.0); }

    struct NoiseResult
    {
        double rms = 0.0;
        double peak = 0.0;
    };

    NoiseResult runNoise (dream::Engine& engine, double sampleRate, double seconds,
                          float amplitude, unsigned seed)
    {
        std::mt19937 rng (seed);
        std::uniform_real_distribution<float> dist (-1.0f, 1.0f);

        double sum = 0.0;
        double peak = 0.0;
        const int samples = (int) (sampleRate * seconds);

        for (int i = 0; i < samples; ++i)
        {
            float left  = dist (rng) * amplitude;
            float right = dist (rng) * amplitude;
            engine.process (left, right);

            sum += (double) left * left + (double) right * right;
            peak = std::max (peak, (double) std::max (std::abs (left), std::abs (right)));
        }

        return { std::sqrt (sum / (2.0 * samples)), peak };
    }

    void testPresetTable()
    {
        check (numPresets == 50, "50 factory presets");

        bool valid = true;

        for (int preset = 0; preset < numPresets; ++preset)
        {
            for (size_t i = 0; i < dream::Count; ++i)
            {
                const float value = factoryPresets[preset].values[i];

                if (! std::isfinite (value)
                    || value < dream::specs[i].lo || value > dream::specs[i].hi)
                {
                    std::cerr << "  " << factoryPresets[preset].name
                              << " parameter " << dream::specs[i].name << '\n';
                    valid = false;
                }
            }
        }

        check (valid, "all preset parameters inside their declared ranges");
    }

    void testUnityAndBypass()
    {
        for (double sampleRate : { 44100.0, 48000.0, 96000.0, 192000.0 })
        {
            dream::Engine engine;
            engine.prepare (sampleRate);

            auto values = dream::defaults();
            values[dream::Mix] = 0.0f;
            values[dream::Output] = 0.0f;
            engine.set (values);
            engine.snap();

            float left = 0.3f, right = -0.2f;
            engine.process (left, right);

            check (std::abs (left - 0.3f) < 1.0e-6f && std::abs (right + 0.2f) < 1.0e-6f,
                   "dry path is unity at 0% mix, " + std::to_string ((int) sampleRate) + " Hz");

            values[dream::Bypass] = 1.0f;
            values[dream::Mix] = 100.0f;
            engine.set (values);
            engine.snap();

            left = 0.25f;
            right = -0.5f;
            engine.process (left, right);

            check (std::abs (left - 0.25f) < 1.0e-6f && std::abs (right + 0.5f) < 1.0e-6f,
                   "bypass is unity, " + std::to_string ((int) sampleRate) + " Hz");
        }
    }

    void testImpulseResponse()
    {
        for (double sampleRate : { 44100.0, 48000.0, 96000.0, 192000.0 })
        {
            dream::Engine engine;
            engine.prepare (sampleRate);

            auto values = dream::defaults();
            values[dream::Mix] = 100.0f;
            values[dream::Decay] = 4.2f;
            values[dream::Output] = 0.0f;
            engine.set (values);
            engine.snap();

            double early = 0.0, late = 0.0;
            bool finite = true;
            float left = 0.0f, right = 0.0f;

            for (int n = 0; n < (int) (sampleRate * 9.0); ++n)
            {
                left  = n == 0 ? 1.0f : 0.0f;
                right = left;
                engine.process (left, right);

                finite = finite && std::isfinite (left) && std::isfinite (right)
                                  && std::abs (left) < 4.0f && std::abs (right) < 4.0f;

                if (n < (int) (sampleRate * 2.0))
                    early += (double) left * left + (double) right * right;

                if (n > (int) (sampleRate * 7.0))
                    late += (double) left * left + (double) right * right;
            }

            check (finite, "impulse response stays finite and bounded, "
                               + std::to_string ((int) sampleRate) + " Hz");
            check (early > 1.0e-3 && late < early * 0.05,
                   "reverb tail decays, " + std::to_string ((int) sampleRate) + " Hz");
        }
    }

    void testWetLevel()
    {
        // Regression test for the wet path being 10-20 dB too quiet. At 100% wet a
        // noise signal must sit within a few dB of the dry input level.
        const double sampleRate = 48000.0;
        const double inputRms = 0.25 / std::sqrt (3.0);
        double quietest = 1.0e9, loudest = -1.0e9;

        for (int preset = 0; preset < numPresets; ++preset)
        {
            dream::Engine engine;
            engine.prepare (sampleRate);

            auto values = factoryPresets[preset].values;
            values[dream::Mix] = 100.0f;
            values[dream::Output] = 0.0f;
            engine.set (values);
            engine.snap();

            const auto result = runNoise (engine, sampleRate, 3.0, 0.25f, 1234u + (unsigned) preset);
            const double gainDb = 20.0 * std::log10 (std::max (result.rms, 1.0e-9) / inputRms);

            quietest = std::min (quietest, gainDb);
            loudest  = std::max (loudest, gainDb);

            if (gainDb < -12.0 || gainDb > 3.0)
                std::cerr << "  " << factoryPresets[preset].name << ": " << gainDb << " dB\n";
        }

        check (quietest >= -12.0 && loudest <= 3.0,
               "100% wet level is within -12..+3 dB of the dry input");

        // Default preset at the documented 70% mix must sit at a usable level.
        dream::Engine engine;
        engine.prepare (sampleRate);
        engine.set (dream::defaults());
        engine.snap();

        const auto result = runNoise (engine, sampleRate, 4.0, 0.25f, 7u);
        const double gainDb = 20.0 * std::log10 (result.rms / inputRms);

        check (gainDb > -6.0 && gainDb < 3.0, "default preset mix level is close to unity");
    }

    void testStability()
    {
        for (double sampleRate : { 8000.0, 44100.0, 192000.0, 384000.0 })
        {
            dream::Engine engine;
            engine.prepare (sampleRate);

            auto values = dream::defaults();
            values[dream::Mix] = 100.0f;
            values[dream::Decay] = 20.0f;
            values[dream::Size] = 100.0f;
            values[dream::Drift] = 100.0f;
            values[dream::Chorus] = 100.0f;
            values[dream::Depth] = 100.0f;
            values[dream::Width] = 150.0f;
            values[dream::Damp] = 0.0f;
            values[dream::High] = 20000.0f;
            values[dream::Low] = 20.0f;
            values[dream::Dream] = 100.0f;
            engine.set (values);
            engine.snap();

            bool finite = true;
            float left = 0.0f, right = 0.0f;
            const int samples = (int) std::min (sampleRate * 6.0, 48000.0 * 12.0);

            for (int n = 0; n < samples; ++n)
            {
                left  = 0.3f * std::sin ((float) n * 0.021f);
                right = left;
                engine.process (left, right);
                finite = finite && std::isfinite (left) && std::isfinite (right)
                                  && std::abs (left) < 4.0f && std::abs (right) < 4.0f;
            }

            check (finite, "extreme settings stay stable at "
                               + std::to_string ((int) sampleRate) + " Hz");
        }
    }

    void testInvalidInputAndState()
    {
        dream::Engine engine;
        engine.prepare (48000.0);

        auto values = dream::defaults();
        values[dream::Mix] = 100.0f;
        engine.set (values);
        engine.snap();

        float left = std::nanf (""), right = std::numeric_limits<float>::infinity();
        engine.process (left, right);

        check (std::isfinite (left) && std::isfinite (right), "NaN/Inf input is sanitised");

        left = right = 0.1f;

        for (int i = 0; i < 48000; ++i)
            engine.process (left, right);

        check (std::isfinite (left) && std::isfinite (right) && std::abs (left) < 1.0f,
               "engine recovers after invalid input");

        dream::Values invalid;
        invalid.fill (std::nanf (""));

        for (size_t i = 0; i < invalid.size(); ++i)
            invalid[i] = std::nanf ("");

        invalid[dream::Mix] = 1000.0f;
        invalid[dream::Bypass] = -5.0f;

        engine.set (invalid);
        engine.snap();

        left = right = 0.2f;
        engine.process (left, right);

        check (std::isfinite (left) && std::isfinite (right),
               "out of range / NaN parameter values are clamped");
    }

    void testDcBlocking()
    {
        const double sampleRate = 48000.0;
        dream::Engine engine;
        engine.prepare (sampleRate);

        auto values = dream::defaults();
        values[dream::Mix] = 100.0f;
        values[dream::Output] = 0.0f;
        engine.set (values);
        engine.snap();

        double sum = 0.0;
        int count = 0;
        float left = 0.1f, right = 0.1f;

        for (int i = 0; i < (int) (sampleRate * 4.0); ++i)
        {
            left = right = 0.1f;
            engine.process (left, right);

            if (i > (int) (sampleRate * 2.0))
            {
                sum += (double) left + right;
                count += 2;
            }
        }

        check (std::abs (sum / count) < 1.0e-3, "DC is removed from the wet path");
    }


    void testDelayInterpolationWrap()
    {
        // Regression test for an off-by-one found with AddressSanitizer: a
        // delay time a hair larger than the write position wraps to (almost)
        // exactly the buffer length and the float addition used to round the
        // read position up to exactly buffer.size().
        dream::Delay delay;
        delay.prepare (1000);

        for (size_t i = 0; i < delay.buffer.size(); ++i)
            delay.buffer[i] = (float) i;

        for (size_t position : { 0u, 1u, 314u, 500u, 998u, 999u })
        {
            delay.writePos = position;

            for (float offset : { 0.0001f, 0.00049f, 0.01f, 0.5f, 0.9999f })
            {
                const float forward = delay.read ((float) position + offset);
                const float backward = delay.read ((float) position - offset);
                check (std::isfinite (forward) && forward >= 0.0f && forward <= 1000.0f,
                       "delay interpolation stays in range (forward)");
                check (std::isfinite (backward) && backward >= 0.0f && backward <= 1000.0f,
                       "delay interpolation stays in range (backward)");
            }
        }

        check (std::isfinite (delay.read (std::numeric_limits<float>::quiet_NaN())),
               "delay interpolation ignores NaN delay times");
        check (std::isfinite (delay.read (std::numeric_limits<float>::infinity())),
               "delay interpolation handles infinite delay times");
    }

    void testModulation()
    {
        dream::Engine engine;
        engine.prepare (48000.0);

        auto values = dream::defaults();
        values[dream::Depth] = 100.0f;
        engine.set (values);
        engine.snap();

        float left = 0.0f, right = 0.0f;
        double peak = 0.0;

        for (int i = 0; i < 48000 * 2; ++i)
        {
            engine.process (left, right);
            peak = std::max (peak, (double) std::abs (engine.modulation()));
        }

        check (peak <= 1.0001 && peak > 0.9, "modulation output stays in the -1..1 range");
    }
}

int main()
{
    testPresetTable();
    testUnityAndBypass();
    testImpulseResponse();
    testWetLevel();
    testStability();
    testInvalidInputAndState();
    testDcBlocking();
    testModulation();
    testDelayInterpolationWrap();

    std::cout << "All DSP tests passed.\n";
    return 0;
}
