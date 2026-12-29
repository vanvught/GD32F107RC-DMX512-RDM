/**
 * @file main.cpp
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

#include <cstdio>
#include <array>
#include <optional>

#include "board.h"
#include "watchdog.h"
#include "displayudf.h"
#include "board_statusled.h"
#include "json/displayudfparams.h"
#include "rdm_device.h"
#include "rdm_responder.h"
#include "rdm_sensors.h"
#include "rdm_personality.h"
#include "json/pixeldmxparams.h"
#include "pixeldmxparamsrdm.h"
#include "pixeltestpattern.h"
#include "pixeldmx.h"
#include "firmware/pixeldmx/show.h"
#include "configstore.h"
#include "firmware/firmwareversion.h"
#include "software_version.h"
#include "is_config_mode.h"
#include "common/utils/utils_flags.h"
#include "configurationstore.h"
#ifndef NO_EMAC
#include "network.h"
#include "remoteconfig.h"
#endif // NO_EMAC

namespace board {
void RebootHandler() {
    PixelDmx::Get().Blackout();
}
} // namespace board

int main() { // NOLINT
    board::Init();
    DisplayUdf display;
    ConfigStore config_store;
#ifndef NO_EMAC
    network::Init();
#endif // NO_EMAC
    FirmwareVersion fw(kSoftwareVersion, __DATE__, __TIME__);

    const auto kIsConfigMode = IsConfigMode();

    fw.Print("RDM Responder");

    PixelDmx pixeldmx;
    PixelTestPattern pixel_test_pattern(pixelpatterns::Pattern::kNone, 1);

    json::PixelDmxParams pixeldmx_params;
    pixeldmx_params.Load();
    pixeldmx_params.Set();

    const auto kTestPattern = pixel_test_pattern.GetPattern();

    PixelDmxParamsRdm pixeldmx_paramsrdm;

#ifdef CONFIG_RDM_MANUFACTURER_PIDS_SET

    static constexpr auto kPersonalityCount = static_cast<uint32_t>(pixel::LedType::kUndefined);

    std::array<std::optional<rdm::Personality>, kPersonalityCount> personality_storage;
    std::array<rdm::Personality*, kPersonalityCount> personalities;

    for (uint32_t index = 0; index < kPersonalityCount; index++) {
        const auto* description = pixel::GetTypeName(static_cast<pixel::LedType>(index));
        personalities[index] = &personality_storage[index].emplace(description, &pixeldmx);
    }

    rdm::Responder rdm_responder(personalities.data(), personalities.size(), static_cast<uint32_t>(pixeldmx.GetType()) + 1U);

#else

    char description[rdm::personality::kDescriptionMaxLength];

    pixeldmx::paramsdmx::SetPersonalityDescription(description);

    rdm::Personality personality(description, &pixeldmx);
    rdm::Personality personality_config("Config mode", &pixeldmx_paramsrdm);

    std::array<rdm::Personality*, 2> personalities{&personality, &personality_config};

    rdm::Responder rdm_responder(personalities.data(), personalities.size());

#endif // CONFIG_RDM_MANUFACTURER_PIDS_SET

    rdm_responder.Init();
    rdm_responder.Start();
    rdm_responder.DmxDisableOutput(!kIsConfigMode && (kTestPattern != pixelpatterns::Pattern::kNone));
    rdm_responder.Print();

    if (kIsConfigMode) {
        pixeldmx_paramsrdm.Print();
    } else {
        pixeldmx.Print();
    }

    if (kIsConfigMode) {
        puts("Config mode");
    }

#ifndef NO_EMAC
    RemoteConfig remote_config(remoteconfig::Output::PIXEL);
#endif // NO_EMAC

    display.SetTitle("RDM Responder Pixel 1");
    display.Set(2, displayudf::Labels::kVersion);
    display.Set(6, displayudf::Labels::kDmxStartAddress);

    json::DisplayUdfParams displayudf_params;
    displayudf_params.Load();
    displayudf_params.SetAndShow();

    common::firmware::pixeldmx::Show(7, kTestPattern);

    if (kIsConfigMode) {
        display.ClearLine(3);
        display.ClearLine(4);
        display.Write(4, "Config Mode");
        display.ClearLine(5);
    }

    board::statusled::SetMode(board::statusled::Mode::kNormal);
    watchdog::Init();

    for (;;) {
        watchdog::Feed();
        rdm_responder.Run();
        pixel_test_pattern.Run();
        rdm::Sensors::Get()->Run();
        display.Run();
        board::Run();
#ifndef NO_EMAC
        network::Run();
#endif // NO_EMAC
    }
}
