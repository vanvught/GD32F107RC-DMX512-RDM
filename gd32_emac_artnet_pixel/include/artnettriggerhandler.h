/**
 * @file artnettriggerhandler.h
 */
/* Copyright (C) 2024-2025 by Arjan van Vught mailto:info@gd32-dmx.org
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

#ifndef ARTNETTRIGGERHANDLER_H_
#define ARTNETTRIGGERHANDLER_H_

#include <cassert>

#include "artnettrigger.h"
#include "artnetnode.h"
#include "dmxnode_outputtype.h"
#include "pixelpatterns.h"
#include "pixeltestpattern.h"
#include "display.h"
#include "displayudf.h"
#include "firmware/debug/debug_debug.h"

class ArtNetTriggerHandler {
   public:
    explicit ArtNetTriggerHandler(DmxNodeOutputType* dmx_node_output_type) : dmx_node_output_type_(dmx_node_output_type) {
        assert(s_this == nullptr);
        s_this = this;

        ArtNetNode::Get()->SetArtTriggerCallbackFunctionPtr(StaticCallbackFunction);
    }

    ~ArtNetTriggerHandler() = default;

    void static StaticCallbackFunction(const ArtNetTrigger* trigger) {
        assert(s_this != nullptr);
        s_this->Handler(trigger);
    }

   private:
    void Handler(const ArtNetTrigger* trigger) {
        if (trigger->key == ArtTriggerKey::kArtTriggerKeyShow) {
            ArtNetNode::Get()->SetOutput(dmx_node_output_type_);

            const auto kShow = static_cast<pixelpatterns::Pattern>(trigger->sub_key);

            DEBUG_PRINTF("kShow=%u", static_cast<unsigned>(kShow));

            if (kShow == PixelTestPattern::Instance().GetPattern()) {
                return;
            }

            const auto kIsSet = PixelTestPattern::Instance().SetPattern(kShow);

            DEBUG_PRINTF("kIsSet=%u", static_cast<unsigned>(kIsSet));

            if (!kIsSet) {
                return;
            }

            if (kShow != pixelpatterns::Pattern::kNone) {
                ArtNetNode::Get()->SetOutput(nullptr);
                Display::Get()->ClearLine(6);
                Display::Get()->Printf(6, "%s:%u", PixelPatterns::GetName(kShow), static_cast<uint32_t>(kShow));
            } else {
                dmx_node_output_type_->Blackout(true);
                DisplayUdf::Get()->Show();
            }

            return;
        }

        if (trigger->key == ArtTriggerKey::kArtTriggerUndefined) {
            if (trigger->sub_key == 0) {
                const auto kIsSet = PixelTestPattern::Instance().SetPattern(pixelpatterns::Pattern::kNone);

                DEBUG_PRINTF("kIsSet=%u", static_cast<unsigned>(kIsSet));

                if (!kIsSet) {
                    return;
                }

                ArtNetNode::Get()->SetOutput(nullptr);

                const auto* const kData = &trigger->data[0];
                const uint32_t kColour = kData[0] | (static_cast<uint32_t>(kData[1]) << 8) | (static_cast<uint32_t>(kData[2]) << 16) | (static_cast<uint32_t>(kData[3]) << 24);

                pixel::SetPixelColour(0, kColour);
                pixel::Update();
            }
        }
    }

    DmxNodeOutputType* dmx_node_output_type_;

    static inline ArtNetTriggerHandler* s_this;
};

#endif // ARTNETTRIGGERHANDLER_H_
