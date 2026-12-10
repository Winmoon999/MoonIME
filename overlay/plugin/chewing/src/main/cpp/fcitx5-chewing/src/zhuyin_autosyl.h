/*
 * SPDX-License-Identifier: LGPL-2.1-or-later
 * SPDX-FileCopyrightText: Copyright 2026 Winmoon
 *
 * Auto syllable break for toneless continuous zhuyin typing.
 *
 * Standard (default) bopomofo keyboard only. Given the bopomofo already typed for the
 * current syllable and the next key, tells whether the current syllable must be closed
 * (with a space = first tone) before the key is handled.
 *
 * No fcitx / libchewing dependency, so it can be unit tested on its own.
 *
 * Modified by Winmoon in 2026 (v0.1.4: lone initials are no longer replaced by the next
 * initial); see NOTICE.md for a summary of the changes.
 */
#ifndef ZHUYIN_AUTOSYL_H_
#define ZHUYIN_AUTOSYL_H_

#include <cstdint>
#include <string>
#include <vector>

namespace zhuyin {

// code points
constexpr uint32_t kB = 0x3105; // ㄅ .. ㄩ are 0x3105..0x3129
constexpr uint32_t kEnd = 0x3129;

inline std::vector<uint32_t> decode(const std::string &s) {
    std::vector<uint32_t> out;
    for (size_t i = 0; i < s.size();) {
        unsigned char c = s[i];
        uint32_t cp;
        int len;
        if (c < 0x80) { cp = c; len = 1; }
        else if ((c >> 5) == 0x6) { cp = c & 0x1f; len = 2; }
        else if ((c >> 4) == 0xe) { cp = c & 0x0f; len = 3; }
        else { cp = c & 0x07; len = 4; }
        for (int k = 1; k < len && i + k < s.size(); k++) {
            cp = (cp << 6) | (static_cast<unsigned char>(s[i + k]) & 0x3f);
        }
        out.push_back(cp);
        i += len;
    }
    return out;
}

enum class Kind { None, Initial, Medial, Final, Tone };

inline Kind kindOf(uint32_t cp) {
    if (cp >= 0x3105 && cp <= 0x3119) return Kind::Initial; // ㄅ..ㄙ
    if (cp >= 0x3127 && cp <= 0x3129) return Kind::Medial;  // ㄧㄨㄩ
    if (cp >= 0x311a && cp <= 0x3126) return Kind::Final;   // ㄚ..ㄦ
    if (cp == 0x02ca || cp == 0x02c7 || cp == 0x02cb || cp == 0x02d9 || cp == 0x02c9)
        return Kind::Tone;
    return Kind::None;
}

// bopomofo of a key on the default keyboard, 0 if the key is not a bopomofo key
inline uint32_t symbolOfKey(char k) {
    switch (k) {
    case '1': return 0x3105; case '2': return 0x3109; case '3': return 0x02c7;
    case '4': return 0x02cb; case '5': return 0x3113; case '6': return 0x02ca;
    case '7': return 0x02d9; case '8': return 0x311a; case '9': return 0x311e;
    case '0': return 0x3122; case '-': return 0x3126;
    case 'q': return 0x3106; case 'w': return 0x310a; case 'e': return 0x310d;
    case 'r': return 0x3110; case 't': return 0x3114; case 'y': return 0x3117;
    case 'u': return 0x3127; case 'i': return 0x311b; case 'o': return 0x311f;
    case 'p': return 0x3123;
    case 'a': return 0x3107; case 's': return 0x310b; case 'd': return 0x310e;
    case 'f': return 0x3111; case 'g': return 0x3115; case 'h': return 0x3118;
    case 'j': return 0x3128; case 'k': return 0x311c; case 'l': return 0x3120;
    case ';': return 0x3124;
    case 'z': return 0x3108; case 'x': return 0x310c; case 'c': return 0x310f;
    case 'v': return 0x3112; case 'b': return 0x3116; case 'n': return 0x3119;
    case 'm': return 0x3129; case ',': return 0x311d; case '.': return 0x3121;
    case '/': return 0x3125;
    default: return 0;
    }
}

// ㄓㄔㄕㄖㄗㄘㄙ can be a whole syllable by themselves
inline bool isStandaloneInitial(uint32_t cp) {
    return cp == 0x3113 || cp == 0x3114 || cp == 0x3115 || cp == 0x3116 ||
           cp == 0x3117 || cp == 0x3118 || cp == 0x3119;
}

inline bool initialAllows(uint32_t ini, uint32_t medial) {
    bool jqx = ini == 0x3110 || ini == 0x3111 || ini == 0x3112;
    bool zcs = isStandaloneInitial(ini);
    if (medial == 0x3127) { // ㄧ
        return !zcs && ini != 0x3108 && ini != 0x310d && ini != 0x310e &&
               ini != 0x310f;
    }
    if (medial == 0x3128) { // ㄨ
        return !jqx;
    }
    if (medial == 0x3129) { // ㄩ
        return ini == 0x310b || ini == 0x310c || jqx;
    }
    return true;
}

inline bool medialAllowsFinal(uint32_t medial, uint32_t fin) {
    switch (medial) {
    case 0x3127: // ㄧ: ㄚㄛㄝㄞㄠㄡㄢㄣㄤㄥ
        return fin == 0x311a || fin == 0x311b || fin == 0x311d || fin == 0x311e ||
               fin == 0x3120 || fin == 0x3121 || fin == 0x3122 || fin == 0x3123 ||
               fin == 0x3124 || fin == 0x3125;
    case 0x3128: // ㄨ: ㄚㄛㄞㄟㄢㄣㄤㄥ
        return fin == 0x311a || fin == 0x311b || fin == 0x311e || fin == 0x311f ||
               fin == 0x3122 || fin == 0x3123 || fin == 0x3124 || fin == 0x3125;
    case 0x3129: // ㄩ: ㄝㄢㄣㄥ
        return fin == 0x311d || fin == 0x3122 || fin == 0x3123 || fin == 0x3125;
    default:
        return true;
    }
}

// zuin: bopomofo of the current (unfinished) syllable as UTF-8, key: the key about to be handled
inline bool needSyllableBreak(const std::string &zuin, char key) {
    uint32_t sym = symbolOfKey(key);
    if (sym == 0 || zuin.empty()) {
        return false;
    }
    Kind k = kindOf(sym);
    if (k == Kind::Tone || k == Kind::None) {
        return false;
    }
    uint32_t ini = 0, med = 0, fin = 0;
    for (uint32_t cp : decode(zuin)) {
        switch (kindOf(cp)) {
        case Kind::Initial: ini = cp; break;
        case Kind::Medial: med = cp; break;
        case Kind::Final: fin = cp; break;
        default: break;
        }
    }
    if (!ini && !med && !fin) {
        return false;
    }
    switch (k) {
    case Kind::Initial:
        if (med || fin) return true;
        // abbreviated typing like ZenUI (ㄐㄐㄔㄕㄑㄍㄑ): any lone initial followed by another
        // initial is closed as its own syllable; a lone initial is never replaced.
        // (Before v0.1.4 only ㄓㄔㄕㄖㄗㄘㄙ or a repeated initial did this.)
        return true;
    case Kind::Medial:
        if (med || fin) return true;
        return ini && !initialAllows(ini, sym);
    case Kind::Final:
        if (fin) return true;
        if (med) return !medialAllowsFinal(med, sym);
        return false;
    default:
        return false;
    }
}

} // namespace zhuyin

#endif
