#include "hle/ax_resample.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <vector>

namespace {
constexpr double kPi = 3.14159265358979323846;
double level(const std::vector<double>& x, double f, double fs) {
    double re = 0, im = 0, w = 0;
    for (size_t i = 0; i < x.size(); ++i) {
        const double h = 0.5 - 0.5 * std::cos(2 * kPi * i / (x.size() - 1));
        re += x[i] * h * std::cos(2 * kPi * f * i / fs);
        im += x[i] * h * std::sin(2 * kPi * f * i / fs);
        w += h;
    }
    return 20 * std::log10(2 * std::sqrt(re * re + im * im) / w + 1e-30);
}
double image_of(double f) { return 32000 - f < 24000 ? 32000 - f : 48000 - (32000 - f); }
void up_tone(double f, double& tone, double& image) {
    ax_resample::UpHist h{};
    std::vector<double> y;
    int32_t in[96], out[144];
    for (int b = 0, n = 0; b < 200; ++b) {
        for (int i = 0; i < 96; ++i, ++n) in[i] = int32_t(std::lround((1 << 24) * std::sin(2 * kPi * f * n / 32000)));
        ax_resample::upsample(in, 96, out, h, 0);
        if (b >= 10)
            for (int i = 0; i < 144; ++i) y.push_back(out[i] / double(1 << 24));
    }
    tone = level(y, f, 48000);
    image = level(y, image_of(f), 48000);
}
}

int main() {
    for (int s = 0; s < 3; ++s)
        for (int p = 0; p < ax_resample::kPhases; ++p) {
            const float* c = ax_resample::taps(s).c[p];
            assert(std::fabs(c[0] + c[1] + c[2] + c[3] - 1) < 1e-5);
        }
    assert(std::fabs(ax_resample::taps(0).c[0][1] - 1) < 1e-6 && std::fabs(ax_resample::taps(0).c[0][0]) < 1e-6);
    for (double f : {1000.0, 4000.0, 7000.0, 12000.0}) {
        double tone, image;
        up_tone(f, tone, image);
        std::printf("32->48 kHz: %5.0f Hz tone %6.2f dB, image at %5.0f Hz %6.1f dB\n", f, tone, image_of(f), image);
        assert(tone > -0.3 && tone < 0.3);
        assert(image < -60);
    }
    ax_resample::UpHist h{};
    int32_t in[96], out[144];
    for (int i = 0; i < 96; ++i) in[i] = 1000 << 8;
    for (int b = 0; b < 3; ++b) ax_resample::upsample(in, 96, out, h, 8);
    for (int i = 0; i < 144; ++i) assert(std::abs(out[i] - 1000) <= 1);
    std::printf("ax resample tests passed\n");
}
