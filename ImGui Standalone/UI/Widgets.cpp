#include "Widgets.h"
#include <algorithm>
#include <cmath>

namespace Widgets {

    ImVec4 Mix(const ImVec4& a, const ImVec4& b, float t)
    {
        return ImVec4(a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t,
            a.z + (b.z - a.z) * t, a.w + (b.w - a.w) * t);
    }
    ImVec4 Alpha(ImVec4 c, float a) { c.w = a; return c; }

    void Txt(ImDrawList* dl, ImVec2 p, ImU32 col, const char* t, float scale)
    {
        dl->AddText(ImGui::GetFont(), ImGui::GetFontSize() * scale, p, col, t);
    }
    float TxtW(const char* t, float scale) { return ImGui::CalcTextSize(t).x * scale; }
    float TxtH(float scale) { return ImGui::GetFontSize() * scale; }

    float Anim(ImGuiID id, float target, float speed)
    {
        ImGuiStorage* st = ImGui::GetStateStorage();
        float v = st->GetFloat(id, target);
        v += (target - v) * std::min(1.f, ImGui::GetIO().DeltaTime * speed);
        st->SetFloat(id, v);
        return v;
    }

    const PresetDef kPresets[4] = {
        { ImVec4(0.06f, 0.07f, 0.09f, 1.f), ImVec4(0.00f, 0.44f, 1.00f, 1.f), ImVec4(0.95f, 0.96f, 0.98f, 1.f), 1.00f }, // Midnight Onyx
        { ImVec4(0.96f, 0.97f, 0.99f, 1.f), ImVec4(0.02f, 0.46f, 0.88f, 1.f), ImVec4(0.08f, 0.10f, 0.16f, 1.f), 1.00f }, // Pure Frost
        { ImVec4(0.05f, 0.04f, 0.09f, 1.f), ImVec4(0.95f, 0.22f, 0.62f, 1.f), ImVec4(0.92f, 0.96f, 1.00f, 1.f), 1.00f }, // Cyber Neon
        { ImVec4(0.07f, 0.10f, 0.17f, 1.f), ImVec4(0.06f, 0.72f, 0.84f, 1.f), ImVec4(0.95f, 0.98f, 1.00f, 1.f), 0.90f }, // Aurora Glass
    };
    ImVec4 g_cBg = kPresets[0].bg;
    ImVec4 g_cAccent = kPresets[0].accent;
    ImVec4 g_cText = kPresets[0].text;

    ImDrawListSplitter g_split;
    ImVec2 g_cardPos;
    float  g_cardW = 0.f;
    float  g_innerW = 0.f;

