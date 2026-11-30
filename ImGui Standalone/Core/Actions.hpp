#pragma once

// High-level actions shared by the ImGui tabs. Everything here talks to the
// Zalo PC web layer through CDP (port 9222) or touches the local sticker
// library. Ported from the Z4LOEnhanced console build.

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX

#include <windows.h>

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "../Utils/Utils.hpp"
#include "../Utils/Http.hpp"
#include "../Utils/Zalo_Utils.hpp"
#include "ExecuteJS.hpp"

#include "../Command/JavaScript.h"
#include "../Command/ThemeCss.h"
#include "../Command/Sticker.hpp"

inline constexpr const char* Z4_THEME_STYLE_ID = "custom-zalo-theme";

// ---------------------------------------------------------------
//  Blur / privacy
// ---------------------------------------------------------------
inline bool ApplyBlurState(
    bool message,
    bool image,
    bool sticker,
    bool aiSticker,
    bool url,
    bool embed,
    bool conversationList,
    std::string* status = nullptr
) {
    std::ostringstream json;
    json << "{message:" << (message ? "true" : "false")
         << ",image:" << (image ? "true" : "false")
         << ",sticker:" << (sticker ? "true" : "false")
         << ",aiSticker:" << (aiSticker ? "true" : "false")
         << ",url:" << (url ? "true" : "false")
         << ",embed:" << (embed ? "true" : "false")
         << ",conversationList:" << (conversationList ? "true" : "false")
         << "}";

    std::string script = BLUR_API_JS;
    script += "\nwindow.__z4applyState(" + json.str() + ");";

    const bool ok = ExecuteJavaScript(script);

    if (status) {
        *status = ok
            ? "Privacy settings applied to Zalo."
            : "Failed. Start Zalo with --remote-debugging-port=9222.";
    }

    return ok;
}

// ---------------------------------------------------------------
//  Zalo theme (CSS injected into the Zalo web view)
// ---------------------------------------------------------------
inline bool ApplyThemeCss(
    const std::string& css,
    const std::string& styleId = Z4_THEME_STYLE_ID
) {
    if (css.empty()) return false;

    std::string script = THEME_API_JS;
    script += "\nwindow.apply_theme_base64(\"";
    script += Base64Encode(css);
    script += "\", \"";
    script += JsonEscapeValue(styleId);
    script += "\");";

    return ExecuteJavaScript(script);
}

inline bool ApplyLiquidGlassTheme(std::string* status = nullptr) {
    const bool ok = ApplyThemeCss(THEME_CSS, Z4_THEME_STYLE_ID);
    if (status) {
        *status = ok
            ? "Liquid Glass applied to Zalo."
            : "Apply failed. Is Zalo running with debug port 9222?";
    }
    return ok;
}

inline bool ApplyStyleFile(const fs::path& path, std::string* status = nullptr) {
    std::string css;
    if (!ReadTextFile(path, css)) {
        if (status) *status = "Cannot read: " + WideToUtf8(path.wstring());
        return false;
    }

    const bool ok = ApplyThemeCss(css, Z4_THEME_STYLE_ID);
    if (status) {
        if (ok) {
            std::ostringstream ss;
            ss << "Applied " << css.size() << " bytes from "
               << WideToUtf8(path.filename().wstring()) << ".";
            *status = ss.str();
        }
        else {
            *status = "Apply failed. Is Zalo running with debug port 9222?";
        }
    }
    return ok;
}

// Fetch a remote .css, store it next to the exe and apply it to Zalo.
inline bool FetchAndApplyStyleCss(
    const std::string& url,
    std::string* status = nullptr
) {
    if (url.empty()) {
        if (status) *status = "Enter a CSS URL first.";
        return false;
    }

    std::string css;
    if (!HttpGetUrl(Utf8ToWide(url), css)) {
        if (status) *status = "Download failed (check URL / network).";
        return false;
    }

    const fs::path styleFile = GetAppDirectory() / L"style.css";
    const fs::path urlFile = GetAppDirectory() / L"theme_url.txt";

    WriteTextFile(styleFile, css);
    WriteTextFile(urlFile, url);

    const bool ok = ApplyThemeCss(css, Z4_THEME_STYLE_ID);

    if (status) {
        if (ok) {
            std::ostringstream ss;
            ss << "Fetched and applied " << css.size() << " bytes.";
            *status = ss.str();
        }
        else {
            *status = "Downloaded, but applying failed. Is Zalo on port 9222?";
        }
    }

    return ok;
}

