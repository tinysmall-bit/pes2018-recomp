// The internal multiplier's arithmetic (runtime/gpu/vulkan/render_scale.h):
// the nine sizes the launcher offers, the rounding of a hand-written scale to a
// quarter step, and the surface scale a device's largest image forces on a
// surface that would not otherwise fit.
//
// The last is the black-texture rule: a 3328-row crowd atlas at 1.5x is 4992
// rows, no 4096-pixel image holds it, and before FitSurfaceScale the image was
// refused and the surface drew nothing. It asserts rather than reports, so
// ctest is a yes or a no, and it needs no device, disc or guest image.
#include "gpu/vulkan/render_scale.h"

#include <cmath>
#include <cstdio>
#include <string>

namespace
{
    int g_checks = 0;
    int g_failures = 0;

    void Check(bool ok, const std::string& what)
    {
        g_checks++;
        if (ok) return;
        g_failures++;
        std::fprintf(stdout, "FAIL: %s\n", what.c_str());
    }

    bool Near(float a, float b)
    {
        return std::fabs(double(a) - double(b)) < 1e-6;
    }

    void CheckScale(float got, float want, const std::string& what)
    {
        Check(Near(got, want), what + ": got " + std::to_string(got) + ", want " + std::to_string(want));
    }
}

int main()
{
    // Every step the launcher offers is its own size, and the odd ones are not
    // rounded onto their neighbours.
    {
        const struct { float scale; uint32_t width, height; } steps[] = {
            { 0.5f, 640, 360 },   { 0.75f, 960, 540 },  { 1.0f, 1280, 720 },
            { 1.25f, 1600, 900 }, { 1.5f, 1920, 1080 }, { 1.75f, 2240, 1260 },
            { 2.0f, 2560, 1440 }, { 2.5f, 3200, 1800 }, { 3.0f, 3840, 2160 },
        };
        for (const auto& step : steps)
        {
            const std::string at = std::to_string(step.scale) + "x";
            Check(vk::scale::PresentDim(1280, step.scale) == step.width, at + " is " + std::to_string(step.width) + " wide");
            Check(vk::scale::PresentDim(720, step.scale) == step.height, at + " is " + std::to_string(step.height) + " tall");
        }
        Check(vk::scale::PresentDim(1280, 1.25f) == 1600 && vk::scale::PresentDim(720, 1.25f) == 900,
              "1.25x is exactly 1600x900");
    }

    // A hand-written scale is rounded to the nearest quarter step and kept in
    // the range the menu offers; nothing can ask for a size no step rounds to.
    {
        CheckScale(vk::scale::Snap(0.6f), 0.5f, "0.6 rounds down to 0.5");
        CheckScale(vk::scale::Snap(0.7f), 0.75f, "0.7 rounds up to 0.75");
        CheckScale(vk::scale::Snap(0.99f), 1.0f, "0.99 rounds to 1");
        CheckScale(vk::scale::Snap(1.13f), 1.25f, "1.13 rounds to 1.25");
        CheckScale(vk::scale::Snap(1.4f), 1.5f, "1.4 rounds to 1.5");
        CheckScale(vk::scale::Snap(2.3f), 2.25f, "2.3 rounds to a quarter step (2.25)");
        CheckScale(vk::scale::Snap(0.1f), 0.5f, "below the least step it is the least");
        CheckScale(vk::scale::Snap(9.0f), 3.0f, "above the most step it is the most");
        CheckScale(vk::scale::Snap(-2.0f), 0.5f, "a negative scale is the least");
    }

    // The frame itself is lowered only when the title's largest surface does
    // not fit: 4096 holds 1x (1280x720) and 2x (2560x1440) but not 2.5x's
    // 3200x1800 -- and 2x, 2.5x and 3x all fit an 8192-pixel image.
    {
        CheckScale(vk::scale::FitFrameScale(1.0f, 4096), 1.0f, "1x fits 4096");
        CheckScale(vk::scale::FitFrameScale(2.0f, 4096), 2.0f, "2x fits 4096");
        CheckScale(vk::scale::FitFrameScale(3.0f, 4096), 3.0f, "3x's 3840 fits 4096");
        CheckScale(vk::scale::FitFrameScale(3.0f, 2048), 1.5f, "2048 holds 1.5x (1920x1080) and not 1.75x");
        CheckScale(vk::scale::FitFrameScale(1.5f, 16384), 1.5f, "a large limit keeps 1.5x");
    }

    // A surface that fits is drawn at the scale it asked for: the ordinary
    // full-frame 1280x720 at 1.5x is 1920x1080, well inside 4096.
    {
        CheckScale(vk::scale::FitSurfaceScale(1280, 720, 1.0f, 1.5f, 4096), 1.0f,
                   "1280x720 at 1.5x keeps its own scale");
        Check(std::lround(1280 * 1.5) == 1920 && std::lround(720 * 1.5) == 1080,
              "1280x720 at 1.5x is 1920x1080");
    }

    // The case the reports were about: the crowd atlas. 3328 rows at 1.5x is
    // 4992, which a 4096-pixel image refuses; the surface drops a quarter step to
    // 0.75 (3744 rows), which draws it whole rather than not at all.
    {
        const float fitted = vk::scale::FitSurfaceScale(128, 3328, 1.0f, 1.5f, 4096);
        CheckScale(fitted, 0.75f, "a 3328-row atlas at 1.5x falls back a quarter step on a 4096 device");
        Check(std::lround(3328 * fitted * 1.5) <= 4096, "the fitted atlas fits the image limit");
        Check(std::lround(3328 * fitted * 1.5) == 3744, "and it is drawn whole at 3744 rows, not truncated");
    }

    // The same surface on an 8192-pixel device keeps 1.5x, so the fallback is
    // the limit's doing and not a downgrade of the scale itself.
    {
        const float fitted = vk::scale::FitSurfaceScale(128, 3328, 1.0f, 1.5f, 8192);
        CheckScale(fitted, 1.0f, "3328 rows at 1.5x is 4992, which 8192 holds, so the scale stays");
    }

    // A surface wider than 2048 guest pixels at 2.5x: 2048 * 2.5 is 5120, so a
    // 4096 device steps it down until it fits, and a 8192 device does not.
    {
        const float small = vk::scale::FitSurfaceScale(2048, 2048, 1.0f, 2.5f, 4096);
        Check(std::lround(2048 * small * 2.5) <= 4096, "a 2048-square at 2.5x fits 4096 after fitting");
        CheckScale(vk::scale::FitSurfaceScale(2048, 2048, 1.0f, 2.5f, 8192), 1.0f,
                   "a 2048-square at 2.5x keeps its scale on 8192");
    }

    // Below the least quarter step the exact ratio is used, never zero: a
    // surface 8192 guest pixels wide on a 2048-pixel device still draws.
    {
        const float fitted = vk::scale::FitSurfaceScale(8192, 64, 1.0f, 1.0f, 2048);
        Check(fitted > 0.0f, "a surface too wide for any step still has a positive scale");
        Check(std::lround(8192 * fitted) <= 2048, "and its image fits the limit");
    }

    // The scene scale multiplies: a 0.75 scene at 1.25x is 0.9375 of the
    // title's frame, and the fit is asked about the product, not either alone.
    {
        const float fitted = vk::scale::FitSurfaceScale(1280, 720, 0.75f, 1.25f, 4096);
        CheckScale(fitted, 0.75f, "0.75 of 1280x720 at 1.25x fits 4096");
        Check(std::lround(720 * 0.75 * 1.25) == 675, "and it is 675 rows");
    }

    std::fprintf(stdout, "%d checks, %d failures\n", g_checks, g_failures);
    return g_failures ? 1 : 0;
}