    void DrawIcon(ImDrawList* dl, int type, ImVec2 c, float r, ImU32 col)
    {
        const float th = 1.6f;
        if (type == 0) // Shield with central security key
        {
            ImVec2 pts[5] = {
                P(c.x, c.y - r * 1.05f),
                P(c.x + r * 0.85f, c.y - r * 0.65f),
                P(c.x + r * 0.75f, c.y + r * 0.35f),
                P(c.x, c.y + r * 1.05f),
                P(c.x - r * 0.75f, c.y + r * 0.35f)
            };
            ImVec2 pts6[6] = { pts[0], pts[1], pts[2], pts[3], pts[4], P(c.x - r * 0.85f, c.y - r * 0.65f) };
            dl->AddPolyline(pts6, 6, col, ImDrawFlags_Closed, th);
            dl->AddCircleFilled(P(c.x, c.y - r * 0.15f), r * 0.22f, col);
            dl->AddLine(P(c.x, c.y - r * 0.15f), P(c.x, c.y + r * 0.45f), col, th);
        }
        else if (type == 1) // Artist Palette with thumb hole and color dots
        {
            dl->AddCircle(c, r * 0.95f, col, 16, th);
            dl->AddCircleFilled(P(c.x + r * 0.35f, c.y + r * 0.32f), r * 0.20f, col); // thumb hole
            dl->AddCircleFilled(P(c.x - r * 0.42f, c.y - r * 0.25f), r * 0.18f, col); // dot 1
            dl->AddCircleFilled(P(c.x, c.y - r * 0.52f), r * 0.18f, col);             // dot 2
            dl->AddCircleFilled(P(c.x + r * 0.42f, c.y - r * 0.25f), r * 0.18f, col); // dot 3
        }
        else if (type == 2) // Sticker with folded corner & smiley
        {
            const float s = r * 0.90f;
            const float fold = s * 0.55f;
            ImVec2 pts[6] = {
                P(c.x - s, c.y - s),
                P(c.x + s, c.y - s),
                P(c.x + s, c.y + s - fold),
                P(c.x + s - fold, c.y + s),
                P(c.x - s, c.y + s),
                P(c.x - s, c.y - s)
            };
            dl->AddPolyline(pts, 5, col, ImDrawFlags_Closed, th);
            // folded flap
            dl->AddLine(P(c.x + s - fold, c.y + s), P(c.x + s - fold, c.y + s - fold), col, th);
            dl->AddLine(P(c.x + s - fold, c.y + s - fold), P(c.x + s, c.y + s - fold), col, th);
            // smiley eyes
            dl->AddCircleFilled(P(c.x - s * 0.35f, c.y - s * 0.15f), 1.4f, col);
            dl->AddCircleFilled(P(c.x + s * 0.20f, c.y - s * 0.15f), 1.4f, col);
            // smile curve
            ImVec2 smile[3] = {
                P(c.x - s * 0.35f, c.y + s * 0.22f),
                P(c.x - s * 0.05f, c.y + s * 0.45f),
                P(c.x + s * 0.20f, c.y + s * 0.22f)
            };
            dl->AddPolyline(smile, 3, col, 0, 1.3f);
        }
        else if (type == 3) // Misc Sliders / Equalizer
        {
            const float xs[3] = { -0.55f, 0.f, 0.55f };
            const float ks[3] = { 0.25f, -0.35f, 0.15f };
            for (int i = 0; i < 3; ++i)
            {
                dl->AddLine(P(c.x + xs[i] * r, c.y - r * 0.85f), P(c.x + xs[i] * r, c.y + r * 0.85f), col, th);
                dl->AddCircleFilled(P(c.x + xs[i] * r, c.y + ks[i] * r), r * 0.26f, col);
            }
        }
        else // Debug: Terminal Console >_
        {
            const float s = r * 0.95f;
            dl->AddRect(P(c.x - s, c.y - s * 0.8f), P(c.x + s, c.y + s * 0.8f), col, 2.5f, 0, th);
            // chevron >
            ImVec2 chev[3] = {
                P(c.x - s * 0.55f, c.y - s * 0.35f),
                P(c.x - s * 0.15f, c.y),
                P(c.x - s * 0.55f, c.y + s * 0.35f)
            };
            dl->AddPolyline(chev, 3, col, 0, 1.4f);
            // cursor _
            dl->AddLine(P(c.x + s * 0.05f, c.y + s * 0.35f), P(c.x + s * 0.55f, c.y + s * 0.35f), col, 1.5f);
        }
    }

    void DrawLogo(ImDrawList* dl, ImVec2 p, float size)
    {
        const float round = size * 0.28f;
        const ImVec2 p2 = P(p.x + size, p.y + size);

        // Soft drop shadow
        dl->AddRectFilled(P(p.x, p.y + 2.f), P(p2.x, p2.y + 3.f), IM_COL32(0, 0, 0, 45), round);

        // Gradient background
        const ImU32 topCol = U32(Mix(Drawing::colAccent, ImVec4(1.f, 1.f, 1.f, 1.f), 0.15f));
        const ImU32 botCol = U32(Mix(Drawing::colAccent, ImVec4(0.f, 0.f, 0.f, 1.f), 0.15f));
        dl->AddRectFilledMultiColor(p, p2, topCol, topCol, botCol, botCol);

        // Specular inner border
        dl->AddRect(p, p2, IM_COL32(255, 255, 255, 75), round, 0, 1.0f);

        // Crisp vector Z
        const float cx = p.x + size * 0.5f;
        const float cy = p.y + size * 0.5f;
        const float h = size * 0.44f;
        const float w = size * 0.38f;
        const float th = std::max(2.4f, size * 0.11f);

        ImVec2 zPts[4] = {
            P(cx - w * 0.5f, cy - h * 0.5f),
            P(cx + w * 0.5f, cy - h * 0.5f),
            P(cx - w * 0.5f, cy + h * 0.5f),
            P(cx + w * 0.5f, cy + h * 0.5f)
        };

        // Shadow of Z
        for (int i = 0; i < 4; ++i) zPts[i].y += 1.2f;
        dl->AddPolyline(zPts, 4, IM_COL32(0, 0, 0, 70), 0, th);
        for (int i = 0; i < 4; ++i) zPts[i].y -= 1.2f;

        // White Z
        dl->AddPolyline(zPts, 4, IM_COL32(255, 255, 255, 255), 0, th);
        dl->AddCircleFilled(zPts[0], th * 0.5f, IM_COL32(255, 255, 255, 255));
        dl->AddCircleFilled(zPts[3], th * 0.5f, IM_COL32(255, 255, 255, 255));
    }