inline bool RemoveZaloTheme(std::string* status = nullptr) {
    std::string script = THEME_API_JS;
    script += "\nwindow.remove_theme(\"";
    script += JsonEscapeValue(Z4_THEME_STYLE_ID);
    script += "\");";

    const bool ok = ExecuteJavaScript(script);
    if (status) {
        *status = ok ? "Zalo theme removed." : "Remove failed (Zalo not reachable).";
    }
    return ok;
}

inline std::string ReadSavedThemeUrl() {
    std::string url;
    ReadTextFile(GetAppDirectory() / L"theme_url.txt", url);
    return url;
}

// ---------------------------------------------------------------
//  Custom sticker injection
// ---------------------------------------------------------------
inline bool EnableCustomSticker(std::string* status = nullptr) {
    const std::vector<fs::path> files = CollectStickerFiles();

    std::ostringstream json;
    json << "[";

    for (size_t i = 0; i < files.size(); ++i) {
        if (i > 0) json << ",";
        json << "{\"name\":\""
             << JsonEscapeValue(WideToUtf8(files[i].filename().wstring()))
             << "\",\"path\":\""
             << JsonEscapeValue(WideToUtf8(files[i].wstring()))
             << "\"}";
    }

    json << "]";

    std::string script =
        "window.__z4customDisabled = false;\n"
        "window.__z4customStickers = " + json.str() + ";\n" +
        CUSTOM_STICKER_JS +
        "\nif (window.__z4customPanelRefresh) "
        "window.__z4customPanelRefresh();";

    const bool ok = ExecuteJavaScript(script);

    if (status) {
        if (ok) {
            std::ostringstream ss;
            ss << "Custom Sticker enabled (" << files.size() << " sticker"
               << (files.size() == 1 ? "" : "s") << ").";
            *status = ss.str();
        }
        else {
            *status = "Enable failed. Is Zalo running with debug port 9222?";
        }
    }

    return ok;
}

inline bool RemoveCustomSticker(std::string* status = nullptr) {
    const std::string script = R"JS(
(function () {
    window.__z4customDisabled = true;

    if (window.__z4customObserver) {
        window.__z4customObserver.disconnect();
        window.__z4customObserver = null;
    }

    var panel = document.getElementById("z4-custom-panel");
    var tab = document.getElementById("z4-custom-tab");
    var style = document.getElementById("z4-custom-style");

    if (panel) panel.remove();
    if (tab) tab.remove();
    if (style) style.remove();

    return "CUSTOM_STICKER_REMOVED";
})();
)JS";

    const bool ok = ExecuteJavaScript(script);
    if (status) {
        *status = ok ? "Custom Sticker removed." : "Remove failed (Zalo not reachable).";
    }
    return ok;
}

// ---------------------------------------------------------------
//  Misc: live Zalo config flags
// ---------------------------------------------------------------
struct MiscFlag {
    std::string key;
    std::string type;   // bool | number | string | array
    std::string text;   // last applied value as text
    bool b = false;     // pending bool (edited in UI, sent on Apply)
    double num = 0.0;   // pending number
    char strBuf[512] = {}; // pending string edit buffer
    bool dirty = false;
    bool appliedB = false;
    double appliedNum = 0.0;
    std::string appliedText;
};

