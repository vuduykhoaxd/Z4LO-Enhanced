#include "MiscTab.h"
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
    // Custom Reaction state (Reaction.txt)
    char        g_reactionText[64] = "oke";
    int         g_reactionType = 252;
    std::string g_reactionStatus;
    bool        g_reactionActive = false;

    // Live config flags state
    std::vector<MiscFlag> g_miscFlags;
    bool                  g_miscFetched = false;
    std::string           g_miscStatus;
    char                  g_miscSearch[96] = "";
    int                   g_miscVisible = 80;
}

namespace Tabs {
    void RenderMiscTab()
    {
        // -----------------------------------------------------------------
        // 1. Custom Message Reaction (Reaction.txt)
        // -----------------------------------------------------------------
        BeginCard(Drawing::T("reaction_title"), Drawing::T("reaction_desc"),
            g_reactionActive ? "Active" : "Off", g_reactionActive);

        ImGui::TextUnformatted(Drawing::T("reaction_text_label"));
        ImGui::SetNextItemWidth(180.f);
        ImGui::InputText("##react_text", g_reactionText, sizeof(g_reactionText));
        ImGui::SameLine(0.f, 16.f);

        ImGui::TextUnformatted(Drawing::T("reaction_type_label"));
        ImGui::SameLine(0.f, 8.f);
        ImGui::SetNextItemWidth(90.f);
        ImGui::InputInt("##react_type", &g_reactionType, 0, 0);

        ImGui::Spacing();
        ImGui::TextDisabled("%s", Drawing::T("reaction_presets"));
        ImGui::SameLine(0.f, 10.f);
        const char* presets[] = { "🤡", "❤️", "🔥", "🎉", "🤣", "💯", "oke", "VIP" };
        for (int i = 0; i < 8; ++i)
        {
            if (i > 0) ImGui::SameLine(0.f, 6.f);
            if (SecondaryButton(presets[i], P(46.f, 26.f)))
            {
                strncpy_s(g_reactionText, presets[i], _TRUNCATE);
            }
        }

        ImGui::Spacing();
        ImGui::Spacing();

        if (PrimaryButton(Drawing::T("apply_reaction"), P(170.f, 32.f)))
        {
            if (ApplyCustomReaction(g_reactionText, g_reactionType, &g_reactionStatus))
            {
                g_reactionActive = true;
            }
        }
        ImGui::SameLine(0.f, 10.f);
        if (DangerButton(Drawing::T("reset_reaction"), P(160.f, 32.f)))
        {
            if (RemoveCustomReaction(&g_reactionStatus))
            {
                g_reactionActive = false;
            }
        }

        StatusLine(g_reactionStatus);
        EndCard();

        // -----------------------------------------------------------------
        // 2. Unlock File & Media Limits
        // -----------------------------------------------------------------
        BeginCard(Drawing::T("unlimited_file_title"), Drawing::T("unlimited_file_card_desc"),
            Drawing::feat_unlimited_files ? "Active" : "Default", Drawing::feat_unlimited_files);

        static std::string g_mediaLimitStatus;
        bool limitChanged = SettingRow(Drawing::T("unlimited_file_label"), Drawing::T("unlimited_file_desc"), &Drawing::feat_unlimited_files, true);
        if (limitChanged)
        {
            ApplyMediaLimitsBypass(Drawing::feat_unlimited_files, &g_mediaLimitStatus);
        }

        StatusLine(g_mediaLimitStatus);
        EndCard();

        // -----------------------------------------------------------------
        // 3. Live Configuration Flags
        // -----------------------------------------------------------------
        BeginCard(Drawing::T("misc_title"), Drawing::T("misc_desc"));

        if (PrimaryButton(Drawing::T("fetch_all"), P(200.f, 34.f)))
        {
            g_miscStatus = "Fetching live config from Zalo...";
            g_miscFlags.clear();
            g_miscFetched = FetchMiscConfig(g_miscFlags, g_miscStatus);
            g_miscVisible = 80;
            g_miscSearch[0] = '\0';
        }
        ImGui::SameLine(0.f, 14.f);

        if (g_miscFetched) {
            ImGui::TextColored(Drawing::colAccent, Drawing::T("misc_count"),
                static_cast<int>(g_miscFlags.size()));
        }
        else {
            ImGui::TextDisabled("%s", Drawing::T("misc_fetch_hint"));
        }

        StatusLine(g_miscStatus);
        EndCard();

        if (!g_miscFetched) return;

        BeginCard(Drawing::T("misc_list_title"), Drawing::T("misc_list_desc"));

        ImGui::SetNextItemWidth(g_innerW);
        if (ImGui::InputTextWithHint("##misc_search",
            Drawing::T("search_hint"), g_miscSearch, sizeof(g_miscSearch)))
        {
            g_miscVisible = 80;
        }

        std::string needle = g_miscSearch;
        std::transform(needle.begin(), needle.end(), needle.begin(),
            [](unsigned char c) { return static_cast<char>(tolower(c)); });

        std::vector<int> matches;
        matches.reserve(g_miscFlags.size());

        for (int i = 0; i < static_cast<int>(g_miscFlags.size()); ++i)
        {
            if (needle.empty()) { matches.push_back(i); continue; }

            std::string key = g_miscFlags[i].key;
            std::transform(key.begin(), key.end(), key.begin(),
                [](unsigned char c) { return static_cast<char>(tolower(c)); });

            if (key.find(needle) != std::string::npos) matches.push_back(i);
        }

        const int shown = std::min<int>(g_miscVisible, static_cast<int>(matches.size()));
        ImGui::TextDisabled(Drawing::T("misc_showing"), shown,
            static_cast<int>(matches.size()));

        ImGui::BeginChild("##misc_list", P(g_innerW, 260.f), true);

        if (ImGui::BeginTable("##flags_table", 2, ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH))
        {
            ImGui::TableSetupColumn("Key", ImGuiTableColumnFlags_WidthStretch);
            ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthFixed, 250.f);

            for (int n = 0; n < shown; ++n)
            {
                MiscFlag& flag = g_miscFlags[matches[n]];
                ImGui::PushID(matches[n]);

                ImGui::TableNextRow(0, 28.f);

                ImGui::TableSetColumnIndex(0);
                ImGui::AlignTextToFramePadding();
                ImGui::TextUnformatted(flag.key.c_str());

                ImGui::TableSetColumnIndex(1);
                if (flag.type == "bool")
                {
                    ToggleSwitch("##value", &flag.b);
                    flag.dirty = (flag.b != flag.appliedB);
                    ImGui::SameLine();
                    ImGui::TextDisabled("(%s)", flag.b ? "true" : "false");
                    ImGui::SameLine();
                    if (SecondaryButton(Drawing::T("apply"), P(64.f, 22.f)))
                    {
                        std::string status;
                        if (SetMiscFlag(flag, flag.b ? "true" : "false", status)) {
                            flag.appliedB = flag.b;
                            flag.appliedText = flag.b ? "true" : "false";
                            flag.text = flag.appliedText;
                            flag.dirty = false;
                        }
                        g_miscStatus = status;
                    }
                }
                else if (flag.type == "number")
                {
                    ImGui::SetNextItemWidth(90.f);
                    ImGui::InputDouble("##value", &flag.num, 0.0, 0.0, "%.6g");
                    flag.dirty = (flag.num != flag.appliedNum);
                    ImGui::SameLine();
                    if (SecondaryButton(Drawing::T("apply"), P(64.f, 22.f)))
                    {
                        std::string status;
                        char buf[64];
                        snprintf(buf, sizeof(buf), "%.10g", flag.num);
                        if (SetMiscFlag(flag, buf, status)) {
                            flag.appliedNum = flag.num;
                            flag.appliedText = buf;
                            flag.text = flag.appliedText;
                            flag.dirty = false;
                        }
                        g_miscStatus = status;
                    }
                }
                else
                {
                    ImGui::SetNextItemWidth(150.f);
                    char buf[256];
                    strncpy_s(buf, flag.text.c_str(), _TRUNCATE);
                    if (ImGui::InputText("##value", buf, sizeof(buf))) {
                        flag.text = buf;
                        flag.dirty = (flag.text != flag.appliedText);
                    }
                    ImGui::SameLine();
                    if (SecondaryButton(Drawing::T("apply"), P(64.f, 22.f)))
                    {
                        std::string status;
                        if (SetMiscFlag(flag, flag.text, status)) {
                            flag.appliedText = flag.text;
                            flag.dirty = false;
                        }
                        g_miscStatus = status;
                    }
                }

                ImGui::PopID();
            }

            ImGui::EndTable();
        }

        if (shown < static_cast<int>(matches.size()))
        {
            if (SecondaryButton(Drawing::T("load_more"), P(160.f, 28.f)))
                g_miscVisible += 80;
        }

        ImGui::EndChild();
        EndCard();
    }
} // namespace Tabs