    void DrawPulseDot(ImDrawList* dl, ImVec2 center, float radius, ImU32 color)
    {
        const float t = static_cast<float>(ImGui::GetTime());
        const float wave = fmodf(t * 1.4f, 1.0f);
        const float ringR = radius + wave * radius * 1.8f;
        const int alpha = static_cast<int>((1.0f - wave) * 160.0f);
        const ImU32 ringCol = (color & 0x00FFFFFF) | (static_cast<ImU32>(alpha) << 24);

        dl->AddCircleFilled(center, ringR, ringCol);
        dl->AddCircleFilled(center, radius, color);
        dl->AddCircle(center, radius, IM_COL32(255, 255, 255, 120), 0, 1.0f);
    }

    bool PrimaryButton(const char* label, ImVec2 size)
    {
        ImGui::PushID(label);
        const ImVec2 p = ImGui::GetCursorScreenPos();
        bool clicked = ImGui::InvisibleButton("##btn", size);
        const bool hov = ImGui::IsItemHovered();
        const bool act = ImGui::IsItemActive();
        const ImGuiID id = ImGui::GetID("##hov_btn");
        ImGui::PopID();

        if (hov) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
        const float t = Anim(id, hov ? 1.f : 0.f, 14.f);

        ImDrawList* dl = ImGui::GetWindowDrawList();
        const float r = Drawing::fFrameRounding;
        const ImVec2 p2 = P(p.x + size.x, p.y + size.y);

        if (t > 0.01f)
        {
            dl->AddRectFilled(P(p.x - 2.f, p.y - 1.f), P(p2.x + 2.f, p2.y + 3.f),
                U32(Alpha(Drawing::colAccent, 0.28f * t)), r + 2.f);
        }

        const ImVec4 cTop = act ? Mix(Drawing::colAccent, ImVec4(0, 0, 0, 1), 0.15f)
                                : Mix(Drawing::colAccent, ImVec4(1, 1, 1, 1), 0.08f + 0.12f * t);
        const ImVec4 cBot = act ? Mix(Drawing::colAccent, ImVec4(0, 0, 0, 1), 0.25f)
                                : Mix(Drawing::colAccent, ImVec4(0, 0, 0, 1), 0.08f - 0.05f * t);

        dl->AddRectFilledMultiColor(p, p2, U32(cTop), U32(cTop), U32(cBot), U32(cBot));
        dl->AddRect(p, p2, IM_COL32(255, 255, 255, static_cast<int>(40 + 40 * t)), r, 0, 1.f);

        const float tw = TxtW(label);
        const float th = TxtH();
        Txt(dl, P(p.x + (size.x - tw) * 0.5f, p.y + (size.y - th) * 0.5f),
            IM_COL32(255, 255, 255, 255), label);

        return clicked;
    }

    bool SecondaryButton(const char* label, ImVec2 size)
    {
        ImGui::PushID(label);
        const ImVec2 p = ImGui::GetCursorScreenPos();
        bool clicked = ImGui::InvisibleButton("##secbtn", size);
        const bool hov = ImGui::IsItemHovered();
        const bool act = ImGui::IsItemActive();
        const ImGuiID id = ImGui::GetID("##hov_secbtn");
        ImGui::PopID();

        if (hov) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
        const float t = Anim(id, hov ? 1.f : 0.f, 14.f);

        ImDrawList* dl = ImGui::GetWindowDrawList();
        const float r = Drawing::fFrameRounding;
        const ImVec2 p2 = P(p.x + size.x, p.y + size.y);

        const ImVec4 bg = act ? Mix(Drawing::colFrameBg, ImVec4(1, 1, 1, 1), 0.12f)
                              : Mix(Drawing::colFrameBg, ImVec4(1, 1, 1, 1), 0.05f * t);
        const ImVec4 border = Mix(Drawing::colBorder, Drawing::colAccent, 0.6f * t);

        dl->AddRectFilled(p, p2, U32(bg), r);
        dl->AddRect(p, p2, U32(border), r, 0, 1.f);

        const float tw = TxtW(label);
        const float th = TxtH();
        const ImU32 textCol = U32(Mix(Drawing::colText, ImVec4(1, 1, 1, 1), 0.2f * t));
        Txt(dl, P(p.x + (size.x - tw) * 0.5f, p.y + (size.y - th) * 0.5f), textCol, label);

        return clicked;
    }

