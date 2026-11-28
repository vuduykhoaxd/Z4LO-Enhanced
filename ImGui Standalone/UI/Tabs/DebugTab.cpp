#include "DebugTab.h"
#include "../Widgets.h"
#include "../Drawing.h"
#include <string>
#include <vector>
using namespace Widgets;
#include "../../Command/JavaScript.h"
#include "../../Core/Actions.hpp"
#include "../../Core/ExecuteJS.hpp"
#include "../../Utils/Zalo_Utils.hpp"
#include "../../Utils/FileDialog.hpp"

namespace {
    std::string g_debugStatus;
}

namespace Tabs {
    void RenderDebugTab()
    {
        const bool isRunning = IsZaloRunning();
        BeginCard(Drawing::T("debug_title"), Drawing::T("debug_desc"), isRunning ? "Online" : "Offline", isRunning);

        ImGui::Text(Drawing::T("zalo_status"),
            isRunning ? Drawing::T("running") : Drawing::T("not_running"));

        ImGui::Spacing();
        ImGui::Spacing();

        if (DangerButton(Drawing::T("force_stop"), P(170.f, 34.f)))
        {
            ForceStopZalo();
            g_debugStatus = "Zalo process stopped.";
        }
        ImGui::SameLine(0.f, 12.f);
        if (PrimaryButton(Drawing::T("open_debug"), P(210.f, 34.f)))
        {
            OpenZaloDebugging();
            g_debugStatus = "Launching Zalo with --remote-debugging-port=9222...";
        }

        ImGui::Spacing();
        ImGui::Spacing();

        if (SecondaryButton(Drawing::T("disable_touch"), P(210.f, 34.f)))
        {
            ExecuteJavaScript(SIMULATE_MOUSE_JS, true);
            ExecuteJavaScript(SIMULATE_TOUCH_JS, true);
            g_debugStatus = "Touch emulation disabled.";
        }
        ImGui::SameLine(0.f, 12.f);
        if (SecondaryButton(Drawing::T("test_cdp"), P(190.f, 34.f)))
        {
            const std::string ws = GetWebSocketUrl();
            g_debugStatus = ws.empty()
                ? "No debuggable Zalo page on port 9222."
                : "CDP connected: " + ws;
        }

        StatusLine(g_debugStatus);
        EndCard();
    }
} // namespace Tabs