inline bool FetchMiscConfig(
    std::vector<MiscFlag>& flags,
    std::string& status
) {
    const std::string result = EvaluateJavaScript(MISC_FETCH_JS);

    if (result.empty()) {
        status = "Fetch failed. Start Zalo with --remote-debugging-port=9222.";
        return false;
    }

    if (result.rfind("ERR\t", 0) == 0) {
        status = result.substr(4);
        return false;
    }

    flags.clear();

    std::istringstream stream(result);
    std::string line;

    while (std::getline(stream, line)) {
        if (line == "OK" || line.empty()) continue;

        const size_t first = line.find('\t');
        if (first == std::string::npos) continue;

        const size_t second = line.find('\t', first + 1);
        if (second == std::string::npos) continue;

        MiscFlag flag;
        flag.key = line.substr(0, first);
        flag.type = line.substr(first + 1, second - first - 1);
        flag.text = line.substr(second + 1);

        // The JS side reports typeof() === "boolean"; normalize it.
        if (flag.type == "boolean") flag.type = "bool";

        if (flag.type == "bool") {
            flag.b = (flag.text == "true");
        }
        else if (flag.type == "number") {
            try { flag.num = std::stod(flag.text); } catch (...) { flag.num = 0.0; }
        }

        flag.appliedB = flag.b;
        flag.appliedNum = flag.num;
        flag.appliedText = flag.text;
        flag.dirty = false;
        strncpy_s(flag.strBuf, flag.text.c_str(), _TRUNCATE);

        flags.push_back(std::move(flag));
    }

    std::sort(flags.begin(), flags.end(),
        [](const MiscFlag& a, const MiscFlag& b) { return a.key < b.key; });

    std::ostringstream ss;
    ss << "Fetched " << flags.size() << " live flags.";
    status = ss.str();

    return !flags.empty();
}

// `literal` must be a raw JavaScript literal: true, false, 42, "text".
inline bool SetMiscFlag(
    const MiscFlag& flag,
    const std::string& literal,
    std::string& status
) {
    std::string script = MISC_SET_JS;

    size_t keyPos = script.find("__Z4KEY__");
    if (keyPos != std::string::npos) {
        script.replace(keyPos, 9, JsonEscapeValue(flag.key));
    }

    size_t valuePos = script.find("__Z4VALUE__");
    if (valuePos != std::string::npos) {
        script.replace(valuePos, 11, literal);
    }

    const std::string result = EvaluateJavaScript(script);

    if (result.empty()) {
        status = "Set failed (Zalo not reachable).";
        return false;
    }

    if (result.rfind("ERR\t", 0) == 0) {
        status = result.substr(4);
        return false;
    }

    status = flag.key + " = " + result.substr(std::min<size_t>(3, result.size()));
    return true;
}

// ---------------------------------------------------------------
//  Custom Reaction (Reaction.txt)
// ---------------------------------------------------------------
inline bool ApplyCustomReaction(
    const std::string& text,
    int typeId,
    std::string* status = nullptr
) {
    if (text.empty()) {
        if (status) *status = "Please enter reaction text or emoji.";
        return false;
    }

    std::string escapedText;
    for (char c : text) {
        if (c == '\\') escapedText += "\\\\";
        else if (c == '"') escapedText += "\\\"";
        else if (c == '\n') escapedText += "\\n";
        else if (c == '\r') escapedText += "\\r";
        else escapedText += c;
    }

    std::ostringstream js;
    js << "(() => {\n"
       << "  try {\n"
       << "    if (typeof webpackJsonp === 'undefined') return 'Error: webpackJsonp not found (is Zalo running?)';\n"
       << "    let r = (window._zr && window._zr.r) ? window._zr.r : null;\n"
       << "    if (!r) {\n"
       << "      const mid = 'z_' + Math.random().toString(36).slice(2);\n"
       << "      const mod = {};\n"
       << "      mod[mid] = (m, e, req) => { r = req; };\n"
       << "      webpackJsonp.push([[mid], mod, [[mid]]]);\n"
       << "    }\n"
       << "    if (!r) return 'Error: Cannot get webpack require';\n"
       << "    const fBUP = r('fBUP');\n"
       << "    const ofhN = r('ofhN');\n"
       << "    if (!fBUP || !ofhN) return 'Error: Modules fBUP or ofhN not found';\n"
       << "    const f = fBUP.default;\n"
       << "    const b = ofhN.b;\n"
       << "    if (!f || !b) return 'Error: Reaction module export missing';\n"
       << "    const s = (window._zr && window._zr.s) ? window._zr.s : f.sendReactionMessage;\n"
       << "    const TEXT = \"" << escapedText << "\", TYPE = " << typeId << ";\n"
       << "    b.checkIcon([{rType: TYPE, rIcon: TEXT}]);\n"
       << "    f.sendReactionMessage = function(...a) {\n"
       << "      try {\n"
       << "        if (window._zr && window._zr.enabled && a && a[1] && a[1][0] && a[1][0].message) {\n"
       << "          const o = JSON.parse(a[1][0].message);\n"
       << "          o.rType = window._zr.type;\n"
       << "          o.rIcon = window._zr.text;\n"
       << "          a[1][0].message = JSON.stringify(o);\n"
       << "        }\n"
       << "      } catch (err) {}\n"
       << "      return s.apply(f, a);\n"
       << "    };\n"
       << "    window._zr = {r, f, b, s, text: TEXT, type: TYPE, enabled: true};\n"
       << "    return 'SUCCESS';\n"
       << "  } catch (ex) {\n"
       << "    return 'Error: ' + ex.message;\n"
       << "  }\n"
       << "})()";

    std::string outVal;
    const bool ok = ExecuteJavaScriptInternal(js.str(), false, &outVal);
    if (status) {
        if (!ok) {
            *status = "Failed to communicate with Zalo (CDP 9222).";
        } else if (outVal.find("SUCCESS") != std::string::npos) {
            *status = "Custom reaction active: \"" + text + "\" (Type " + std::to_string(typeId) + ")";
        } else {
            *status = outVal.empty() ? "Custom reaction applied." : outVal;
        }
    }
    return ok;
}