    bool DangerButton(const char* label, ImVec2 size)
    {
        ImGui::PushID(label);
        const ImVec2 p = ImGui::GetCursorScreenPos();
        bool clicked = ImGui::InvisibleButton("##danbtn", size);
        const bool hov = ImGui::IsItemHovered();
        const bool act = ImGui::IsItemActive();
        const ImGuiID id = ImGui::GetID("##hov_danbtn");
        ImGui::PopID();

        if (hov) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
        const float t = Anim(id, hov ? 1.f : 0.f, 14.f);

        ImDrawList* dl = ImGui::GetWindowDrawList();
        const float r = Drawing::fFrameRounding;
        const ImVec2 p2 = P(p.x + size.x, p.y + size.y);

        const ImVec4 cDanger(0.92f, 0.26f, 0.26f, 1.f);
        const ImVec4 bg = act ? Mix(cDanger, ImVec4(0, 0, 0, 1), 0.2f)
                              : Mix(Alpha(cDanger, 0.14f), cDanger, t * 0.85f);
        const ImVec4 border = Mix(Alpha(cDanger, 0.35f), cDanger, t);

        if (t > 0.01f)
        {
            dl->AddRectFilled(P(p.x - 2.f, p.y - 1.f), P(p2.x + 2.f, p2.y + 3.f),
                U32(Alpha(cDanger, 0.25f * t)), r + 2.f);
        }

        dl->AddRectFilled(p, p2, U32(bg), r);
        dl->AddRect(p, p2, U32(border), r, 0, 1.f);

        const float tw = TxtW(label);
        const float th = TxtH();
        const ImU32 textCol = (t > 0.4f) ? IM_COL32(255, 255, 255, 255) : IM_COL32(252, 165, 165, 255);
        Txt(dl, P(p.x + (size.x - tw) * 0.5f, p.y + (size.y - th) * 0.5f), textCol, label);

        return clicked;
    }

    bool NavItem(const char* id, const char* label, int icon, bool active, bool enabled)
    {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImVec2 p = ImGui::GetCursorScreenPos();
        const ImVec2 sz = P(kSidebarW - 24.f, 40.f);

        ImGui::PushID(id);
        bool clicked = ImGui::InvisibleButton("##nav", sz) && enabled;
        const bool hov = ImGui::IsItemHovered() && enabled;
        const ImGuiID animId = ImGui::GetID("##active_anim");
        const ImGuiID hovId = ImGui::GetID("##hov_anim");
        ImGui::PopID();
        if (hov) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);

        const float a = enabled ? 1.f : 0.35f;
        const float t = Anim(animId, active ? 1.f : 0.f, 16.f);
        const float ht = Anim(hovId, (!active && hov) ? 1.f : 0.f, 14.f);

        const float r = 8.f;
        if (t > 0.01f)
        {
            const ImVec4 pillBg = Mix(Drawing::colSidebar, Drawing::colAccent, 0.16f * t);
            dl->AddRectFilled(p, P(p.x + sz.x, p.y + sz.y), U32(pillBg), r);
            dl->AddRect(p, P(p.x + sz.x, p.y + sz.y), U32(Alpha(Drawing::colAccent, 0.30f * t)), r);

            const float indH = 18.f * t;
            const float indY = p.y + (sz.y - indH) * 0.5f;
            dl->AddRectFilled(P(p.x + 2.f, indY), P(p.x + 5.5f, indY + indH), U32(Drawing::colAccent), 2.f);
        }
        else if (ht > 0.01f)
        {
            dl->AddRectFilled(p, P(p.x + sz.x, p.y + sz.y), U32(Alpha(Drawing::colText, 0.05f * ht)), r);
        }

