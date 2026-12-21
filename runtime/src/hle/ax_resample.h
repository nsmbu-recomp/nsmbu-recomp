#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>

namespace ax_resample {

constexpr int kPhases = 64;
struct TapTable {
    float c[kPhases][4];
};
inline TapTable make_taps(double cutoff) {
    TapTable t{};
    const double pi = 3.14159265358979323846;
    for (int p = 0; p < kPhases; ++p) {
        const double f = double(p) / kPhases;
        double h[4], sum = 0;
        for (int k = 0; k < 4; ++k) {
            const double x = double(k - 1) - f;
            const double w = 0.5 * (1 + std::cos(pi * x / 2));
            const double a = pi * cutoff * x;
            h[k] = (std::fabs(a) < 1e-12 ? 1.0 : std::sin(a) / a) * w;
            sum += h[k];
        }
        for (int k = 0; k < 4; ++k) t.c[p][k] = float(h[k] / sum);
    }
    return t;
}
inline const TapTable& taps(int strength) {
    static const TapTable t[3] = {make_taps(1.0), make_taps(0.75), make_taps(0.5)};
    return t[strength < 0 || strength > 2 ? 0 : strength];
}

constexpr int kUpTaps = 24;
struct UpTable {
    float c[3][kUpTaps];
};
inline double bessel_i0(double x) {
    double sum = 1, term = 1;
    for (int k = 1; k < 40; ++k) {
        term *= (x / (2 * k)) * (x / (2 * k));
        sum += term;
    }
    return sum;
}
inline UpTable make_up() {
    constexpr int N = 3 * kUpTaps;
    const double pi = 3.14159265358979323846, beta = 8.0, fc = 15000.0 / 96000.0;
    double h[N];
    for (int j = 0; j < N; ++j) {
        const double m = j - (N - 1) / 2.0, r = 2.0 * j / (N - 1) - 1;
        const double s = std::fabs(m) < 1e-12 ? 2 * fc : std::sin(2 * pi * fc * m) / (pi * m);
        h[j] = s * bessel_i0(beta * std::sqrt(std::fmax(0.0, 1 - r * r))) / bessel_i0(beta);
    }
    UpTable t{};
    for (int p = 0; p < 3; ++p) {
        double sum = 0;
        for (int k = 0; k < kUpTaps; ++k) sum += h[p + 3 * k];
        for (int k = 0; k < kUpTaps; ++k) t.c[p][k] = float(h[p + 3 * k] / sum);
    }
    return t;
}
inline const UpTable& up_table() {
    static const UpTable t = make_up();
    return t;
}
struct UpHist {
    float x[kUpTaps - 1];
};
inline void upsample(const int32_t* in, int n, int32_t* out, UpHist& hist, int shift) {
    constexpr int H = kUpTaps - 1;
    float buf[H + 256];
    if (n > 256) n = 256;
    std::memcpy(buf, hist.x, sizeof hist.x);
    for (int i = 0; i < n; ++i) buf[H + i] = float(in[i]);
    const UpTable& t = up_table();
    for (int m = 0; m < n * 3 / 2; ++m) {
        const int p = (2 * m) % 3, base = H + (2 * m) / 3;
        float acc = 0;
        for (int k = 0; k < kUpTaps; ++k) acc += t.c[p][k] * buf[base - k];
        acc = std::fmin(std::fmax(acc, -2147483648.0f), 2147483520.0f);
        out[m] = int32_t(std::lrint(acc)) >> shift;
    }
    std::memcpy(hist.x, buf + n, sizeof hist.x);
}

}