inline bool RemoveCustomReaction(
    std::string* status = nullptr
) {
    const std::string js =
       "(() => {\n"
       "  try {\n"
       "    if (window._zr) {\n"
       "      if (window._zr.f && window._zr.s) {\n"
       "        window._zr.f.sendReactionMessage = window._zr.s;\n"
       "      }\n"
       "      window._zr.enabled = false;\n"
       "      return 'SUCCESS';\n"
       "    }\n"
       "    return 'Not hooked';\n"
       "  } catch (ex) { return 'Error: ' + ex.message; }\n"
       "})()";

     std::string outVal;
    const bool ok = ExecuteJavaScriptInternal(js, false, &outVal);
    if (status) {
        if (!ok) {
            *status = "Failed to communicate with Zalo (CDP 9222).";
        } else {
            *status = "Default Zalo reactions restored.";
        }
    }
    return ok;
}

// ---------------------------------------------------------------
//  Advanced Privacy & Stealth (Anti-Recall, Ghost Read, Typing, Protect)
// ---------------------------------------------------------------
inline bool ApplyAdvancedPrivacy(
    bool antiRecall,
    bool ghostRead,
    bool disableTyping,
    bool bypassProtection,
    std::string* status = nullptr
) {
    std::ostringstream js;
    js << "(() => {\n"
       << "  try {\n"
       << "    let r = (window._zr && window._zr.r) ? window._zr.r : null;\n"
       << "    if (!r) {\n"
       << "      const mid = 'z_' + Math.random().toString(36).slice(2);\n"
       << "      const mod = {};\n"
       << "      mod[mid] = (m, e, req) => { r = req; };\n"
       << "      webpackJsonp.push([[mid], mod, [[mid]]]);\n"
       << "      if (window._zr) window._zr.r = r;\n"
       << "    }\n"
       << "    if (!r) return 'Error: Cannot get webpack require';\n\n"
       // 1. Anti-Recall
       << "    window._antiRecallEnabled = " << (antiRecall ? "true" : "false") << ";\n"
       << "    if (!window._antiRecallInstalled) {\n"
       << "      const storageProto = r('XS0u').ZStorage.prototype;\n"
       << "      const filterDef = r('mlG1').default;\n"
       << "      const filterProto = Object.getPrototypeOf(filterDef);\n"
       << "      const origUndo = storageProto.undoMessage;\n"
       << "      const origDelEveryone = storageProto.handleDeleteEveryone;\n"
       << "      const origIsRecall = filterProto.isRecallMessage;\n"
       << "      const origIsDelEveryone = filterProto.isDeleteEveryoneMessage;\n"
       << "      storageProto.undoMessage = function(msgId, convId, cliMsgId, fromUid) {\n"
       << "        if (window._antiRecallEnabled) {\n"
       << "          console.warn('[Z4LO AntiRecall] Blocked undoMessage:', { msgId, convId, cliMsgId, fromUid });\n"
       << "          try {\n"
       << "            const el = document.querySelector(`[data-id=\"${cliMsgId}\"], [data-msg-id=\"${msgId}\"]`);\n"
       << "            if (el && !el.querySelector('.z4lo-recalled-tag')) {\n"
       << "              const tag = document.createElement('span');\n"
       << "              tag.className = 'z4lo-recalled-tag';\n"
       << "              tag.style.cssText = 'color: #ef4444; font-weight: bold; font-size: 11px; margin-left: 6px; padding: 1px 4px; background: rgba(239,68,68,0.15); border-radius: 3px;';\n"
       << "              tag.textContent = ' [Đã thu hồi]';\n"
       << "              el.appendChild(tag);\n"
       << "            }\n"
       << "          } catch(e){}\n"
       << "          return Promise.resolve();\n"
       << "        }\n"
       << "        return origUndo.apply(this, arguments);\n"
       << "      };\n"
       << "      storageProto.handleDeleteEveryone = function(e) {\n"
       << "        if (window._antiRecallEnabled) {\n"
       << "          console.warn('[Z4LO AntiRecall] Blocked handleDeleteEveryone:', e);\n"
       << "          return Promise.resolve();\n"
       << "        }\n"
       << "        return origDelEveryone.apply(this, arguments);\n"
       << "      };\n"
       << "      filterProto.isRecallMessage = function(e) {\n"
       << "        if (window._antiRecallEnabled) return false;\n"
       << "        return origIsRecall.apply(this, arguments);\n"
       << "      };\n"
       << "      filterProto.isDeleteEveryoneMessage = function(e) {\n"
       << "        if (window._antiRecallEnabled) return false;\n"
       << "        return origIsDelEveryone.apply(this, arguments);\n"
       << "      };\n"
       << "      window._antiRecallInstalled = true;\n"
       << "    }\n\n"
       // 2. Ghost Read
       << "    const f = r('fBUP').default;\n"
       << "    window._ghostReadEnabled = " << (ghostRead ? "true" : "false") << ";\n"
       << "    if (!window._ghostReadInstalled) {\n"
       << "      const seenMethods = ['sendSeen', 'sendSeenV2', 'sendE2eeSeen', 'sendGroupSeen', 'sendGroupSeenV2', 'sendE2eeGroupSeen'];\n"
       << "      for (const m of seenMethods) {\n"
       << "        if (typeof f[m] === 'function') {\n"
       << "          const orig = f[m];\n"
       << "          f[m] = function(...args) {\n"
       << "            if (window._ghostReadEnabled) {\n"
       << "              console.log('[Z4LO GhostRead] Blocked seen receipt:', m);\n"
       << "              return Promise.resolve({ error: 0 });\n"
       << "            }\n"
       << "            return orig.apply(f, args);\n"
       << "          };\n"
       << "        }\n"
       << "      }\n"
       << "      window._ghostReadInstalled = true;\n"
       << "    }\n\n"
       // 3. Disable Typing Indicator
       << "    window._disableTypingEnabled = " << (disableTyping ? "true" : "false") << ";\n"
       << "    if (!window._disableTypingInstalled) {\n"
       << "      if (typeof f.sendIsTyping === 'function') {\n"
       << "        const origTyping = f.sendIsTyping;\n"
       << "        f.sendIsTyping = function(...args) {\n"
       << "          if (window._disableTypingEnabled) {\n"
       << "            console.log('[Z4LO DisableTyping] Blocked typing indicator');\n"
       << "            return Promise.resolve({ error: 0 });\n"
       << "          }\n"
       << "          return origTyping.apply(f, args);\n"
       << "        };\n"
       << "      }\n"
       << "      window._disableTypingInstalled = true;\n"
       << "    }\n\n"
       // 4. Bypass Content Protection
       << "    window._bypassProtectEnabled = " << (bypassProtection ? "true" : "false") << ";\n"
       << "    let style = document.getElementById('z4lo-bypass-protect');\n"
       << "    if (window._bypassProtectEnabled) {\n"
       << "      if (!style) {\n"
       << "        style = document.createElement('style');\n"
       << "        style.id = 'z4lo-bypass-protect';\n"
       << "        style.textContent = '*, *::before, *::after, .chat-message { -webkit-user-select: text !important; user-select: text !important; }';\n"
       << "        document.head.appendChild(style);\n"
       << "      }\n"
       << "    } else if (style) {\n"
       << "      style.remove();\n"
       << "    }\n"
       << "    if (!window._bypassProtectInstalled) {\n"
       << "      for (const ev of ['copy', 'contextmenu', 'selectstart']) {\n"
       << "        window.addEventListener(ev, (e) => {\n"
       << "          if (window._bypassProtectEnabled) e.stopImmediatePropagation();\n"
       << "        }, true);\n"
       << "      }\n"
       << "      try {\n"
       << "        const czzM = r('czzM');\n"
       << "        if (czzM && czzM.useBlockSharingConversation) {\n"
       << "          czzM.useBlockSharingConversation = function() {\n"
       << "            if (window._bypassProtectEnabled) return { loaded: true, isEnabled: false, isEnabledByMe: false };\n"
       << "            return { loaded: true, isEnabled: false };\n"
       << "          };\n"
       << "        }\n"
       << "      } catch(e){}\n"
       << "      window._bypassProtectInstalled = true;\n"
       << "    }\n"
       << "    return 'SUCCESS';\n"
       << "  } catch(ex) { return 'Error: ' + ex.message; }\n"
       << "})()";

    std::string outVal;
    const bool ok = ExecuteJavaScriptInternal(js.str(), false, &outVal);
    if (status) {
        if (!ok) {
            *status = "Failed to communicate with Zalo (CDP 9222).";
        } else if (outVal.find("SUCCESS") != std::string::npos) {
            *status = "Advanced privacy settings updated.";
        } else {
            *status = outVal.empty() ? "Updated." : outVal;
        }
    }
    return ok;
}

