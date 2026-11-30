#define WIN32_LEAN_AND_MEAN
#define NOMINMAX

#include "Drawing.h"
#include <cmath>
#include <cstring>
#include <cstdio>
#include <string>
#include <vector>
#include <algorithm>

LPCSTR Drawing::lpWindowName = "Zalo Enhanced";
ImVec2 Drawing::vWindowSize = { 850, 540 };
ImGuiWindowFlags Drawing::WindowFlags =
ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
ImGuiWindowFlags_NoMove |
ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse |
ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings;
bool Drawing::bDraw = true;
HWND Drawing::hwnd = nullptr;
void Drawing::AttachHwnd(HWND h) { hwnd = h; }

int Drawing::nActiveTab = 0;
int Drawing::nLanguage = 1;
int Drawing::nActiveTheme = 0;

float  Drawing::fWindowRounding = 12.f;
float  Drawing::fFrameRounding = 8.f;
float  Drawing::fWindowAlpha = 1.f;
float  Drawing::fItemSpacing = 10.f;
float  Drawing::fUiScale = 1.0f;
ImVec4 Drawing::colWindowBg = ImVec4(0.06f, 0.07f, 0.09f, 1.f);
ImVec4 Drawing::colAccent = ImVec4(0.00f, 0.44f, 1.00f, 1.f);
ImVec4 Drawing::colText = ImVec4(0.95f, 0.96f, 0.98f, 1.f);
ImVec4 Drawing::colFrameBg = ImVec4(0.11f, 0.13f, 0.18f, 1.f);
ImVec4 Drawing::colBorder = ImVec4(0.18f, 0.20f, 0.26f, 0.7f);
ImVec4 Drawing::colSidebar = ImVec4(0.045f, 0.052f, 0.070f, 1.f);
ImVec4 Drawing::colCard = ImVec4(0.095f, 0.110f, 0.145f, 1.f);
ImVec4 Drawing::colTextDim = ImVec4(0.55f, 0.58f, 0.66f, 1.f);

bool Drawing::auth = false;

bool Drawing::blur_msg = false;
bool Drawing::blur_image = false;
bool Drawing::blur_sticker = false;
bool Drawing::blur_ai_sticker = false;
bool Drawing::blur_url = false;
bool Drawing::blur_embed = false;
bool Drawing::blur_conversation_list = false;
bool Drawing::blur_notify = false;

bool Drawing::feat_anti_recall = false;
bool Drawing::feat_ghost_read = false;
bool Drawing::feat_disable_typing = false;
bool Drawing::feat_bypass_protection = false;
bool Drawing::feat_unlimited_files = false;

bool Drawing::feat_auto_update = true;
bool Drawing::feat_startup = false;
bool Drawing::feat_low_cpu = true;

#include "Widgets.h"
#include "Tabs/PrivacyTab.h"
#include "Tabs/ThemeTab.h"
#include "Tabs/StickerTab.h"
#include "Tabs/MiscTab.h"
#include "Tabs/DebugTab.h"
using namespace Widgets;
using namespace Tabs;

namespace {
    void RenderWelcome()
    {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImVec2 p = ImGui::GetCursorScreenPos();
        const float w = ImGui::GetContentRegionAvail().x;
        const float cx = p.x + w * 0.5f;
        const float top = p.y + 40.f;

        // Ambient radial glow behind the logo
        const float glowR = 80.f;
        for (int i = 0; i < 4; ++i)
        {
            const float gr = glowR - i * 16.f;
            dl->AddCircleFilled(P(cx, top + 32.f), gr, U32(Alpha(Drawing::colAccent, 0.035f * (4 - i))));
        }

        DrawLogo(dl, P(cx - 36.f, top), 72.f);

        const char* title = Drawing::T("welcome_title");
        Txt(dl, P(cx - TxtW(title, 1.5f) * 0.5f, top + 92.f), U32(Drawing::colText), title, 1.5f);

        const char* desc = Drawing::T("welcome_sub");
        Txt(dl, P(cx - TxtW(desc, 0.95f) * 0.5f, top + 128.f), U32(Drawing::colTextDim), desc, 0.95f);

        // Feature chips
        const char* chips[3] = {
            (Drawing::nLanguage == 1) ? "Bao mat" : "Privacy Blur",
            (Drawing::nLanguage == 1) ? "Giao dien" : "Glass Themes",
            (Drawing::nLanguage == 1) ? "Sticker WebP" : "Custom Stickers"
        };
        const float chipY = top + 162.f;
        const float chipGap = 12.f;
        float totalChipW = 0.f;
        float cws[3];
        for (int i = 0; i < 3; ++i) {
            cws[i] = TxtW(chips[i], 0.85f) + 24.f;
            totalChipW += cws[i];
        }
        totalChipW += chipGap * 2.f;

        float curX = cx - totalChipW * 0.5f;
        for (int i = 0; i < 3; ++i)
        {
            const ImVec2 cp = P(curX, chipY);
            dl->AddRectFilled(cp, P(cp.x + cws[i], cp.y + 26.f), U32(Alpha(Drawing::colFrameBg, 0.9f)), 13.f);
            dl->AddRect(cp, P(cp.x + cws[i], cp.y + 26.f), U32(Alpha(Drawing::colBorder, 0.7f)), 13.f);
            Txt(dl, P(cp.x + 12.f, cp.y + (26.f - TxtH(0.85f)) * 0.5f), U32(Drawing::colTextDim), chips[i], 0.85f);
            curX += cws[i] + chipGap;
        }

        // CTA Button
        ImGui::SetCursorScreenPos(P(cx - 120.f, top + 215.f));
        if (PrimaryButton(Drawing::T("open_btn"), P(240.f, 44.f))) {
            Drawing::auth = true;
        }

        const char* hint = Drawing::T("open_desc");
        Txt(dl, P(cx - TxtW(hint, 0.84f) * 0.5f, top + 272.f), U32(Alpha(Drawing::colTextDim, 0.75f)), hint, 0.84f);
    }