        const ImVec4 fg = active ? Mix(Drawing::colAccent, ImVec4(1, 1, 1, 1), 0.35f)
                                 : (hov ? Drawing::colText : Drawing::colTextDim);
        const ImU32 col = U32(Alpha(fg, a));
        
        DrawIcon(dl, icon, P(p.x + 24.f, p.y + sz.y * 0.5f), 9.f, col);
        Txt(dl, P(p.x + 46.f, p.y + (sz.y - TxtH()) * 0.5f), col, label);

        return clicked;
    }

    void LanguageSwitch(ImVec2 p, float w)
    {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const float h = 30.f;
        const float seg = (w - 6.f) * 0.5f;
        const float t = Anim(ImGui::GetID("##lang"), static_cast<float>(Drawing::nLanguage), 14.f);

        dl->AddRectFilled(p, P(p.x + w, p.y + h), U32(Drawing::colFrameBg), 8.f);
        dl->AddRect(p, P(p.x + w, p.y + h), U32(Drawing::colBorder), 8.f);
        const float ix = p.x + 3.f + seg * t;
        dl->AddRectFilled(P(ix, p.y + 3.f), P(ix + seg, p.y + h - 3.f), U32(Drawing::colAccent), 6.f);

        const bool lightAccent = Luma(Drawing::colAccent) > 0.65f;
        const ImU32 onCol = lightAccent ? IM_COL32(15, 15, 20, 255) : IM_COL32(255, 255, 255, 255);
        const ImU32 offCol = U32(Drawing::colTextDim);

        const char* names[2] = { "EN", "VI" };
        for (int i = 0; i < 2; ++i)
        {
            ImGui::SetCursorScreenPos(P(p.x + 3.f + seg * i, p.y));
            ImGui::PushID(i);
            if (ImGui::InvisibleButton("##l", P(seg, h))) Drawing::nLanguage = i;
            if (ImGui::IsItemHovered()) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
            ImGui::PopID();
            const float sc = 0.90f;
            Txt(dl, P(p.x + 3.f + seg * i + (seg - TxtW(names[i], sc)) * 0.5f, p.y + (h - TxtH(sc)) * 0.5f),
                (Drawing::nLanguage == i) ? onCol : offCol, names[i], sc);
        }
    }

    void BeginCard(const char* title, const char* sub, const char* chip, bool chipOn)
    {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        g_cardPos = ImGui::GetCursorScreenPos();
        g_cardPos.x += kMargin;
        g_cardW = ImGui::GetContentRegionAvail().x - kMargin * 2.f;
        g_innerW = g_cardW - kCardPad * 2.f;

        g_split.Split(dl, 2);
        g_split.SetCurrentChannel(dl, 1);

        ImGui::SetCursorScreenPos(P(g_cardPos.x + kCardPad, g_cardPos.y + kCardPad));
        ImGui::BeginGroup();

        if (title && title[0] != '\0')
        {
            const float ty = ImGui::GetCursorScreenPos().y;
            Txt(dl, P(g_cardPos.x + kCardPad, ty), U32(Drawing::colText), title, 1.08f);

            if (chip && chip[0] != '\0')
            {
                const float sc = 0.82f;
                const float cw = TxtW(chip, sc) + 26.f;
                const float ch = 20.f;
                const ImVec2 cp = P(g_cardPos.x + g_cardW - kCardPad - cw, ty - 1.f);
                const ImU32 dotCol = chipOn ? IM_COL32(34, 197, 94, 255) : U32(Drawing::colTextDim);
                const ImU32 bgCol = chipOn ? IM_COL32(34, 197, 94, 30) : U32(Alpha(Drawing::colTextDim, 0.15f));

                dl->AddRectFilled(cp, P(cp.x + cw, cp.y + ch), bgCol, ch * 0.5f);
                dl->AddRect(cp, P(cp.x + cw, cp.y + ch), chipOn ? IM_COL32(34, 197, 94, 70) : U32(Alpha(Drawing::colBorder, 0.5f)), ch * 0.5f);
                dl->AddCircleFilled(P(cp.x + 10.f, cp.y + ch * 0.5f), 3.f, dotCol);
                Txt(dl, P(cp.x + 18.f, cp.y + (ch - TxtH(sc)) * 0.5f), dotCol, chip, sc);
            }

            ImGui::Dummy(P(0, TxtH(1.08f) + 2.f));

            if (sub && sub[0] != '\0')
            {
                const float sy = ImGui::GetCursorScreenPos().y;
                Txt(dl, P(g_cardPos.x + kCardPad, sy), U32(Drawing::colTextDim), sub, 0.86f);
                ImGui::Dummy(P(0, TxtH(0.86f) + 6.f));
            }

            const float sepY = ImGui::GetCursorScreenPos().y + 2.f;
            dl->AddLine(P(g_cardPos.x + kCardPad, sepY), P(g_cardPos.x + g_cardW - kCardPad, sepY), U32(Alpha(Drawing::colBorder, 0.6f)));
            ImGui::Dummy(P(0, 8.f));
        }
    }

    void EndCard()
    {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        ImGui::EndGroup();
        const float yEnd = ImGui::GetItemRectMax().y + kCardPad;

        g_split.SetCurrentChannel(dl, 0);
        const ImVec2 a = g_cardPos;
        const ImVec2 b = P(g_cardPos.x + g_cardW, yEnd);
        const float rounding = Drawing::fFrameRounding + 3.f;

        // Subtle drop shadow
        dl->AddRectFilled(P(a.x, a.y + 2.f), P(b.x, b.y + 3.f), IM_COL32(0, 0, 0, 25), rounding);

        // Card background
        dl->AddRectFilled(a, b, U32(Drawing::colCard), rounding);
        dl->AddRect(a, b, U32(Drawing::colBorder), rounding, 0, 1.0f);

        // Top edge glass specular reflection
        dl->AddLine(P(a.x + rounding, a.y + 1.f), P(b.x - rounding, a.y + 1.f), IM_COL32(255, 255, 255, 24));

        g_split.Merge(dl);

        ImGui::SetCursorScreenPos(P(g_cardPos.x - kMargin, yEnd + 8.f));
        ImGui::Dummy(P(0, 0));
    }

    bool SettingRow(const char* label, const char* desc, bool* v, bool last)
    {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const float h = 50.f;
        const ImVec2 p = ImGui::GetCursorScreenPos();
        const float w = g_innerW;

        ImGui::PushID(label);
        const bool clicked = ImGui::InvisibleButton("##row", P(w, h));
        const bool hov = ImGui::IsItemHovered();
        if (clicked) *v = !*v;
        const ImGuiID tid = ImGui::GetID("##tg");
        const ImGuiID hid = ImGui::GetID("##row_hov");
        ImGui::PopID();
        if (hov) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);

        const float ht = Anim(hid, hov ? 1.f : 0.f, 14.f);
        if (ht > 0.01f)
        {
            dl->AddRectFilled(P(p.x - 6.f, p.y), P(p.x + w + 6.f, p.y + h),
                U32(Alpha(Drawing::colText, 0.04f * ht)), 6.f);
        }

        const float t = Anim(tid, *v ? 1.f : 0.f, 16.f);
        if (t > 0.01f)
        {
            dl->AddCircleFilled(P(p.x + 3.f, p.y + 16.f), 2.5f * t, U32(Alpha(Drawing::colAccent, t)));
        }

        const float textOffset = 14.f;
        Txt(dl, P(p.x + textOffset, p.y + 7.f), U32(Drawing::colText), label);
        Txt(dl, P(p.x + textOffset, p.y + 7.f + TxtH() + 3.f), U32(Drawing::colTextDim), desc, 0.84f);

        // Switch
        const float tw = 44.f, th = 22.f;
        const ImVec2 tp = P(p.x + w - tw, p.y + (h - th) * 0.5f);

        const ImVec4 offTrack = Mix(Drawing::colFrameBg, Drawing::colText, 0.12f);
        const ImVec4 onTrack = Drawing::colAccent;
        const ImVec4 curTrack = Mix(offTrack, onTrack, t);

        dl->AddRectFilled(tp, P(tp.x + tw, tp.y + th), U32(curTrack), th * 0.5f);
        dl->AddRect(tp, P(tp.x + tw, tp.y + th), U32(Mix(Alpha(Drawing::colBorder, 0.8f), Drawing::colAccent, t)), th * 0.5f);

        const float kx = tp.x + th * 0.5f + (tw - th) * t;
        const float ky = tp.y + th * 0.5f;
        dl->AddCircleFilled(P(kx + 0.5f, ky + 1.2f), th * 0.5f - 3.f, IM_COL32(0, 0, 0, 50));
        dl->AddCircleFilled(P(kx, ky), th * 0.5f - 3.f, IM_COL32(255, 255, 255, 255));

        if (!last)
        {
            const float ly = p.y + h + ImGui::GetStyle().ItemSpacing.y * 0.5f - 1.f;
            dl->AddLine(P(p.x, ly), P(p.x + w, ly), U32(Alpha(Drawing::colBorder, 0.5f)));
        }
        return clicked;
    }

    bool ColorRow(const char* label, ImVec4* c)
    {
        const float h = 38.f;
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImVec2 p = ImGui::GetCursorScreenPos();
        Txt(dl, P(p.x, p.y + (h - TxtH()) * 0.5f), U32(Drawing::colText), label);

        ImGui::PushID(label);
        ImGui::SetCursorScreenPos(P(p.x + g_innerW - 36.f, p.y + (h - ImGui::GetFrameHeight()) * 0.5f));
        const bool ch = ImGui::ColorEdit3("##c", &c->x,
            ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel);
        ImGui::PopID();

        ImGui::SetCursorScreenPos(p);
        ImGui::Dummy(P(g_innerW, h));
        return ch;
    }

    bool SliderRow(const char* label, float* v, float lo, float hi, const char* fmt)
    {
        const float h = 38.f;
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImVec2 p = ImGui::GetCursorScreenPos();
        Txt(dl, P(p.x, p.y + (h - TxtH()) * 0.5f), U32(Drawing::colText), label);

        ImGui::PushID(label);
        ImGui::SetCursorScreenPos(P(p.x + g_innerW - 200.f, p.y + (h - ImGui::GetFrameHeight()) * 0.5f));
        ImGui::SetNextItemWidth(200.f);
        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, Drawing::fFrameRounding);
        const bool ch = ImGui::SliderFloat("##s", v, lo, hi, fmt);
        ImGui::PopStyleVar();
        ImGui::PopID();

        ImGui::SetCursorScreenPos(p);
        ImGui::Dummy(P(g_innerW, h));
        return ch;
    }

    void StatusLine(const std::string& text)
    {
        if (text.empty()) return;
        ImGui::Spacing();
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImVec2 p = ImGui::GetCursorScreenPos();
        const float w = g_innerW;
        const float h = 30.f;

        dl->AddRectFilled(p, P(p.x + w, p.y + h), U32(Alpha(Drawing::colFrameBg, 0.8f)), 6.f);
        dl->AddRect(p, P(p.x + w, p.y + h), U32(Alpha(Drawing::colBorder, 0.6f)), 6.f);
        dl->AddCircleFilled(P(p.x + 12.f, p.y + h * 0.5f), 3.f, U32(Drawing::colAccent));

        Txt(dl, P(p.x + 22.f, p.y + (h - TxtH(0.85f)) * 0.5f), U32(Drawing::colText), text.c_str(), 0.85f);
        ImGui::Dummy(P(w, h));
    }

    bool ToggleSwitch(const char* id, bool* v)
    {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const float tw = 42.f, th = 22.f;
        const ImVec2 p = ImGui::GetCursorScreenPos();

        ImGui::PushID(id);
        const bool clicked = ImGui::InvisibleButton("##tg", P(tw, th));
        const bool hov = ImGui::IsItemHovered();
        const ImGuiID tid = ImGui::GetID("##anim");
        ImGui::PopID();

        if (clicked) *v = !*v;
        if (hov) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);

        const float t = Anim(tid, *v ? 1.f : 0.f, 16.f);
        const ImVec4 off = Mix(Drawing::colFrameBg, Drawing::colText, 0.14f);
        dl->AddRectFilled(p, P(p.x + tw, p.y + th),
            U32(Mix(off, Drawing::colAccent, t)), th * 0.5f);
        dl->AddRect(p, P(p.x + tw, p.y + th),
            U32(Mix(Alpha(Drawing::colBorder, 0.7f), Drawing::colAccent, t)), th * 0.5f);

        const float kx = p.x + th * 0.5f + (tw - th) * t;
        const float ky = p.y + th * 0.5f;
        dl->AddCircleFilled(P(kx + 0.5f, ky + 1.f),
            th * 0.5f - 3.f, IM_COL32(0, 0, 0, 45));
        dl->AddCircleFilled(P(kx, ky),
            th * 0.5f - 3.f, IM_COL32(255, 255, 255, 255));

        return clicked;
    }
}