// ---------------------------------------------------------------
//  File & Media limits bypass
// ---------------------------------------------------------------
inline bool ApplyMediaLimitsBypass(
    bool unlimited,
    std::string* status = nullptr
) {
    std::ostringstream js;
    js << "(() => {\n"
       << "  try {\n"
       << "    let r = (window._zr && window._zr.r) ? window._zr.r : null;\n"
       << "    if (!r) {\n"
       << "      const mid = 'z_' + Math.random().toString(36).slice(2);\n"
       << "      const mod = {};\n"
       << "      mod[mid] = (m, e, req) => { r = req; };\n"
       << "      webpackJsonp.push([[mid], mod, [[mid]]]);\n"
       << "      if (window._zr) window._zr.r = r;\n"
       << "    }\n"
       << "    if (!r) return 'Error: Cannot get webpack require';\n"
       << "    const def = r('NDmK').default;\n"
       << "    window._bypassFileLimitsEnabled = " << (unlimited ? "true" : "false") << ";\n"
       << "    if (window._bypassFileLimitsEnabled) {\n"
       << "      if (!window._origUnsupportFile) {\n"
       << "        window._origUnsupportFile = def.unsupportFile;\n"
       << "        window._origMaxFileSize = def.maxFileSize;\n"
       << "      }\n"
       << "      def.unsupportFile = [];\n"
       << "      def.maxFileSize = 4096;\n"
       << "      if (def.newFile) {\n"
       << "        def.newFile.maxFileSize = 4 * 1024 * 1024 * 1024;\n"
       << "        def.newFile.webUploadFileE2eSizeLimit = 1024 * 1024 * 1024;\n"
       << "        def.newFile.webDownloadFileE2eSizeLimit = 1024 * 1024 * 1024;\n"
       << "      }\n"
       << "      if (def.file_photo_limit) {\n"
       << "        def.file_photo_limit.enableCompressPhoto = false;\n"
       << "        def.file_photo_limit.enable_upload_original = 1;\n"
       << "      }\n"
       << "    } else {\n"
       << "      if (window._origUnsupportFile) {\n"
       << "        def.unsupportFile = window._origUnsupportFile;\n"
       << "        def.maxFileSize = window._origMaxFileSize;\n"
       << "      }\n"
       << "      if (def.file_photo_limit) {\n"
       << "        def.file_photo_limit.enableCompressPhoto = true;\n"
       << "      }\n"
       << "    }\n"
       << "    return 'SUCCESS';\n"
       << "  } catch(ex) { return 'Error: ' + ex.message; }\n"
       << "})()";

    std::string outVal;
    const bool ok = ExecuteJavaScriptInternal(js.str(), false, &outVal);
    if (status) {
        if (!ok) {
            *status = "Failed to communicate with Zalo (CDP 9222).";
        } else if (outVal.find("SUCCESS") != std::string::npos) {
            *status = unlimited ? "File limits removed (4GB, .exe allowed, photo compress disabled)." : "File limits restored.";
        } else {
            *status = outVal.empty() ? "Updated." : outVal;
        }
    }
    return ok;
}