    void DrawSidebar(const ImVec2& ws)
    {
        ImGui::SetCursorPos(P(0, 0));
        ImGui::BeginChild("##side", P(kSidebarW, ws.y), false,
            ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoBackground);
        ImGui::SetWindowFontScale(Drawing::fUiScale);

        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImVec2 o = ImGui::GetWindowPos();

        // Sidebar header drag
        ImGui::SetCursorPos(P(0, 0));
        ImGui::InvisibleButton("##side_drag", P(kSidebarW, 70.f));
        if (ImGui::IsItemActive() && ImGui::IsMouseDragging(0, 0.0f))
        {
            const ImVec2 d = ImGui::GetIO().MouseDelta;
            ImGuiViewport* vp = ImGui::GetWindowViewport();
            HWND targetHwnd = (vp && vp->PlatformHandle) ? static_cast<HWND>(vp->PlatformHandle) : Drawing::hwnd;
            if (targetHwnd && (d.x != 0.f || d.y != 0.f))
            {
                RECT r = {};
                GetWindowRect(targetHwnd, &r);
                const int nx = r.left + static_cast<int>(d.x);
                const int ny = r.top + static_cast<int>(d.y);
                SetWindowPos(targetHwnd, nullptr,
                    nx, ny, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);

                ImGui::SetWindowPos(Drawing::lpWindowName, P(static_cast<float>(nx), static_cast<float>(ny)));

                if (Drawing::hwnd && Drawing::hwnd != targetHwnd)
                {
                    SetWindowPos(Drawing::hwnd, nullptr,
                        nx, ny, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
                }
            }
        }
        if (ImGui::IsItemHovered()) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);

        // Brand header
        DrawLogo(dl, P(o.x + 18.f, o.y + 18.f), 38.f);
        Txt(dl, P(o.x + 64.f, o.y + 18.f), U32(Drawing::colText), "Zalo", 1.15f);
        Txt(dl, P(o.x + 64.f + TxtW("Zalo ", 1.15f), o.y + 18.f), U32(Drawing::colAccent), "Enhanced", 1.15f);
        Txt(dl, P(o.x + 64.f, o.y + 39.f), U32(Drawing::colTextDim), Drawing::T("app_sub"), 0.82f);

        // Divider
        dl->AddLine(P(o.x + 16.f, o.y + 70.f), P(o.x + kSidebarW - 16.f, o.y + 70.f), U32(Alpha(Drawing::colBorder, 0.5f)));

        Txt(dl, P(o.x + 20.f, o.y + 84.f), U32(Alpha(Drawing::colTextDim, 0.70f)), Drawing::T("nav_menu"), 0.74f);

        const char* ids[5] = { "nav_p", "nav_t", "nav_s", "nav_m", "nav_d" };
        const char* keys[5] = { "tab_privacy", "tab_theme", "tab_sticker", "tab_misc", "tab_debug" };
        for (int i = 0; i < 5; ++i)
        {
            ImGui::SetCursorScreenPos(P(o.x + 12.f, o.y + 106.f + i * 44.f));
            if (NavItem(ids[i], Drawing::T(keys[i]), i, Drawing::nActiveTab == i && Drawing::auth, Drawing::auth))
                Drawing::nActiveTab = i;
        }

        // Bottom section
        LanguageSwitch(P(o.x + 14.f, o.y + ws.y - 78.f), kSidebarW - 28.f);

        const ImVec2 dotCenter = P(o.x + 22.f, o.y + ws.y - 30.f);
        dl->AddCircleFilled(dotCenter, 3.f, IM_COL32(34, 197, 94, 255));
        Txt(dl, P(o.x + 32.f, o.y + ws.y - 35.f), U32(Alpha(Drawing::colTextDim, 0.7f)), "v1.0 • Release", 0.80f);

        ImGui::EndChild();
    }

