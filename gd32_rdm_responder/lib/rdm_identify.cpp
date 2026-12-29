/**
 * @file rdm_identify.cpp
 *
 */
/* Copyright (C) 2021-2026 by Arjan van Vught mailto:info@gd32-dmx.org
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:

 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.

 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
 * THE SOFTWARE.
 */

#include "rdm_identify.h"
#include "rdm_responder.h"
#include "pixeltestpattern.h"
#include "rdm_debug.h"

namespace rdm::identify {
namespace {
bool s_is_on;
pixelpatterns::Pattern s_pattern;
} // namespace

void On(Mode mode) {
    RDM_DEBUG_ENTRY();
    RDM_DEBUG_PRINTF("Mode=%u, s_is_on=%s", static_cast<unsigned>(mode), s_is_on ? "true" : "false");

    if ((mode == Mode::kLoud) && (!s_is_on)) {
        s_is_on = true;
        s_pattern = PixelTestPattern::Instance().GetPattern();
        PixelTestPattern::Instance().SetPattern(pixelpatterns::Pattern::kFade);
        rdm::Responder::Get()->DmxDisableOutput(true);
    }

    RDM_DEBUG_EXIT();
}

void Off([[maybe_unused]] Mode mode) {
    RDM_DEBUG_ENTRY();
    RDM_DEBUG_PRINTF("Mode=%u, s_is_on=%s", static_cast<unsigned>(mode), s_is_on ? "true" : "false");

    if (s_is_on) {
        s_is_on = false;
        PixelTestPattern::Instance().SetPattern(s_pattern);
        rdm::Responder::Get()->DmxDisableOutput(pixelpatterns::Pattern::kNone != s_pattern);
    }

    RDM_DEBUG_EXIT();
}
} // namespace rdm::identify
