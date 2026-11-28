#include "ThemeTab.h"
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
    std::string g_themeStatus;
    char        g_themeUrl[512] = "";
    char        g_themePath[MAX_PATH * 2] = "";
    bool        g_themeUrlLoaded = false;
}

namespace Tabs {
    void RenderThemeTab()
    {
        ImDrawList* dl = ImGui::GetWindowDrawList();

        BeginCard(Drawing::T("preset_title"), Drawing::T("preset_desc"));
        {
            const char* keys[5] = { "p_dark", "p_light", "p_neon", "p_glass", "p_custom" };
            const float gap = 12.f;
            const float tileW = (g_innerW - gap * 4.f) / 5.f;
            const float prevH = 56.f;
            const ImVec2 origin = ImGui::GetCursorScreenPos();

            for (int i = 0; i < 5; ++i)
            {
                const ImVec2 tp = P(origin.x + (tileW + gap) * i, origin.y);
                ImGui::SetCursorScreenPos(tp);
                ImGui::PushID(i);
                if (ImGui::InvisibleButton("##preset", P(tileW, prevH + 24.f))) Drawing::ApplyPreset(i);
                const bool hov = ImGui::IsItemHovered();
                ImGui::PopID();
                if (hov) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);

                const ImVec4 bg = (i < 4) ? kPresets[i].bg : g_cBg;
                const ImVec4 ac = (i < 4) ? kPresets[i].accent : g_cAccent;
                const ImVec4 tx = (i < 4) ? kPresets[i].text : g_cText;
                const bool dark = Luma(bg) < 0.5f;
                const ImVec4 side = dark ? Mix(bg, ImVec4(0, 0, 0, 1), 0.35f) : Mix(bg, tx, 0.06f);

                const ImVec2 a = tp, b = P(tp.x + tileW, tp.y + prevH);
                
                // Card body
                dl->AddRectFilled(a, b, U32(Alpha(bg, 1.f)), 8.f);
                
                // Mini sidebar
                dl->AddRectFilled(a, P(a.x + tileW * 0.30f, b.y), U32(Alpha(side, 1.f)), 8.f, ImDrawFlags_RoundCornersLeft);
                
                // Mini window control dots
                const float dotY = a.y + 6.f;
                dl->AddCircleFilled(P(a.x + 8.f, dotY), 1.8f, IM_COL32(239, 68, 68, 200));
                dl->AddCircleFilled(P(a.x + 14.f, dotY), 1.8f, IM_COL32(234, 179, 8, 200));
                dl->AddCircleFilled(P(a.x + 20.f, dotY), 1.8f, IM_COL32(34, 197, 94, 200));

                // Mini preview content bars
                dl->AddRectFilled(P(a.x + tileW * 0.38f, a.y + 14.f), P(a.x + tileW * 0.82f, a.y + 22.f), U32(ac), 3.f);
                dl->AddRectFilled(P(a.x + tileW * 0.38f, a.y + 28.f), P(a.x + tileW * 0.88f, a.y + 33.f), U32(Alpha(tx, 0.45f)), 2.f);
                dl->AddRectFilled(P(a.x + tileW * 0.38f, a.y + 38.f), P(a.x + tileW * 0.72f, a.y + 43.f), U32(Alpha(tx, 0.25f)), 2.f);

                const bool active = (Drawing::nActiveTheme == i);
                if (active)
                {
                    dl->AddRect(P(a.x - 1.f, a.y - 1.f), P(b.x + 1.f, b.y + 1.f), U32(Drawing::colAccent), 9.f, 0, 2.0f);
                    // Glowing outer ring
                    dl->AddRect(P(a.x - 3.f, a.y - 3.f), P(b.x + 3.f, b.y + 3.f), U32(Alpha(Drawing::colAccent, 0.35f)), 11.f, 0, 1.5f);
                }
                else if (hov)
                {
                    dl->AddRect(a, b, U32(Alpha(Drawing::colText, 0.35f)), 8.f, 0, 1.5f);
                }
                else
                {
                    dl->AddRect(a, b, U32(Alpha(Drawing::colBorder, 0.8f)), 8.f);
                }

                const char* name = Drawing::T(keys[i]);
                Txt(dl, P(tp.x + (tileW - TxtW(name, 0.84f)) * 0.5f, b.y + 6.f),
                    U32(active ? Drawing::colText : Drawing::colTextDim), name, 0.84f);
            }
            ImGui::SetCursorScreenPos(origin);
            ImGui::Dummy(P(g_innerW, prevH + 24.f));
        }
        EndCard();