    void DrawMain(const ImVec2& ws)
    {
        ImGui::SetCursorPos(P(kSidebarW, 0));
        ImGui::BeginChild("##main", P(ws.x - kSidebarW, ws.y), false,
            ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoBackground);
        ImGui::SetWindowFontScale(Drawing::fUiScale);

        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImVec2 o = ImGui::GetWindowPos();
        const float w = ImGui::GetWindowWidth();
        const float h = ImGui::GetWindowHeight();

        const char* title = Drawing::T("app_title");
        const char* sub = Drawing::T("app_sub");
        if (Drawing::auth)
        {
            static const char* tk[5] = { "privacy_title", "theme_title", "sticker_title", "misc_page_title", "debug_title" };
            static const char* sk[5] = { "privacy_desc", "theme_desc", "sticker_desc", "misc_page_desc", "debug_desc" };
            title = Drawing::T(tk[Drawing::nActiveTab]);
            sub = Drawing::T(sk[Drawing::nActiveTab]);
        }
        Txt(dl, P(o.x + kMargin, o.y + 14.f), U32(Drawing::colText), title, 1.35f);
        Txt(dl, P(o.x + kMargin, o.y + 14.f + TxtH(1.35f) + 3.f), U32(Drawing::colTextDim), sub, 0.85f);

        // Header controls (Minimize + Close)
        const float btnW = 34.f, btnH = 28.f;
        const float topBtnY = 16.f;
        const float closeBtnX = w - btnW - 14.f;
        const float minBtnX = closeBtnX - btnW - 4.f;

        // Status badge in header
        {
            const char* badgeText = Drawing::auth ? "CDP: 9222" : "Offline";
            const float bw = TxtW(badgeText, 0.82f) + 24.f;
            const float bh = 22.f;
            const ImVec2 bp = P(o.x + minBtnX - bw - 12.f, o.y + topBtnY + 3.f);
            const ImU32 dotCol = Drawing::auth ? IM_COL32(34, 197, 94, 255) : IM_COL32(156, 163, 175, 255);
            dl->AddRectFilled(bp, P(bp.x + bw, bp.y + bh), U32(Alpha(Drawing::colFrameBg, 0.8f)), bh * 0.5f);
            dl->AddRect(bp, P(bp.x + bw, bp.y + bh), U32(Alpha(Drawing::colBorder, 0.6f)), bh * 0.5f);
            DrawPulseDot(dl, P(bp.x + 9.f, bp.y + bh * 0.5f), 2.8f, dotCol);
            Txt(dl, P(bp.x + 17.f, bp.y + (bh - TxtH(0.82f)) * 0.5f), dotCol, badgeText, 0.82f);
        }

        // Minimize button
        {
            ImGui::SetCursorPos(P(minBtnX, topBtnY));
            if (ImGui::InvisibleButton("##min", P(btnW, btnH)))
            {
                ImGuiViewport* vp = ImGui::GetWindowViewport();
                HWND targetHwnd = (vp && vp->PlatformHandle) ? static_cast<HWND>(vp->PlatformHandle) : Drawing::hwnd;
                if (targetHwnd) ShowWindow(targetHwnd, SW_MINIMIZE);
            }
            const bool hov = ImGui::IsItemHovered();
            const ImVec2 a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
            if (hov) dl->AddRectFilled(a, b, U32(Alpha(Drawing::colText, 0.08f)), 6.f);
            const ImVec2 c = P((a.x + b.x) * 0.5f, (a.y + b.y) * 0.5f);
            const ImU32 mc = hov ? U32(Drawing::colText) : U32(Drawing::colTextDim);
            dl->AddLine(P(c.x - 5.f, c.y + 4.f), P(c.x + 5.f, c.y + 4.f), mc, 1.6f);
        }

        // Close button
        {
            ImGui::SetCursorPos(P(closeBtnX, topBtnY));
            if (ImGui::InvisibleButton("##close", P(btnW, btnH))) Drawing::bDraw = false;
            const bool hov = ImGui::IsItemHovered();
            const ImVec2 a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
            if (hov) dl->AddRectFilled(a, b, IM_COL32(232, 48, 48, 230), 6.f);
            const ImVec2 c = P((a.x + b.x) * 0.5f, (a.y + b.y) * 0.5f);
            const ImU32 xc = hov ? IM_COL32(255, 255, 255, 255) : U32(Drawing::colTextDim);
            dl->AddLine(P(c.x - 4.5f, c.y - 4.5f), P(c.x + 4.5f, c.y + 4.5f), xc, 1.6f);
            dl->AddLine(P(c.x + 4.5f, c.y - 4.5f), P(c.x - 4.5f, c.y + 4.5f), xc, 1.6f);
        }

        // Window drag strip
        {
            ImGui::SetCursorPos(P(0, 0));
            ImGui::InvisibleButton("##drag", P(minBtnX - 10.f, kHeaderH));
            if (ImGui::IsItemActive() && ImGui::IsMouseDragging(0, 0.0f))
            {
                const ImVec2 d = ImGui::GetIO().MouseDelta;
                ImGuiViewport* vp = ImGui::GetWindowViewport();
                HWND targetHwnd = (vp && vp->PlatformHandle) ? static_cast<HWND>(vp->PlatformHandle) : Drawing::hwnd;
                if (targetHwnd && (d.x != 0.f || d.y != 0.f))
                {
                    RECT r = {};
                    GetWindowRect(targetHwnd, &r);
                    const int nx = r.left + static_cast<int>(d.x);
                    const int ny = r.top + static_cast<int>(d.y);
                    SetWindowPos(targetHwnd, nullptr,
                        nx, ny, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);

                    ImGui::SetWindowPos(Drawing::lpWindowName, P(static_cast<float>(nx), static_cast<float>(ny)));

                    if (Drawing::hwnd && Drawing::hwnd != targetHwnd)
                    {
                        SetWindowPos(Drawing::hwnd, nullptr,
                            nx, ny, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
                    }
                }
            }
            if (ImGui::IsItemHovered()) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
        }

        dl->AddLine(P(o.x, o.y + kHeaderH), P(o.x + w, o.y + kHeaderH), U32(Alpha(Drawing::colBorder, 0.6f)));

        ImGui::SetCursorPos(P(0, kHeaderH + 1.f));
        ImGui::BeginChild("##body", P(w, h - kHeaderH - 1.f - kFooterH), false, ImGuiWindowFlags_NoBackground);
        ImGui::SetWindowFontScale(Drawing::fUiScale);
        ImGui::SetCursorPosY(14.f);

        if (!Drawing::auth) RenderWelcome();
        else
        {
            switch (Drawing::nActiveTab)
            {
            case 0: RenderPrivacyTab(); break;
            case 1: RenderThemeTab();   break;
            case 2: RenderStickerTab(); break;
            case 3: RenderMiscTab();    break;
            case 4: RenderDebugTab();   break;
            }
            ImGui::Dummy(P(0, 8));
        }
        ImGui::EndChild();

        // Footer
        const float fy = o.y + h - kFooterH;
        const float cy = fy + kFooterH * 0.5f;
        dl->AddLine(P(o.x, fy), P(o.x + w, fy), U32(Alpha(Drawing::colBorder, 0.6f)));
        DrawPulseDot(dl, P(o.x + kMargin + 4.f, cy), 3.f,
            Drawing::auth ? IM_COL32(34, 197, 94, 255) : IM_COL32(156, 163, 175, 255));
        Txt(dl, P(o.x + kMargin + 16.f, cy - TxtH(0.82f) * 0.5f), U32(Drawing::colTextDim),
            Drawing::auth ? Drawing::T("activated") : Drawing::T("locked"), 0.82f);

        const char* ver = "Standalone • DirectX 11";
        Txt(dl, P(o.x + w - kMargin - TxtW(ver, 0.80f), cy - TxtH(0.80f) * 0.5f),
            U32(Alpha(Drawing::colTextDim, 0.65f)), ver, 0.80f);

        ImGui::EndChild();
    }
}

const char* Drawing::T(const char* key)
{
    struct Entry { const char* key; const char* en; const char* vi; };
    static const Entry table[] = {
        { "app_title",     "Zalo Enhanced",       "Zalo Enhanced" },
        { "app_sub",       "Privacy & Custom",    "Bảo mật & Tuỳ biến" },
        { "nav_menu",      "NAVIGATION",          "DANH MỤC" },

        { "tab_privacy",   "Privacy",             "Riêng tư" },
        { "tab_theme",     "Appearance",          "Giao diện" },
        { "tab_sticker",   "Stickers",            "Sticker" },
        { "tab_misc",      "Misc & React",        "Tiện ích & Reaction" },
        { "tab_debug",     "Debug & CDP",         "Gỡ lỗi & CDP" },

        { "welcome_title", "Welcome to Zalo Enhanced", "Chào mừng đến với Zalo Enhanced" },
        { "welcome_sub",   "High-performance privacy controls and custom UI layer", "Bộ công cụ bảo mật, tuỳ biến giao diện và tính năng mở rộng" },
        { "open_btn",      "Activate & Start",    "Kích hoạt & Bắt đầu" },
        { "open_desc",     "Connect to Zalo with Chrome DevTools Protocol (CDP 9222)", "Kết nối an toàn tới Zalo qua cổng gỡ lỗi 9222" },
        { "activated",     "Activated",           "Đã kích hoạt" },
        { "locked",        "Not activated",       "Chưa kích hoạt" },
        { "on",            "On",                  "Bật" },
        { "off",           "Off",                 "Tắt" },

        { "adv_privacy_title", "Advanced Privacy & Stealth", "Bảo mật & Tàng hình nâng cao" },
        { "adv_privacy_desc",  "Anti-recall, ghost read, typing blocker and protection bypass", "Chống thu hồi, đọc trộm, chặn đang gõ và gỡ bỏ bảo vệ nhóm" },
        { "anti_recall_label", "Anti-Recall Messages", "Chống thu hồi tin nhắn" },
        { "anti_recall_desc",  "Prevent others from deleting/recalling messages on your screen", "Giữ nguyên tin nhắn và gắn thẻ [Đã thu hồi] khi người khác xóa" },
        { "ghost_read_label",  "Ghost Read (Hide Seen)", "Đọc trộm (Tắt đã xem)" },
        { "ghost_read_desc",   "Read incoming messages without triggering 'Seen' receipt", "Đọc tin nhắn người khác nhưng bên họ vẫn chỉ hiện trạng thái Đã nhận" },
        { "typing_block_label", "Hide Typing Indicator", "Chặn trạng thái 'Đang gõ...'" },
        { "typing_block_desc",  "Never show 'typing...' indicator while composing a message", "Không bao giờ để lộ trạng thái đang soạn tin nhắn cho đối phương" },
        { "bypass_protect_label", "Bypass Group Protection", "Gỡ bảo vệ sao chép & Tải về" },
        { "bypass_protect_desc",  "Allow copy text, context menu, and media save in protected chats", "Bật lại chuột phải, cho phép sao chép chữ và lưu ảnh/video bị khoá" },
        { "unlimited_file_title", "File & Media Limits Bypass", "Mở khoá giới hạn File & Ảnh HD" },
        { "unlimited_file_card_desc", "Bypass file extension blacklist and size limits", "Cho phép gửi file thực thi, tăng dung lượng 4GB và gửi ảnh gốc" },
        { "unlimited_file_label", "Unlock File Limits & Original HD", "Mở khoá file .exe & Ảnh gốc không nén" },
        { "unlimited_file_desc",  "Send .exe/scripts, 4GB file upload limit, and disable photo compression", "Cho phép gửi file .exe/script, tăng giới hạn 4GB và tắt nén ảnh" },

        { "privacy_title", "Privacy Controls",    "Kiểm soát riêng tư" },
        { "privacy_desc",  "Manage what is visible on screen in real time", "Quản lý hiển thị nội dung tin nhắn, hình ảnh theo thời gian thực" },
        { "blur_label",    "Blur Messages",       "Làm mờ tin nhắn" },
        { "blur_label_desc", "Blur message text in active chat window", "Làm mờ nội dung tin nhắn trong cửa sổ chat" },
        { "blur_notify_label", "Blur Notifications",  "Làm mờ thông báo" },
        { "blur_notify_desc", "Blur preview text in notifications", "Làm mờ nội dung tin nhắn trong thông báo popup" },
        { "blur_conversation_list_label", "Blur Chat List", "Làm mờ danh sách chat" },
        { "blur_conversation_list_desc",  "Blur previews in conversation list", "Làm mờ nội dung tin nhắn trong danh sách hội thoại" },
        { "blur_image_label", "Blur Images",      "Làm mờ hình ảnh" },
        { "blur_image_desc", "Blur photo content until hovered", "Làm mờ hình ảnh trong cuộc trò chuyện" },
        { "blur_sticker_label", "Blur Stickers",  "Làm mờ sticker" },
        { "blur_sticker_desc", "Blur animated stickers in chat", "Làm mờ sticker trong cuộc trò chuyện" },
        { "blur_ai_label", "Blur AI Stickers",    "Làm mờ AI Sticker" },
        { "blur_ai_desc", "Blur AI generated sticker content", "Làm mờ sticker AI trong cuộc trò chuyện" },
        { "blur_url_label", "Blur Web Links",     "Làm mờ liên kết web" },
        { "blur_url_desc", "Blur URL text and link previews", "Làm mờ liên kết web trong cuộc trò chuyện" },
        { "blur_embed_label", "Blur Embed Cards", "Làm mờ thẻ embed" },
        { "blur_embed_desc", "Blur rich media embed cards", "Làm mờ nội dung thẻ nhúng đa phương tiện" },

        { "theme_title",   "Appearance & Presets", "Giao diện & Chủ đề" },
        { "theme_desc",    "Choose a preset or build your own custom palette", "Chọn preset có sẵn hoặc tự tuỳ chỉnh màu sắc theo ý thích" },
        { "preset_title",  "Presets",             "Preset có sẵn" },
        { "preset_desc",   "Applied immediately, no restart needed", "Áp dụng ngay lập tức, không cần lưu" },
        { "p_dark",        "Midnight",            "Tối (Midnight)" },
        { "p_light",       "Frost",               "Sáng (Frost)" },
        { "p_neon",        "Cyber Neon",          "Neon Cyber" },
        { "p_glass",       "Aurora Glass",        "Kính Aurora" },
        { "p_custom",      "Custom",              "Tuỳ biến" },
        { "custom_title",  "Customize Colors",    "Tuỳ chỉnh màu sắc" },
        { "custom_desc",   "Fine-tune accent colors, background, and window shape", "Tinh chỉnh màu nhấn, màu nền và độ bo góc" },
        { "c_accent",      "Accent color",        "Màu điểm nhấn" },
        { "c_bg",          "Background",          "Màu nền chính" },
        { "c_text",        "Text color",          "Màu chữ chính" },
        { "c_round",       "Corner radius",       "Độ bo góc" },
        { "c_scale",       "UI scale",            "Tỉ lệ giao diện" },

        { "enable_all",    "Enable All",          "Bật tất cả" },
        { "disable_all",   "Disable All",         "Tắt tất cả" },

        { "zalo_theme_title", "Zalo Desktop Theme (CSS)", "Giao diện Zalo Desktop (CSS)" },
        { "zalo_theme_desc",  "Apply custom styles directly inside Zalo client", "Áp dụng CSS trực tiếp vào Zalo desktop mà không sửa file gốc" },
        { "apply_liquid_glass", "Apply Liquid Glass", "Áp dụng Liquid Glass" },
        { "remove_zalo_theme",  "Remove Theme",       "Gỡ giao diện" },
        { "theme_url_label",    "Remote CSS URL",     "Đường dẫn CSS từ xa" },
        { "fetch_apply",        "Fetch & Apply",      "Tải & Áp dụng" },
        { "theme_file_label",   "Local style.css",    "File CSS cục bộ" },
        { "browse",             "Browse...",          "Chọn file..." },
        { "apply_local_css",    "Apply Local CSS",    "Áp dụng CSS này" },

        { "sticker_title",        "Custom Stickers",   "Tạo & Quản lý Sticker" },
        { "sticker_desc",         "Convert and manage custom WebP stickers for Zalo", "Chuyển đổi hình ảnh và gửi sticker WebP vào Zalo" },
        { "sticker_create_title", "Create Custom Sticker", "Tạo sticker WebP" },
        { "sticker_create_desc",  "Convert any image into a transparent WebP sticker", "Biến ảnh có sẵn thành sticker WebP trong suốt chất lượng cao" },
        { "choose_image",         "Choose Image...",  "Chọn hình ảnh..." },
        { "no_file",              "No image selected", "Chưa chọn file ảnh nào" },
        { "cutout_mode",          "Background Removal", "Chế độ tách nền" },
        { "mode_auto",            "Auto",             "Tự động" },
        { "mode_rembg",           "AI rembg",         "AI rembg" },
        { "mode_keep",            "Keep as-is",       "Giữ nguyên" },
        { "border_px",            "Border stroke (px)", "Độ dày viền (px)" },
        { "add_shadow",           "Add drop shadow",  "Thêm bóng đổ" },
        { "max_size",             "Max size (px)",    "Kích thước tối đa (px)" },
        { "convert_now",          "Convert to Sticker", "Chuyển thành sticker" },
        { "sticker_lib_title",    "Sticker Library",  "Thư viện sticker" },
        { "sticker_lib_desc",     "Stored locally, synced by sending as WebP", "Lưu ngoài Zalo, gửi vào chat dưới dạng WebP" },
        { "sticker_count",        "Saved stickers: %d", "Sticker đã lưu: %d" },
        { "open_folder",          "Open Folder",      "Mở thư mục" },
        { "copy_last",            "Copy Latest",      "Copy sticker mới nhất" },
        { "enable_sticker",       "Enable Custom Sticker", "Bật Custom Sticker" },
        { "remove_sticker",       "Remove Custom Sticker", "Gỡ Custom Sticker" },

        { "misc_page_title",      "Misc & Custom Reaction", "Tiện ích & Reaction Zalo" },
        { "misc_page_desc",       "Customize message reactions and manage live Zalo configuration", "Tùy biến reaction tin nhắn và cấu hình cờ Zalo" },
        { "reaction_title",       "Custom Message Reaction", "Phản ứng tin nhắn tùy chỉnh (Reaction)" },
        { "reaction_desc",        "Send custom text or emojis when reacting to any message in Zalo", "Gửi chữ hoặc emoji bất kỳ khi thả reaction tin nhắn trong Zalo" },
        { "reaction_text_label",  "Reaction Text / Emoji:",   "Chữ / Emoji reaction:" },
        { "reaction_type_label",  "Type ID:",                 "Mã Type ID:" },
        { "reaction_presets",     "Presets:",                 "Gợi ý nhanh:" },
        { "apply_reaction",       "Hook Reaction",           "Áp dụng Reaction" },
        { "reset_reaction",       "Restore Default",         "Khôi phục mặc định" },

        { "misc_title",           "Live Configuration Flags", "Cấu hình Misc Zalo" },
        { "misc_desc",            "Fetch Zalo live config, search and toggle runtime flags", "Đọc live config của Zalo, tìm kiếm và bật/tắt các cờ nội bộ" },
        { "fetch_all",            "Fetch All Flags",  "Tải toàn bộ flags" },
        { "misc_fetch_hint",      "Click Fetch to load Zalo live config", "Bấm Tải để đọc live config của Zalo" },
        { "misc_count",           "%d live flags",    "Đã nạp %d cờ cấu hình" },
        { "misc_list_title",      "Live Flags",       "Danh sách cờ cấu hình" },
        { "misc_list_desc",       "Edit value / toggle, then press Apply to update Zalo", "Sửa giá trị / bật tắt, rồi bấm Áp dụng để cập nhật vào Zalo" },
        { "apply",                "Apply",            "Áp dụng" },
        { "search_hint",          "Search flags...",  "Tìm kiếm cờ..." },
        { "misc_showing",         "Showing %d / %d",  "Hiển thị %d / %d" },
        { "load_more",            "Load 80 more",     "Tải thêm 80 cờ" },

        { "debug_title",          "Process Control & CDP", "Điều khiển tiến trình & CDP" },
        { "debug_desc",           "Zalo process control and remote debugging diagnostics", "Điều khiển tiến trình Zalo và kiểm tra kết nối cổng 9222" },
        { "zalo_status",          "Zalo process: %s", "Tiến trình Zalo: %s" },
        { "running",              "running",          "đang chạy" },
        { "not_running",          "not running",      "không chạy" },
        { "force_stop",           "Force Stop Zalo",  "Dừng Zalo" },
        { "open_debug",           "Launch Zalo (9222)", "Mở Zalo (9222)" },
        { "disable_touch",        "Disable Touch Emulation", "Tắt giả lập cảm ứng" },
        { "test_cdp",             "Test CDP Connection", "Kiểm tra kết nối CDP" },

        { "feat_title",           "Feature Toggles",  "Bật / tắt tính năng" },
    };
    for (auto& e : table)
        if (strcmp(e.key, key) == 0)
            return (nLanguage == 1) ? e.vi : e.en;
    return key;
}

void Drawing::DeriveColors()
{
    const bool dark = Luma(colWindowBg) < 0.5f;
    const ImVec4 black(0, 0, 0, 1), white(1, 1, 1, 1);

    colSidebar = dark ? Mix(colWindowBg, black, 0.28f) : Mix(colWindowBg, colText, 0.04f);
    colCard = dark ? Mix(colWindowBg, colText, 0.055f) : white;
    colFrameBg = Mix(colWindowBg, colText, dark ? 0.09f : 0.08f);
    colBorder = Mix(colWindowBg, colText, dark ? 0.14f : 0.12f);
    colTextDim = Mix(colWindowBg, colText, 0.55f);

    colSidebar.w = colCard.w = fWindowAlpha;
    colFrameBg.w = colBorder.w = colTextDim.w = 1.f;
}

void Drawing::ApplyCurrentStyle()
{
    DeriveColors();
    ImGuiStyle& s = ImGui::GetStyle();
    ImVec4* c = s.Colors;

    c[ImGuiCol_WindowBg] = colWindowBg;
    c[ImGuiCol_ChildBg] = ImVec4(0, 0, 0, 0);
    c[ImGuiCol_PopupBg] = Mix(colCard, colWindowBg, 0.2f);
    c[ImGuiCol_Border] = colBorder;
    c[ImGuiCol_Text] = colText;
    c[ImGuiCol_TextDisabled] = colTextDim;

    c[ImGuiCol_Button] = colAccent;
    c[ImGuiCol_ButtonHovered] = Mix(colAccent, ImVec4(1, 1, 1, 1), 0.15f);
    c[ImGuiCol_ButtonActive] = Mix(colAccent, ImVec4(0, 0, 0, 1), 0.15f);

    c[ImGuiCol_FrameBg] = colFrameBg;
    c[ImGuiCol_FrameBgHovered] = Mix(colFrameBg, colText, 0.06f);
    c[ImGuiCol_FrameBgActive] = Mix(colFrameBg, colText, 0.10f);

    c[ImGuiCol_SliderGrab] = colAccent;
    c[ImGuiCol_SliderGrabActive] = Mix(colAccent, ImVec4(1, 1, 1, 1), 0.2f);
    c[ImGuiCol_CheckMark] = colAccent;

    c[ImGuiCol_Separator] = colBorder;
    c[ImGuiCol_ScrollbarBg] = ImVec4(0, 0, 0, 0);
    c[ImGuiCol_ScrollbarGrab] = Mix(colFrameBg, colText, 0.15f);
    c[ImGuiCol_ScrollbarGrabHovered] = Mix(colFrameBg, colText, 0.30f);
    c[ImGuiCol_ScrollbarGrabActive] = colAccent;
}

void Drawing::ApplyPreset(int idx)
{
    nActiveTheme = idx;
    if (idx >= 0 && idx < 4)
    {
        colWindowBg = kPresets[idx].bg;
        colAccent = kPresets[idx].accent;
        colText = kPresets[idx].text;
        fWindowAlpha = kPresets[idx].alpha;
    }
    else if (idx == 4)
    {
        colWindowBg = g_cBg;
        colAccent = g_cAccent;
        colText = g_cText;
    }
    ApplyCurrentStyle();
}

void Drawing::Active() { bDraw = true; }
bool Drawing::isActive() { return bDraw; }

void Drawing::Draw()
{
    if (!isActive()) return;

    static bool inited = false;
    if (!inited)
    {
        RECT workArea = {};
        SystemParametersInfoW(SPI_GETWORKAREA, 0, &workArea, 0);
        const float screenW = static_cast<float>(workArea.right - workArea.left);
        const float screenH = static_cast<float>(workArea.bottom - workArea.top);
        const float posX = workArea.left + std::max(0.f, (screenW - vWindowSize.x) * 0.5f);
        const float posY = workArea.top + std::max(0.f, (screenH - vWindowSize.y) * 0.5f);
        ImGui::SetNextWindowPos(P(posX, posY), ImGuiCond_Once);

        ApplyPreset(0);
        inited = true;
    }

    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, fWindowRounding);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, P(0, 0));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 1.f);
    ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarSize, 5.f);
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, P(10.f, fItemSpacing));
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, P(10.f, 6.f));

    ImGui::SetNextWindowSize(vWindowSize, ImGuiCond_Once);
    ImGui::SetNextWindowBgAlpha(fWindowAlpha);
    ImGui::Begin(lpWindowName, &bDraw, WindowFlags);

    ImGui::SetWindowFontScale(fUiScale);
    const ImVec2 wp = ImGui::GetWindowPos();
    const ImVec2 ws = ImGui::GetWindowSize();
    ImDrawList* dl = ImGui::GetWindowDrawList();

    // Sidebar background
    dl->AddRectFilled(wp, P(wp.x + kSidebarW, wp.y + ws.y), U32(colSidebar),
        fWindowRounding, ImDrawFlags_RoundCornersLeft);
    dl->AddLine(P(wp.x + kSidebarW, wp.y + 1.f), P(wp.x + kSidebarW, wp.y + ws.y - 1.f), U32(Alpha(colBorder, 0.7f)));

    // Outer subtle border
    dl->AddRect(wp, P(wp.x + ws.x, wp.y + ws.y), U32(Alpha(colBorder, 0.8f)), fWindowRounding, 0, 1.0f);

    DrawSidebar(ws);
    DrawMain(ws);

    ImGui::End();
    ImGui::PopStyleVar(6);
}
