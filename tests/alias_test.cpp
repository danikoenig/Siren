// Misst Aliasing + Interpolationsrauschen der Wavetable-Oszillatoren (ohne Filter, ohne Reverb).
// Eine Oszillator-Frequenz liegt exakt auf einem FFT-Bin, damit alle echten Obertoene auf Bins fallen.
// Alles, was nicht auf einem Oberton-Bin liegt, ist Alias oder Interpolationsfehler.
#include "../Source/SirenEngine.h"
#include <cstdio>
#include <complex>
#include <vector>
using namespace siren;

static void fft(std::vector<std::complex<double>>& a)
{
    const size_t n = a.size();
    for (size_t i = 1, j = 0; i < n; ++i) { size_t bit = n >> 1; for (; j & bit; bit >>= 1) j ^= bit; j ^= bit; if (i < j) std::swap(a[i], a[j]); }
    for (size_t len = 2; len <= n; len <<= 1)
    {
        const double ang = -2 * 3.14159265358979323846 / (double) len; std::complex<double> wl(std::cos(ang), std::sin(ang));
        for (size_t i = 0; i < n; i += len) { std::complex<double> w(1); for (size_t j = 0; j < len / 2; ++j) { auto u = a[i + j], v = a[i + j + len / 2] * w; a[i + j] = u + v; a[i + j + len / 2] = u - v; w *= wl; } }
    }
}

int main()
{
    const double sr = 48000.0; const size_t N = 1 << 16;
    Wavetables wt;
    const char* names[8] = { "sine>saw", "sine>square", "pulse/tri", "FM", "wavefold", "organ", "formant", "crushed" };
    const int ms[] = { 40, 120, 250, 500, 1000, 2000, 4000 };                  // Bin-Index der Grundfrequenz: f0 = m * sr / N
    printf("Alias-/Fehlerpegel in dB relativ zum Gesamtsignal (kleiner = besser)\n%-12s", "Tabelle");
    for (int m : ms) printf(" %7.0fHz", m * sr / N);
    printf("\n");
    for (int t = 0; t < 8; ++t)
        for (float fr : { 0.0f, 0.5f, 1.0f })
        {
            printf("%-9s z%.1f", names[t], fr);
            for (int m : ms)
            {
                const double inc = (double) m / (double) N;
                std::vector<std::complex<double>> x(N); double ph = 0.0;
                for (size_t i = 0; i < N; ++i)
                {
#ifdef NEWLOOKUP
                    float v = wt.lookup(t, fr * (Wavetables::numFrames - 1), ph, inc);
#else
                    float v = wt.lookup(t, fr * (Wavetables::numFrames - 1), ph);
#endif
                    const double w = 0.5 - 0.5 * std::cos(2 * 3.14159265358979323846 * (double) i / (double) N);   // Hann
                    x[i] = v * w; ph += inc; ph -= std::floor(ph);
                }
                fft(x);
                double tot = 0, bad = 0;
                for (size_t k = 1; k < N / 2; ++k)
                {
                    const double e = std::norm(x[k]); tot += e;
                    const size_t r = k % (size_t) m; const size_t d = std::min(r, (size_t) m - r);   // Abstand zum naechsten Vielfachen von m
                    if (d > 3) bad += e;                                                              // Hann-Leck: +-3 Bins zaehlen als Oberton
                }
                printf(" %8.1f", 10 * std::log10(std::max(bad / tot, 1e-20)));
            }
            printf("\n");
        }
}