        BeginCard(Drawing::T("custom_title"), Drawing::T("custom_desc"));
        {
            bool changed = false;
            changed |= ColorRow(Drawing::T("c_accent"), &Drawing::colAccent);
            changed |= ColorRow(Drawing::T("c_bg"), &Drawing::colWindowBg);
            changed |= ColorRow(Drawing::T("c_text"), &Drawing::colText);

            float r = Drawing::fFrameRounding;
            if (SliderRow(Drawing::T("c_round"), &r, 0.f, 16.f, "%.0f px"))
            {
                Drawing::fFrameRounding = r;
                Drawing::fWindowRounding = r + 4.f;
                changed = true;
            }
            changed |= SliderRow(Drawing::T("c_scale"), &Drawing::fUiScale, 0.8f, 1.3f, "%.2fx");

            if (changed)
            {
                g_cBg = Drawing::colWindowBg; g_cAccent = Drawing::colAccent; g_cText = Drawing::colText;
                Drawing::nActiveTheme = 4;
                Drawing::ApplyCurrentStyle();
            }
        }
        EndCard();

        BeginCard(Drawing::T("zalo_theme_title"), Drawing::T("zalo_theme_desc"));

        if (PrimaryButton(Drawing::T("apply_liquid_glass"), P(210.f, 34.f)))
        {
            ApplyLiquidGlassTheme(&g_themeStatus);
        }
        ImGui::SameLine(0.f, 10.f);
        if (DangerButton(Drawing::T("remove_zalo_theme"), P(170.f, 34.f)))
        {
            RemoveZaloTheme(&g_themeStatus);
        }

        if (!g_themeUrlLoaded)
        {
            const std::string saved = ReadSavedThemeUrl();
            if (!saved.empty()) {
                strncpy_s(g_themeUrl, saved.c_str(), _TRUNCATE);
            }
            g_themeUrlLoaded = true;
        }

        ImGui::Spacing();
        ImGui::Spacing();
        ImGui::TextUnformatted(Drawing::T("theme_url_label"));
        ImGui::SetNextItemWidth(g_innerW - 146.f);
        ImGui::InputText("##theme_url", g_themeUrl, sizeof(g_themeUrl));
        ImGui::SameLine(0.f, 8.f);
        if (SecondaryButton(Drawing::T("fetch_apply"), P(138.f, 28.f)))
        {
            FetchAndApplyStyleCss(g_themeUrl, &g_themeStatus);
        }

        ImGui::Spacing();
        ImGui::TextUnformatted(Drawing::T("theme_file_label"));
        ImGui::SetNextItemWidth(g_innerW - 276.f);
        ImGui::InputText("##theme_path", g_themePath, sizeof(g_themePath));
        ImGui::SameLine(0.f, 8.f);
        if (SecondaryButton(Drawing::T("browse"), P(120.f, 28.f)))
        {
            const std::wstring picked = OpenFileDialogW(
                nullptr,
                L"Choose CSS file for Zalo theme",
                L"CSS Files (*.css)\0*.css\0All Files (*.*)\0*.*\0"
            );
            if (!picked.empty())
            {
                const std::string u8 = WideToUtf8(picked);
                strncpy_s(g_themePath, u8.c_str(), _TRUNCATE);
            }
        }
        ImGui::SameLine(0.f, 8.f);
        if (SecondaryButton(Drawing::T("apply_local_css"), P(138.f, 28.f)))
        {
            ApplyStyleFile(Utf8ToWide(g_themePath), &g_themeStatus);
        }

        StatusLine(g_themeStatus);
        EndCard();
    }
} // namespace Tabs
