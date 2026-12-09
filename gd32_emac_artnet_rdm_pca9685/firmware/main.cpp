/**
 * @file main.cpp
 *
 */
/* Copyright (C) 2023-2026 by Arjan van Vught mailto:info@gd32-dmx.org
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

#include <cstdint>

#include "board.h"
#include "watchdog.h"
#include "network.h"
#include "displayudf.h"
#include "json/displayudfparams.h"
#include "dmxnodenode.h"
#include "dmxnodemsgconst.h"
#include "rdm_personality.h"
#include "artnetrdmresponder.h"
#include "json/pca9685dmxparams.h"
#include "pca9685dmx.h"
#ifdef NODE_SHOWFILE
#include "showfile.h"
#endif // NODE_SHOWFILE
#include "remoteconfig.h"
#include "configstore.h"
#include "firmware/firmwareversion.h"
#include "software_version.h"

namespace board {
void RebootHandler() {
    ArtNetNode::Get()->Stop();
}
} // namespace board

int main() // NOLINT
{
    board::Init();
    DisplayUdf display;
    ConfigStore config_store;
    network::Init();
    FirmwareVersion fw(kSoftwareVersion, __DATE__, __TIME__);

    fw.Print("Art-Net 4 PCA9685");

    Pca9685Dmx pca9685_dmx;

    json::Pca9685DmxParams pca9685_dmx_params;
    pca9685_dmx_params.Load();
    pca9685_dmx_params.Set();

    char description[64];
    snprintf(description, sizeof(description) - 1, "PCA9685");

    DmxNodeNode node;
    node.SetLongName(description);
    node.SetRdm(static_cast<uint32_t>(0), true);
    node.SetOutput(pca9685_dmx.GetPCA9685DmxSet());

    rdm::Personality personality(description, pca9685_dmx.GetPCA9685DmxSet());
    std::array<rdm::Personality*, 1> personalities{&personality};
    
    ArtNetRdmResponder rdm_responder(personalities.data(), personalities.size());

    node.SetRdmResponder(&rdm_responder);

#ifdef NODE_SHOWFILE
    ShowFile showfile;
    showfile.Print();
#endif // NODE_SHOWFILE

    node.Print();
    pca9685_dmx.Print();

    display.SetTitle("Art-Net 4 PCA9685");
    display.Set(2, displayudf::Labels::kIp);
    display.Set(3, displayudf::Labels::kVersion);
    display.Set(4, displayudf::Labels::kHostname);
    display.Set(5, displayudf::Labels::kDmxStartAddress);

    json::DisplayUdfParams displayudf_params;
    displayudf_params.Load();
    displayudf_params.SetAndShow();

    RemoteConfig remote_config(remoteconfig::Output::PWM, node.GetActiveOutputPorts());

    display.TextStatus(DmxNodeMsgConst::kStart, ansi::Colours::Colour::kYellow);

    node.Start();

    display.TextStatus(DmxNodeMsgConst::kStarted, ansi::Colours::Colour::kGreen);

    watchdog::Init();

    for (;;) {
        watchdog::Feed();
        network::Run();
        node.Run();
#ifdef NODE_SHOWFILE
        showfile.Run();
#endif // NODE_SHOWFILE
        board::Run();
    }
}
