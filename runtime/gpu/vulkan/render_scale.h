#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

// The arithmetic of the internal multiplier (PES17_SCALE), apart from the
// renderer so that it can be checked without a device.
//
// Two numbers decide whether a picture is drawn or thrown away:
//
//   * the frame scale, `g.scale`: the title's 1280x720 frame times this is
//     what the window shows, and every surface the title draws is this much
//     wider and taller;
//   * the surface scale, `Target::scale`: the scene render scale for
//     full-frame surfaces, 1 for everything else, and -- below -- a lower
//     value for a surface whose scaled size the device's largest image
//     cannot hold.
//
// An image is `round(guest * surfaceScale * frameScale)` pixels each way
// (renderer_state.h, HostOf). vkCreateImage answers an extent over
// maxImageDimension2D with VK_ERROR_UNKNOWN_INITIALIZATION (or a validation
// error and no image), so a surface that does not fit has to be given a
// smaller surface scale -- never a silently truncated image and never a
// skipped draw, which is a black rectangle where the surface was.
namespace vk::scale
{
    // The steps the launcher offers, in order.
    constexpr float kSteps[] = { 0.5f, 0.75f, 1.0f, 1.25f, 1.5f, 1.75f, 2.0f, 2.5f, 3.0f };
    constexpr float kLeast = 0.5f, kMost = 3.0f;

    // A scale asked for by hand (env/env_override) rounded to the nearest
    // quarter step inside the menu's range, so that nothing can ask for a size
    // no step rounds to.
    inline float Snap(float asked)
    {
        if (!(asked == asked)) asked = 1.0f;   // NaN from an unreadable file
        const double quarter = std::round(std::clamp(double(asked), double(kLeast), double(kMost)) * 4.0) / 4.0;
        return float(quarter);
    }

    // The size of the window's frame: the title's 1280x720 times the scale,
    // rounded once so that 1.25x is exactly 1600x900.
    inline uint32_t PresentDim(uint32_t guest, float scale)
    {
        return std::max(1u, uint32_t(std::lround(double(guest) * double(scale))));
    }

    // The largest scale not above `wanted` for a surface of this many guest
    // pixels whose image still fits `limit` pixels each way.
    //
    // `frameScale` is the frame scale the surface is drawn at: the image is
    // guest * scale * frameScale, so 1.5x turns a 3328-row atlas into 4992 rows
    // and a 4096-pixel limit refuses it. The steps down are quarter steps of
    // the frame's scale, which is what the launcher offers; below the least of
    // them the exact ratio that fits is used, because a surface drawn a little
    // smaller is a picture and a surface that does not fit is a hole.
    inline float FitSurfaceScale(uint32_t width, uint32_t height, float wanted, float frameScale,
                                 uint32_t limit)
    {
        if (!limit) return wanted;
        const double frame = frameScale > 0.0f ? double(frameScale) : 1.0;
        const auto fits = [&](double scale)
        {
            return std::lround(double(width) * scale * frame) <= double(limit) &&
                   std::lround(double(height) * scale * frame) <= double(limit);
        };
        double scale = double(wanted);
        if (fits(scale)) return wanted;
        // Quarter steps of the frame's scale, as the launcher counts them.
        const double step = 0.25;
        while (scale - step >= double(kLeast) - 1e-6)
        {
            scale -= step;
            if (fits(scale)) return float(scale);
        }
        scale = double(kLeast);
        if (fits(scale)) return float(scale);
        // Even half of the frame's scale is too big: take the ratio that fits.
        // A zero dimension is not a surface, so it never asks for anything.
        const double byWidth = width ? double(limit) / (double(width) * frame) : scale;
        const double byHeight = height ? double(limit) / (double(height) * frame) : scale;
        const double exact = std::min({ byWidth, byHeight, scale });
        return float(std::max(1.0 / 64.0, exact));
    }

    // The factor a shader multiplies an image's size by to get the size the
    // title gave the surface: the reciprocal of what the image was made at,
    // which is the surface's own scale times the frame's (HostOf).
    //
    // The surface's own scale is not always the frame's: a surface whose scaled
    // size the device's largest image cannot hold is drawn at a smaller scale of
    // its own (FitSurfaceScale), so its resolve copy holds the title's pixels at
    // 0.75 of 1.5x, not at 1.5x. A factor taken from the frame alone samples such
    // a copy as though it were another size -- the texture comes out shifted,
    // stretched or black -- which is why every bound copy carries its own.
    inline float CopyFactor(float surfaceScale, float frameScale)
    {
        if (surfaceScale == 1.0f && frameScale == 1.0f) return 1.0f;
        const double surface = double(surfaceScale) > 0.0 ? double(surfaceScale) : 1.0;
        const double frame = double(frameScale) > 0.0 ? double(frameScale) : 1.0;
        return float(1.0 / (surface * frame));
    }

    // What the shader works out: the size the title gave a texture, from the size
    // of the image the renderer made for it, through CopyFactor.
    inline double GuestSizeOf(double hostSize, float surfaceScale, float frameScale)
    {
        return hostSize * double(CopyFactor(surfaceScale, frameScale));
    }

    // The frame scale the device can hold: the asked-for one, stepped down by
    // quarters until the title's 1280x720 -- what the window's frame and the
    // full-frame surfaces are made of -- fits an image, and never below kLeast.
    // Taller guest surfaces are not this function's business: their own scale is
    // fitted per surface (FitSurfaceScale), so a crowd atlas that does not fit
    // at 1.5x does not drag the whole frame down with it.
    inline float FitFrameScale(float asked, uint32_t limit)
    {
        if (!limit) return asked;
        double scale = double(asked);
        while (scale > double(kLeast) &&
               (std::lround(1280.0 * scale) > double(limit) || std::lround(720.0 * scale) > double(limit)))
            scale -= 0.25;
        return float(std::max(double(kLeast), scale));
    }
}
