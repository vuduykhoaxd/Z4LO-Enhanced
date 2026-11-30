#include "PrivacyTab.h"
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
    std::string g_privacyStatus;
    std::string g_advPrivacyStatus;

    bool ApplyPrivacy()
    {
        return ApplyBlurState(
            Drawing::blur_msg,
            Drawing::blur_image,
            Drawing::blur_sticker,
            Drawing::blur_ai_sticker,
            Drawing::blur_url,
            Drawing::blur_embed,
            Drawing::blur_conversation_list,
            &g_privacyStatus
        );
    }

    bool ApplyStealth()
    {
        return ApplyAdvancedPrivacy(
            Drawing::feat_anti_recall,
            Drawing::feat_ghost_read,
            Drawing::feat_disable_typing,
            Drawing::feat_bypass_protection,
            &g_advPrivacyStatus
        );
    }
}

namespace Tabs {
    void RenderPrivacyTab()
    {
        // -----------------------------------------------------------------
        // 1. Advanced Privacy & Stealth Card
        // -----------------------------------------------------------------
        auto applyAdv = []() { ApplyStealth(); };

        const bool advActive = Drawing::feat_anti_recall || Drawing::feat_ghost_read ||
                               Drawing::feat_disable_typing || Drawing::feat_bypass_protection;

        BeginCard(Drawing::T("adv_privacy_title"), Drawing::T("adv_privacy_desc"), advActive ? "Active" : "Disabled", advActive);

        if (PrimaryButton(Drawing::T("enable_all"), P(150.f, 32.f)))
        {
            Drawing::feat_anti_recall = true;
            Drawing::feat_ghost_read = true;
            Drawing::feat_disable_typing = true;
            Drawing::feat_bypass_protection = true;
            applyAdv();
        }
        ImGui::SameLine(0.f, 10.f);
        if (SecondaryButton(Drawing::T("disable_all"), P(150.f, 32.f)))
        {
            Drawing::feat_anti_recall = false;
            Drawing::feat_ghost_read = false;
            Drawing::feat_disable_typing = false;
            Drawing::feat_bypass_protection = false;
            applyAdv();
        }

        ImGui::Spacing();
        ImGui::Spacing();

        bool advChanged = false;
        advChanged |= SettingRow(Drawing::T("anti_recall_label"), Drawing::T("anti_recall_desc"), &Drawing::feat_anti_recall, false);
        advChanged |= SettingRow(Drawing::T("ghost_read_label"), Drawing::T("ghost_read_desc"), &Drawing::feat_ghost_read, false);
        advChanged |= SettingRow(Drawing::T("typing_block_label"), Drawing::T("typing_block_desc"), &Drawing::feat_disable_typing, false);
        advChanged |= SettingRow(Drawing::T("bypass_protect_label"), Drawing::T("bypass_protect_desc"), &Drawing::feat_bypass_protection, true);

        if (advChanged) applyAdv();

        StatusLine(g_advPrivacyStatus);
        EndCard();

        ImGui::Spacing();
        ImGui::Spacing();

        // -----------------------------------------------------------------
        // 2. Blur Controls Card
        // -----------------------------------------------------------------
        auto apply = []() { ApplyPrivacy(); };

        const bool anyActive = Drawing::blur_msg || Drawing::blur_image || Drawing::blur_sticker ||
                               Drawing::blur_ai_sticker || Drawing::blur_url || Drawing::blur_embed ||
                               Drawing::blur_conversation_list;

        BeginCard(Drawing::T("privacy_title"), Drawing::T("privacy_desc"), anyActive ? "Active" : "Disabled", anyActive);

        if (PrimaryButton(Drawing::T("enable_all"), P(150.f, 32.f)))
        {
            Drawing::blur_msg = Drawing::blur_image = Drawing::blur_sticker = true;
            Drawing::blur_ai_sticker = Drawing::blur_url = Drawing::blur_embed = true;
            Drawing::blur_conversation_list = true;
            apply();
        }
        ImGui::SameLine(0.f, 10.f);
        if (SecondaryButton(Drawing::T("disable_all"), P(150.f, 32.f)))
        {
            Drawing::blur_msg = Drawing::blur_image = Drawing::blur_sticker = false;
            Drawing::blur_ai_sticker = Drawing::blur_url = Drawing::blur_embed = false;
            Drawing::blur_conversation_list = false;
            apply();
        }

        ImGui::Spacing();
        ImGui::Spacing();

        bool changed = false;
        changed |= SettingRow(Drawing::T("blur_label"), Drawing::T("blur_label_desc"), &Drawing::blur_msg, false);
        changed |= SettingRow(Drawing::T("blur_image_label"), Drawing::T("blur_image_desc"), &Drawing::blur_image, false);
        changed |= SettingRow(Drawing::T("blur_sticker_label"), Drawing::T("blur_sticker_desc"), &Drawing::blur_sticker, false);
        changed |= SettingRow(Drawing::T("blur_ai_label"), Drawing::T("blur_ai_desc"), &Drawing::blur_ai_sticker, false);
        changed |= SettingRow(Drawing::T("blur_url_label"), Drawing::T("blur_url_desc"), &Drawing::blur_url, false);
        changed |= SettingRow(Drawing::T("blur_embed_label"), Drawing::T("blur_embed_desc"), &Drawing::blur_embed, false);
        changed |= SettingRow(Drawing::T("blur_conversation_list_label"), Drawing::T("blur_conversation_list_desc"), &Drawing::blur_conversation_list, true);

        if (changed) apply();

        StatusLine(g_privacyStatus);
        EndCard();
    }
} // namespace Tabs
