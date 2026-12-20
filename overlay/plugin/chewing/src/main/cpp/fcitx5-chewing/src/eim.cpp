/*
 * SPDX-FileCopyrightText: 2012~2012 Tai-Lin Chu <tailinchu@gmail.com>
 * SPDX-FileCopyrightText: 2012~2017 CSSlayer <wengxt@gmail.com>
 *
 * SPDX-License-Identifier: LGPL-2.1-or-later
 *
 * SPDX-FileCopyrightText: Copyright 2026 Winmoon (modifications)
 * Modified by Winmoon in 2026; see NOTICE.md for a summary of the changes.
 */
#include "eim.h"
#include "zhuyin_autosyl.h"
#include "single_freq.h"
#include <algorithm>
#include <array>
#include <map>
#include <set>
#include <chewing.h>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <fcitx-config/iniparser.h>
#include <fcitx-utils/capabilityflags.h>
#include <fcitx-utils/key.h>
#include <fcitx-utils/keysym.h>
#include <fcitx-utils/log.h>
#include <fcitx-utils/standardpaths.h>
#include <fcitx-utils/textformatflags.h>
#include <fcitx-utils/utf8.h>
#include <fcitx/addoninstance.h>
#include <fcitx/candidatelist.h>
#include <fcitx/event.h>
#include <fcitx/inputcontext.h>
#include <fcitx/inputpanel.h>
#include <fcitx/instance.h>
#include <fcitx/statusarea.h>
#include <fcitx/text.h>
#include <fcitx/userinterface.h>
#include <fcitx/userinterfacemanager.h>
#include <filesystem>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

FCITX_DEFINE_LOG_CATEGORY(chewing_log, "chewing");
#define CHEWING_DEBUG() FCITX_LOGC(chewing_log, Debug)

namespace fcitx {

namespace {

constexpr int CHEWING_MAX_LEN = 18;
// Touch keyboard: at most this many characters can be composed at once; the
// user has to pick candidates (which commits) before typing more.
constexpr int MAX_COMPOSE_LEN = 15;

constexpr auto builtin_selectkeys = std::to_array<std::string_view>({
    "1234567890",
    "asdfghjkl;",
    "asdfzxcv89",
    "asdfjkl789",
    "aoeuhtn789",
    "1234qweras",
    "dstnaeo789",
});

static_assert(builtin_selectkeys.size() ==
                  ChewingSelectionKeyI18NAnnotation::enumLength,
              "Enum mismatch");

#define DEFINE_SAFE_CHEWING_STRING_GETTER(NAME)                                \
    static inline std::string safeChewing_##NAME##_String(                     \
        ChewingContext *ctx) {                                                 \
        if (chewing_##NAME##_Check(ctx)) {                                     \
            return chewing_##NAME##_String_static(ctx);                        \
        }                                                                      \
        return "";                                                             \
    }

DEFINE_SAFE_CHEWING_STRING_GETTER(aux);
DEFINE_SAFE_CHEWING_STRING_GETTER(buffer);
DEFINE_SAFE_CHEWING_STRING_GETTER(bopomofo);
DEFINE_SAFE_CHEWING_STRING_GETTER(commit);

// ---- bopomofo of the characters in the buffer (phone sequence of libchewing)
static std::string phoneToZhuyin(unsigned short ph) {
    static const char *const ini[] = {"",   "ㄅ", "ㄆ", "ㄇ", "ㄈ", "ㄉ", "ㄊ",
                                      "ㄋ", "ㄌ", "ㄍ", "ㄎ", "ㄏ", "ㄐ", "ㄑ",
                                      "ㄒ", "ㄓ", "ㄔ", "ㄕ", "ㄖ", "ㄗ", "ㄘ",
                                      "ㄙ"};
    static const char *const med[] = {"", "ㄧ", "ㄨ", "ㄩ"};
    static const char *const fin[] = {"",   "ㄚ", "ㄛ", "ㄜ", "ㄝ", "ㄞ",
                                      "ㄟ", "ㄠ", "ㄡ", "ㄢ", "ㄣ", "ㄤ",
                                      "ㄥ", "ㄦ"};
    static const char *const tone[] = {"", "˙", "ˊ", "ˇ", "ˋ"};
    const unsigned i = (ph >> 9) & 0x1f, m = (ph >> 7) & 3, f = (ph >> 3) & 0xf,
                   t = ph & 7;
    if (i > 21 || f > 13 || t > 4) {
        return "";
    }
    return std::string(ini[i]) + med[m] + fin[f] + tone[t];
}

struct BufItem {
    std::string ch;            // the character as shown in the buffer
    unsigned short phone = 0;  // 0: no bopomofo known
    std::string display() const {
        if (phone) {
            auto z = phoneToZhuyin(phone);
            if (!z.empty()) {
                return z;
            }
        }
        return ch;
    }
};

static bool isIdeograph(const std::string &ch) {
    if (ch.size() < 3) {
        return false;
    }
    const unsigned char c0 = ch[0];
    if (c0 >= 0xE3 && c0 <= 0xE9 && ch.size() == 3) { // U+3000 .. U+9FFF
        const uint32_t cp = ((c0 & 0x0F) << 12) |
                            ((static_cast<unsigned char>(ch[1]) & 0x3F) << 6) |
                            (static_cast<unsigned char>(ch[2]) & 0x3F);
        return cp >= 0x3400 && cp <= 0x9FFF;
    }
    return c0 >= 0xF0; // supplementary planes (extension blocks)
}

static std::vector<BufItem> bufferItems(ChewingContext *ctx) {
    std::vector<BufItem> items;
    const std::string buf = safeChewing_buffer_String(ctx);
    for (size_t i = 0; i < buf.size();) {
        const unsigned char c = buf[i];
        size_t n = c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4;
        if (i + n > buf.size()) {
            n = buf.size() - i;
        }
        BufItem it;
        it.ch = buf.substr(i, n);
        items.push_back(std::move(it));
        i += n;
    }
    const int pl = chewing_get_phoneSeqLen(ctx);
    if (pl <= 0 || items.empty()) {
        return items;
    }
    unsigned short *p = chewing_get_phoneSeq(ctx);
    if (!p) {
        return items;
    }
    if (static_cast<size_t>(pl) == items.size()) {
        for (size_t i = 0; i < items.size(); i++) {
            if (isIdeograph(items[i].ch)) {
                items[i].phone = p[i];
            }
        }
    } else {
        size_t k = 0;
        std::vector<unsigned short> got(items.size(), 0);
        for (size_t i = 0; i < items.size(); i++) {
            if (isIdeograph(items[i].ch) && k < static_cast<size_t>(pl)) {
                got[i] = p[k++];
            }
        }
        if (k == static_cast<size_t>(pl)) {
            for (size_t i = 0; i < items.size(); i++) {
                items[i].phone = got[i];
            }
        }
    }
    chewing_free(p);
    return items;
}

// Commit the pending output of libchewing exactly once: the buffer is
// acknowledged right after, so the same text can never be committed twice.
static inline bool takeCommit(ChewingContext *ctx, InputContext *ic,
                              int *committedChars = nullptr) {
    if (!chewing_commit_Check(ctx)) {
        return false;
    }
    std::string text = safeChewing_commit_String(ctx);
    if (committedChars) {
        auto n = utf8::lengthValidated(text);
        *committedChars = n == utf8::INVALID_LENGTH ? 0 : static_cast<int>(n);
    }
    ic->commitString(text);
    chewing_ack(ctx);
    return true;
}

class ChewingCandidateWord : public CandidateWord {
public:
    ChewingCandidateWord(ChewingEngine *engine, std::string str, int index)
        : CandidateWord(Text(std::move(str))), engine_(engine), index_(index) {}

    void select(InputContext *inputContext) const override {
        auto *ctx = engine_->context();
        const bool front = engine_->candidateAtFront();
        if (!front) {
            engine_->clearProvisional();
        }
        auto pageSize = chewing_get_candPerPage(ctx);
        int page = (index_ / pageSize) + chewing_cand_CurrentPage(ctx);
        int off = index_ % pageSize;
        if (page < 0 || page >= chewing_cand_TotalPage(ctx)) {
            return;
        }
        int lastPage = chewing_cand_CurrentPage(ctx);
        while (page != chewing_cand_CurrentPage(ctx)) {
            if (page < chewing_cand_CurrentPage(ctx)) {
                chewing_handle_Left(ctx);
            }
            if (page > chewing_cand_CurrentPage(ctx)) {
                chewing_handle_Right(ctx);
            }
            /* though useless, but take care if there is a bug cause freeze */
            if (lastPage == chewing_cand_CurrentPage(ctx)) {
                break;
            }
            lastPage = chewing_cand_CurrentPage(ctx);
        }
        chewing_handle_Default(ctx, builtin_selectkeys[static_cast<int>(
                                        *engine_->config().SelectionKey)][off]);

        if (chewing_keystroke_CheckIgnore(ctx)) {
            return;
        }

        takeCommit(ctx, inputContext);
        if (*engine_->config().AutoOpenCandidate) {
            auto n = utf8::lengthValidated(text().toString());
            engine_->afterSelect(inputContext,
                                 n == utf8::INVALID_LENGTH ? 0 : (int)n, front,
                                 text().toString());
            return;
        }
        engine_->updateUI(inputContext);
    }

private:
    ChewingEngine *engine_;
    int index_;
};

// A character of another tone than the one typed (tone-less typing): picking
// it replaces the syllable by the same bopomofo with that tone.
class ChewingToneCandidateWord : public CandidateWord {
public:
    ChewingToneCandidateWord(ChewingEngine *engine, std::string ch,
                             std::string syllable)
        : CandidateWord(Text(ch)), engine_(engine), ch_(std::move(ch)),
          syllable_(std::move(syllable)) {}

    void select(InputContext *inputContext) const override {
        engine_->selectToneChar(inputContext, ch_, syllable_);
    }

private:
    ChewingEngine *engine_;
    std::string ch_;
    std::string syllable_;
};

// A phrase (or character) taken from the helper lookup: commits exactly that
// text for the first `chars` characters of the buffer.
class ChewingPhraseCandidateWord : public CandidateWord {
public:
    ChewingPhraseCandidateWord(ChewingEngine *engine, std::string str,
                               int chars)
        : CandidateWord(Text(str)), engine_(engine), str_(std::move(str)),
          chars_(chars) {}

    void select(InputContext *inputContext) const override {
        engine_->afterSelect(inputContext, chars_, engine_->candidateAtFront(),
                             str_);
    }

private:
    ChewingEngine *engine_;
    std::string str_;
    int chars_;
};

// The typed bopomofo itself as a candidate: commits the bopomofo text.
class ChewingZhuyinCandidateWord : public CandidateWord {
public:
    ChewingZhuyinCandidateWord(ChewingEngine *engine, std::string str,
                               int chars)
        : CandidateWord(Text(std::move(str))), engine_(engine), chars_(chars) {}

    void select(InputContext *inputContext) const override {
        engine_->commitZhuyin(inputContext, chars_);
    }

private:
    ChewingEngine *engine_;
    int chars_;
};

// First candidate while composing: the whole converted sentence.
class ChewingSentenceCandidateWord : public CandidateWord {
public:
    ChewingSentenceCandidateWord(ChewingEngine *engine, std::string str)
        : CandidateWord(Text(std::move(str))), engine_(engine) {}

    void select(InputContext *inputContext) const override {
        engine_->commitBuffer(inputContext);
    }

private:
    ChewingEngine *engine_;
};

class ChewingCandidateList : public CandidateList,
                             public PageableCandidateList,
                             public CursorMovableCandidateList,
                             public CursorModifiableCandidateList {
public:
    ChewingCandidateList(ChewingEngine *engine, InputContext *ic)
        : engine_(engine), ic_(ic) {
        setPageable(this);
        setCursorMovable(this);
        setCursorModifiable(this);

        fillCandidate();
    }

    const Text &label(int idx) const override {
        if (idx < 0 || idx >= size()) {
            throw std::invalid_argument("Invalid index");
        }
        return labels_[idx];
    }
    const CandidateWord &candidate(int idx) const override {
        if (idx < 0 || idx >= size()) {
            throw std::invalid_argument("Invalid index");
        }
        return *candidateWords_[idx];
    }

    void fillCandidate() {
        auto *ctx = engine_->context();
        candidateWords_.clear();
        labels_.clear();
        cursor_ = 0;

        int index = 0;
        // get candidate word
        int pageSize = chewing_cand_ChoicePerPage(ctx);
        if (pageSize <= 0) {
            return;
        }
        std::string whole;
        if (*engine_->config().AutoOpenCandidate) {
            whole = safeChewing_buffer_String(ctx);
            if (utf8::lengthValidated(whole) >= 2 &&
                utf8::lengthValidated(whole) != utf8::INVALID_LENGTH) {
                candidateWords_.emplace_back(
                    std::make_unique<ChewingSentenceCandidateWord>(engine_,
                                                                   whole));
                labels_.emplace_back();
            }
        }
        std::set<std::string> seen;
        const size_t sentenceCount = candidateWords_.size();
        // only a real sentence candidate (2+ characters) hides its duplicates;
        // a single-character buffer must NOT hide that character
        if (!candidateWords_.empty()) {
            seen.insert(whole);
        }
        bool built = false;
        if (*engine_->config().AutoOpenCandidate &&
            chewing_cand_CurrentPage(ctx) == 0) {
            // candidates from the front: phrases (longest first), then the
            // characters of the first syllable in every tone
            auto items = bufferItems(ctx);
            const int pos = engine_->candidatePos();
            if (pos >= 0 && static_cast<size_t>(pos) < items.size() &&
                items[pos].phone) {
                const size_t n = items.size();
                size_t maxK = 0;
                while (pos + maxK < n && items[pos + maxK].phone && maxK < 8) {
                    maxK++;
                }
                for (size_t k = maxK; k >= 2; k--) {
                    std::vector<std::string> syl;
                    for (size_t i = 0; i < k; i++) {
                        syl.push_back(phoneToZhuyin(items[pos + i].phone));
                    }
                    for (const auto &p : engine_->phraseCandidates(syl)) {
                        if (!seen.insert(p).second) {
                            continue;
                        }
                        candidateWords_.emplace_back(
                            std::make_unique<ChewingPhraseCandidateWord>(
                                engine_, p,
                                static_cast<int>(utf8::lengthValidated(p))));
                        labels_.emplace_back();
                    }
                }
                // typed "ㄖㄨㄣ" may also mean ㄖ + ㄨㄣ (日文): offer the phrases
                // of the split reading as well (tone-less first syllable only)
                {
                    const unsigned ph0 = items[pos].phone;
                    const std::string sy0 = phoneToZhuyin(ph0);
                    if ((ph0 & 7) == 0 && ((ph0 >> 9) & 0x1f) != 0 &&
                        sy0.size() > 3) {
                        const std::string a = sy0.substr(0, 3);
                        const std::string b = sy0.substr(3);
                        for (size_t j = std::min<size_t>(maxK + 1, 6); j >= 2;
                             j--) {
                            std::vector<std::string> syl{a, b};
                            for (size_t i = 1; i + 1 < j; i++) {
                                syl.push_back(
                                    phoneToZhuyin(items[pos + i].phone));
                            }
                            for (const auto &p :
                                 engine_->phraseCandidates(syl)) {
                                auto len = utf8::lengthValidated(p);
                                if (len == utf8::INVALID_LENGTH || len < 2 ||
                                    !seen.insert(p).second) {
                                    continue;
                                }
                                candidateWords_.emplace_back(
                                    std::make_unique<
                                        ChewingPhraseCandidateWord>(
                                        engine_, p,
                                        static_cast<int>(len) - 1));
                                labels_.emplace_back();
                            }
                        }
                    }
                }
                const unsigned ph = items[pos].phone;
                std::vector<std::pair<std::string, std::string>> singles;
                if ((ph & 7) == 0) {
                    singles = engine_->toneCandidates(phoneToZhuyin(ph));
                } else {
                    const std::string sy = phoneToZhuyin(ph);
                    for (const auto &ch : engine_->toneChars(sy)) {
                        singles.emplace_back(ch, sy);
                    }
                }
                for (const auto &c : singles) {
                    if (!seen.insert(c.first).second) {
                        continue;
                    }
                    candidateWords_.emplace_back(
                        std::make_unique<ChewingToneCandidateWord>(
                            engine_, c.first, c.second));
                    labels_.emplace_back();
                }
                built = candidateWords_.size() > sentenceCount;
            }
        }
        if (!built) {
            chewing_cand_Enumerate(ctx);
            while (chewing_cand_hasNext(ctx) && index < pageSize) {
                seen.insert(chewing_cand_String_static(ctx));
                candidateWords_.emplace_back(
                    std::make_unique<ChewingCandidateWord>(
                        engine_, chewing_cand_String_static(ctx), index));
                if (index < 10) {
                    const char label[] = {
                        builtin_selectkeys[static_cast<int>(
                            *engine_->config().SelectionKey)][index],
                        '.', '\0'};
                    labels_.emplace_back(label);
                } else {
                    labels_.emplace_back();
                }
                index++;
            }
        }
        // the typed bopomofo as candidates (up to the character the candidates
        // belong to / everything)
        if (*engine_->config().AutoOpenCandidate &&
            chewing_cand_CurrentPage(ctx) == 0) {
            auto items = bufferItems(ctx);
            const int zpos = engine_->candidatePos();
            if (zpos >= 0 && static_cast<size_t>(zpos) < items.size() &&
                items[zpos].phone) {
                std::string prefix;
                for (int i = 0; i <= zpos; i++) {
                    prefix += items[i].display();
                }
                candidateWords_.emplace_back(
                    std::make_unique<ChewingZhuyinCandidateWord>(
                        engine_, std::move(prefix), zpos + 1));
                labels_.emplace_back();
                if (items.size() > static_cast<size_t>(zpos) + 1) {
                    std::string all;
                    for (const auto &it : items) {
                        all += it.display();
                    }
                    candidateWords_.emplace_back(
                        std::make_unique<ChewingZhuyinCandidateWord>(
                            engine_, std::move(all),
                            static_cast<int>(items.size())));
                    labels_.emplace_back();
                }
            }
        }
    }

    int size() const override { return candidateWords_.size(); }
    int cursorIndex() const override {
        if (empty() || !*engine_->config().selectCandidateWithArrowKey) {
            return -1;
        }
        return cursor_;
    }
    CandidateLayoutHint layoutHint() const override {
        switch (*engine_->config().CandidateLayout) {
        case ChewingCandidateLayout::Horizontal:
            return CandidateLayoutHint::Horizontal;
        case ChewingCandidateLayout::Vertical:
            return CandidateLayoutHint::Vertical;
        }
        return CandidateLayoutHint::Horizontal;
    }

    // Need for paging, allow rotating pages.
    bool hasPrev() const override { return true; }
    bool hasNext() const override { return true; }
    void prev() override { paging(true); }
    void next() override { paging(false); }

    bool usedNextBefore() const override { return true; }

    void prevCandidate() override {
        if (cursor_ == 0) {
            prev();
            // We do not reset cursor to the last on purpose.
            // This way it could be easily to change the range of current word.
        } else {
            cursor_ -= 1;
            ic_->updateUserInterface(UserInterfaceComponent::InputPanel);
        }
    }

    void nextCandidate() override {
        if (cursor_ + 1 == size()) {
            next();
            cursor_ = 0;
        } else {
            cursor_ += 1;
            ic_->updateUserInterface(UserInterfaceComponent::InputPanel);
        }
    }

    void setCursorIndex(int cursor) override {
        if (cursor < 0 || cursor >= size()) {
            return;
        }
        cursor_ = cursor;
    }

private:
    void paging(bool prev) {
        if (candidateWords_.empty()) {
            return;
        }

        auto *ctx = engine_->context();
        const int currentPage = chewing_cand_CurrentPage(ctx);
        if (prev) {
            const int hasNext = chewing_cand_list_has_next(ctx);
            const int hasPrev = chewing_cand_list_has_prev(ctx);
            if ((currentPage == 0) && (hasNext == 1 || hasPrev == 1)) {
                chewing_handle_Down(ctx);
            } else {
                chewing_handle_PageUp(ctx);
            }
        } else {
            const int totalPage = chewing_cand_TotalPage(ctx);
            if (currentPage == totalPage - 1) {
                chewing_handle_Down(ctx);
            } else {
                chewing_handle_PageDown(ctx);
            }
        }

        if (chewing_keystroke_CheckAbsorb(ctx)) {
            fillCandidate();
            engine_->updatePreedit(ic_);
            ic_->updatePreedit();
            ic_->updateUserInterface(UserInterfaceComponent::InputPanel);
        }
    }

    ChewingEngine *engine_;
    InputContext *ic_;
    std::vector<std::unique_ptr<CandidateWord>> candidateWords_;
    std::vector<Text> labels_;
    int cursor_ = 0;
};

// type bopomofo symbols (UTF-32 code points) back into libchewing
void typeSymbols(ChewingContext *ctx, const std::vector<uint32_t> &symbols) {
    for (uint32_t cp : symbols) {
        for (int k = 32; k < 127; k++) {
            if (zhuyin::symbolOfKey(static_cast<char>(k)) == cp) {
                chewing_handle_Default(ctx, k);
                break;
            }
        }
    }
}

// libchewing drops the pending bopomofo when the candidate window is opened
// and closed again, so it is remembered by the engine and typed back here.
void closeCandidateRestoreZuin(ChewingContext *ctx, std::string &pending,
                               bool &cursorAtEnd) {
    if (chewing_cand_TotalPage(ctx) > 0) {
        chewing_cand_close(ctx);
        // opening the candidate window moves the cursor to the start of the
        // phrase; put it back to the end so new input is appended
        if (cursorAtEnd) {
            chewing_handle_End(ctx);
        }
    }
    cursorAtEnd = false;
    if (!pending.empty() && chewing_bopomofo_Check(ctx) == 0) {
        for (uint32_t cp : zhuyin::decode(pending)) {
            for (int k = 32; k < 127; k++) {
                if (zhuyin::symbolOfKey(static_cast<char>(k)) == cp) {
                    chewing_handle_Default(ctx, k);
                    break;
                }
            }
        }
    }
    pending.clear();
}

void logger(void * /*context*/, int /*level*/, const char *fmt, ...) {
    if (!chewing_log().checkLogLevel(Debug)) {
        return;
    }
    std::va_list argp;
    va_start(argp, fmt);
    char onechar[1];
    int len = std::vsnprintf(onechar, 1, fmt, argp);
    va_end(argp);
    if (len < 1) {
        return;
    }
    std::vector<char> buf;
    buf.resize(len + 1);
    buf.back() = 0;
    va_start(argp, fmt);
    std::vsnprintf(buf.data(), len, fmt, argp);
    va_end(argp);
    CHEWING_DEBUG() << buf.data();
}

} // namespace

ChewingContext *getChewingContext(const char *userPath) {
    const auto &sp = StandardPaths::global();
    std::filesystem::path dictData =
        sp.locate(StandardPathsType::Data, "libchewing/tsi.dat");
    if (!dictData.empty()) {
        std::string sysPath = dictData.parent_path().string();
        return chewing_new2(sysPath.c_str(), userPath, nullptr, nullptr);
    }
    return chewing_new();
}

ChewingEngine::ChewingEngine(Instance *instance)
    : instance_(instance), context_(getChewingContext(nullptr)) {
    chewing_set_maxChiSymbolLen(context_.get(), CHEWING_MAX_LEN);
    chewing_set_logger(context_.get(), logger, nullptr);
    reloadConfig();
}

ChewingEngine::~ChewingEngine() = default;

void ChewingEngine::reloadConfig() {
    readAsIni(config_, "conf/chewing.conf");
    populateConfig();
}

void ChewingEngine::populateConfig() {
    ChewingContext *ctx = context_.get();

    CHEWING_DEBUG() << "Set layout to: "
                    << builtin_keymaps[static_cast<int>(*config_.Layout)];
    chewing_set_KBType(
        ctx,
        chewing_KBStr2Num(builtin_keymaps[static_cast<int>(*config_.Layout)]));

    chewing_set_ChiEngMode(ctx, CHINESE_MODE);

    int selkey[10];
    for (size_t i = 0; i < 10; i++) {
        selkey[i] = static_cast<unsigned char>(
            builtin_selectkeys[static_cast<int>(*config_.SelectionKey)][i]);
    }

    chewing_set_selKey(ctx, selkey, 10);
    chewing_set_candPerPage(ctx, *config_.PageSize);
    chewing_set_addPhraseDirection(ctx, *config_.AddPhraseForward ? 0 : 1);
    // touch keyboard: candidates always are the phrases starting at the cursor
    chewing_set_phraseChoiceRearward(
        ctx, *config_.AutoOpenCandidate ? 0 : (*config_.ChoiceBackward ? 1 : 0));
    chewing_set_autoShiftCur(ctx, *config_.AutoShiftCursor ? 1 : 0);
    chewing_set_spaceAsSelection(ctx, *config_.SpaceAsSelection ? 1 : 0);
    chewing_set_escCleanAllBuf(ctx, 1);
}

void ChewingEngine::reset(const InputMethodEntry & /*entry*/,
                          InputContextEvent &event) {
    doReset(event);
}

void ChewingEngine::doReset(InputContextEvent &event) {
    ChewingContext *ctx = context_.get();
    candPos_ = 0;
    chewing_cand_close(ctx);
    pendingZuin_.clear();
    provisional_.clear();
    cursorAtEnd_ = false;
    chewing_clean_preedit_buf(ctx);
    chewing_clean_bopomofo_buf(ctx);
    chewing_Reset(ctx);
    updateUI(event.inputContext());
}

// Tone-less typing: after every bopomofo key the unfinished syllable is closed
// right away (as if space = first tone was pressed), so the converted text is
// always up to date. The syllable is remembered in provisional_; if the next
// key still belongs to it, the character is removed again and the syllable is
// typed back before the key is handled.
void ChewingEngine::completeProvisional(InputContext *ic) {
    ChewingContext *ctx = context_.get();
    provisional_.clear();
    std::string z = safeChewing_bopomofo_String(ctx);
    if (z.empty()) {
        return;
    }
    int before = chewing_buffer_Len(ctx);
    chewing_handle_Space(ctx);
    // when the buffer overflows libchewing commits its oldest characters
    int committedChars = 0;
    takeCommit(ctx, ic, &committedChars);
    if (chewing_cand_TotalPage(ctx) > 0) {
        chewing_cand_close(ctx);
    }
    if (chewing_bopomofo_Check(ctx) == 0 &&
        chewing_buffer_Len(ctx) == before + 1 - committedChars) {
        provisional_ = z;
    }
}

void ChewingEngine::commitBuffer(InputContext *ic) {
    ChewingContext *ctx = context_.get();
    candPos_ = 0;
    chewing_cand_close(ctx);
    pendingZuin_.clear();
    provisional_.clear();
    cursorAtEnd_ = false;
    if (chewing_bopomofo_Check(ctx)) {
        // finish the unfinished syllable (first tone) instead of dropping it
        chewing_handle_Space(ctx);
        if (chewing_cand_TotalPage(ctx) > 0) {
            chewing_cand_close(ctx);
        }
        if (chewing_bopomofo_Check(ctx)) {
            chewing_clean_bopomofo_buf(ctx);
        }
    }
    chewing_handle_Enter(ctx);
    takeCommit(ctx, ic);
    updateUI(ic);
}

// After a candidate was picked (touch keyboard): when the candidates were those
// of the first character(s), the picked phrase is committed and removed from
// the composing text, the rest stays and the next candidates start from its
// front (same flow as ZenUI). Otherwise the choice is just applied.
void ChewingEngine::afterSelect(InputContext *ic, int chars, bool front,
                                const std::string &text) {
    ChewingContext *ctx = context_.get();
    candPos_ = 0;
    pendingZuin_.clear();
    if (chewing_cand_TotalPage(ctx) > 0) {
        chewing_cand_close(ctx);
    }
    if (front && chars > 0 && !text.empty()) {
        // commit exactly the candidate that was tapped (not whatever the
        // converter made of the buffer) and drop those characters
        ic->commitString(text);
        chewing_handle_Home(ctx);
        for (int i = 0; i < chars; i++) {
            chewing_handle_Del(ctx);
        }
    } else {
        provisional_.clear();
    }
    chewing_handle_End(ctx);
    cursorAtEnd_ = false;
    if (chewing_buffer_Len(ctx) == 0 && chewing_bopomofo_Check(ctx) == 0) {
        provisional_.clear();
        chewing_Reset(ctx);
    }
    updateUI(ic);
}

// A second, throw-away context (no user dictionary) used to look up the
// characters of a syllable with another tone.
ChewingContext *ChewingEngine::auxContext() {
    if (!aux_) {
        aux_.reset(getChewingContext("/nonexistent-dir/chewing-aux.sqlite3"));
        if (aux_) {
            chewing_set_KBType(aux_.get(), chewing_KBStr2Num("KB_DEFAULT"));
            chewing_set_ChiEngMode(aux_.get(), CHINESE_MODE);
            chewing_set_maxChiSymbolLen(aux_.get(), CHEWING_MAX_LEN);
            chewing_set_phraseChoiceRearward(aux_.get(), 0);
        }
    }
    return aux_.get();
}

// split a UTF-8 string into its characters
static std::vector<std::string> splitChars(const char *s) {
    std::vector<std::string> out;
    while (s && *s) {
        const unsigned char lead = static_cast<unsigned char>(*s);
        size_t len = lead < 0x80 ? 1 : lead < 0xE0 ? 2 : lead < 0xF0 ? 3 : 4;
        out.emplace_back(s, strnlen(s, len));
        s += out.back().size();
    }
    return out;
}

const std::vector<std::string> &
ChewingEngine::toneChars(const std::string &syllable) {
    auto it = toneCache_.find(syllable);
    if (it != toneCache_.end()) {
        return it->second;
    }
    std::vector<std::string> out;
    // every character of the syllable, most frequent first (built-in table,
    // not capped)
    for (auto &ch : splitChars(zhuyin_single::lookup(syllable.c_str()))) {
        out.push_back(std::move(ch));
    }
    if (!out.empty()) {
        return toneCache_.emplace(syllable, std::move(out)).first->second;
    }
    if (ChewingContext *a = auxContext()) {
        chewing_Reset(a);
        typeSymbols(a, zhuyin::decode(syllable));
        if (chewing_bopomofo_Check(a)) {
            chewing_handle_Space(a); // no tone typed = first tone
        }
        if (chewing_buffer_Len(a) == 1 && chewing_bopomofo_Check(a) == 0) {
            // the character libchewing itself would pick is not always part
            // of its candidate list: add it first
            {
                std::string best = chewing_buffer_String_static(a);
                if (utf8::lengthValidated(best) == 1 &&
                    std::find(out.begin(), out.end(), best) == out.end()) {
                    out.push_back(std::move(best));
                }
            }
            chewing_handle_Home(a);
            chewing_cand_open(a);
            const int total = chewing_cand_TotalChoice(a);
            for (int i = 0; i < total && i < 300 && out.size() < 12; i++) {
                std::string str = chewing_cand_string_by_index_static(a, i);
                if (utf8::lengthValidated(str) == 1 &&
                    std::find(out.begin(), out.end(), str) == out.end()) {
                    out.push_back(std::move(str));
                }
            }
            chewing_cand_close(a);
        }
        chewing_Reset(a);
    }
    return toneCache_.emplace(syllable, std::move(out)).first->second;
}

const std::vector<std::string> &
ChewingEngine::phraseCandidates(const std::vector<std::string> &syllables) {
    std::string key;
    for (const auto &s : syllables) {
        key += s;
        key += '|';
    }
    auto it = phraseCache_.find(key);
    if (it != phraseCache_.end()) {
        return it->second;
    }
    if (phraseCache_.size() > 400) {
        phraseCache_.clear();
    }
    std::vector<std::string> out;
    if (ChewingContext *a = auxContext()) {
        chewing_Reset(a);
        for (const auto &s : syllables) {
            typeSymbols(a, zhuyin::decode(s));
            if (chewing_bopomofo_Check(a)) {
                chewing_handle_Space(a); // no tone typed = first tone
            }
        }
        if (chewing_buffer_Len(a) == static_cast<int>(syllables.size()) &&
            chewing_bopomofo_Check(a) == 0) {
            // the conversion libchewing itself would pick may be missing from
            // its candidate list: add it first
            {
                std::string best = chewing_buffer_String_static(a);
                auto n = utf8::lengthValidated(best);
                if (n != utf8::INVALID_LENGTH && n >= 2) {
                    out.push_back(std::move(best));
                }
            }
            chewing_handle_Home(a);
            chewing_cand_open(a);
            const int total = chewing_cand_TotalChoice(a);
            for (int i = 0; i < total && i < 300 && out.size() < 8; i++) {
                std::string str = chewing_cand_string_by_index_static(a, i);
                auto n = utf8::lengthValidated(str);
                if (n != utf8::INVALID_LENGTH && n >= 2 &&
                    std::find(out.begin(), out.end(), str) == out.end()) {
                    out.push_back(std::move(str));
                }
            }
            chewing_cand_close(a);
        }
        chewing_Reset(a);
    }
    return phraseCache_.emplace(key, std::move(out)).first->second;
}

// (character, bopomofo with tone) of the other tones, most common first
std::vector<std::pair<std::string, std::string>>
ChewingEngine::toneCandidates(const std::string &syllable) {
    static const char *const marks[] = {"", "ˇ", "ˋ", "ˊ", "˙"};
    std::vector<std::pair<std::string, std::string>> out;
    // all tones merged, most frequent first (built-in table)
    for (auto &ch : splitChars(zhuyin_single::lookup((syllable + "*").c_str()))) {
        out.emplace_back(std::move(ch), syllable);
    }
    if (!out.empty()) {
        // the table holds every character of every tone: nothing to add
        return out;
    }
    std::vector<std::string> syls;
    std::vector<const std::vector<std::string> *> lists;
    for (const char *m : marks) {
        syls.push_back(syllable + m);
    }
    for (const auto &sy : syls) {
        lists.push_back(&toneChars(sy));
    }
    for (size_t r = 0; r < 6; r++) {
        for (size_t i = 0; i < syls.size(); i++) {
            if (r < lists[i]->size()) {
                out.emplace_back((*lists[i])[r], syls[i]);
            }
        }
    }
    return out;
}

// Replace the character at the candidate position by `ch`, a character of
// `syllable` (bopomofo with a tone), then continue like a normal selection.
void ChewingEngine::selectToneChar(InputContext *ic, const std::string &ch,
                                   const std::string &syllable) {
    (void)syllable;
    // the candidate is a character of the first syllable: commit exactly that
    // character and drop the first syllable from the buffer
    afterSelect(ic, 1, candidateAtFront(), ch);
}

// Commit the bopomofo of the first `chars` characters as text and remove them.
void ChewingEngine::commitZhuyin(InputContext *ic, int chars) {
    ChewingContext *ctx = context_.get();
    candPos_ = 0;
    if (chewing_cand_TotalPage(ctx) > 0) {
        chewing_cand_close(ctx);
    }
    pendingZuin_.clear();
    provisional_.clear();
    cursorAtEnd_ = false;
    auto items = bufferItems(ctx);
    const size_t n = std::min<size_t>(chars < 0 ? 0 : chars, items.size());
    std::string out;
    for (size_t i = 0; i < n; i++) {
        out += items[i].display();
    }
    if (!out.empty()) {
        ic->commitString(out);
    }
    chewing_handle_Home(ctx);
    for (size_t i = 0; i < n; i++) {
        chewing_handle_Del(ctx);
    }
    chewing_handle_End(ctx);
    if (chewing_buffer_Len(ctx) == 0 && chewing_bopomofo_Check(ctx) == 0) {
        chewing_Reset(ctx);
    }
    updateUI(ic);
}

// Commit everything typed so far as bopomofo text (converted characters that
// were already picked are not part of the buffer any more).
void ChewingEngine::commitAllZhuyin(InputContext *ic) {
    ChewingContext *ctx = context_.get();
    std::string zuin = safeChewing_bopomofo_String(ctx);
    if (zuin.empty()) {
        zuin = pendingZuin_;
    }
    if (chewing_cand_TotalPage(ctx) > 0) {
        chewing_cand_close(ctx);
    }
    std::string out;
    for (const auto &it : bufferItems(ctx)) {
        out += it.display();
    }
    out += zuin;
    if (!out.empty()) {
        ic->commitString(out);
    }
    pendingZuin_.clear();
    provisional_.clear();
    candPos_ = 0;
    cursorAtEnd_ = false;
    chewing_clean_bopomofo_buf(ctx);
    chewing_clean_preedit_buf(ctx);
    chewing_Reset(ctx);
    updateUI(ic);
}

void ChewingEngine::save() {}

void ChewingEngine::activate(const InputMethodEntry & /*entry*/,
                             InputContextEvent &event) {
    // Request chttrans.
    // Fullwidth is not required for chewing.
    chttrans();
    auto *inputContext = event.inputContext();
    if (auto *action =
            instance_->userInterfaceManager().lookupAction("chttrans")) {
        inputContext->statusArea().addAction(StatusGroup::InputMethod, action);
    }
    auto *ic = event.inputContext();
    if (!ic_.isNull() && ic_.get() != ic) {
        doReset(event);
    }
    ic_ = ic->watch();
}

void ChewingEngine::deactivate(const InputMethodEntry &entry,
                               InputContextEvent &event) {
    if (event.type() == EventType::InputContextSwitchInputMethod) {
        flushBuffer(event);
    } else {
        reset(entry, event);
    }
}

bool ChewingEngine::handleCandidateKeyEvent(const KeyEvent &keyEvent) const {
    auto *ic = keyEvent.inputContext();
    auto candidateList = std::dynamic_pointer_cast<ChewingCandidateList>(
        ic->inputPanel().candidateList());
    if (!candidateList) {
        return false;
    }

    const KeyList keypadKeys{Key{FcitxKey_KP_1}, Key{FcitxKey_KP_2},
                             Key{FcitxKey_KP_3}, Key{FcitxKey_KP_4},
                             Key{FcitxKey_KP_5}, Key{FcitxKey_KP_6},
                             Key{FcitxKey_KP_7}, Key{FcitxKey_KP_8},
                             Key{FcitxKey_KP_9}, Key{FcitxKey_KP_0}};
    if (*config_.UseKeypadAsSelectionKey) {
        if (int index = keyEvent.key().keyListIndex(keypadKeys);
            index >= 0 && index < candidateList->size()) {
            candidateList->candidate(index).select(ic);
            return true;
        }
    }

    if (!*config_.selectCandidateWithArrowKey) {
        return false;
    }

    if (keyEvent.key().check(FcitxKey_Right)) {
        if (*config_.CandidateLayout == ChewingCandidateLayout::Horizontal) {
            candidateList->nextCandidate();
        } else {
            candidateList->next();
        }
        return true;
    }
    if (keyEvent.key().check(FcitxKey_Left)) {
        if (*config_.CandidateLayout == ChewingCandidateLayout::Horizontal) {
            candidateList->prevCandidate();
        } else {
            candidateList->prev();
        }
        return true;
    }
    if (keyEvent.key().check(FcitxKey_Up)) {
        if (*config_.CandidateLayout == ChewingCandidateLayout::Horizontal) {
            candidateList->prev();
        } else {
            candidateList->prevCandidate();
        }
        return true;
    }
    if (keyEvent.key().check(FcitxKey_Down)) {
        if (*config_.CandidateLayout == ChewingCandidateLayout::Horizontal) {
            candidateList->next();
        } else {
            candidateList->nextCandidate();
        }
        return true;
    }
    if ((keyEvent.key().check(FcitxKey_Return) ||
         keyEvent.key().check(FcitxKey_KP_Enter))) {
        if (int index = candidateList->cursorIndex();
            index >= 0 && index < candidateList->size()) {
            candidateList->candidate(index).select(ic);
        }
        return true;
    }
    if (keyEvent.key().check(FcitxKey_space)) {
        candidateList->next();
        return true;
    }
    return false;
}

void ChewingEngine::keyEvent(const InputMethodEntry &entry,
                             KeyEvent &keyEvent) {
    if (keyEvent.isRelease()) {
        return;
    }
    auto *ctx = context_.get();
    auto *ic = keyEvent.inputContext();

    chewing_set_easySymbolInput(ctx, 0);
    CHEWING_DEBUG() << "KeyEvent: " << keyEvent.key().toString();

    // Private key from the composing strip (0x100E001 + n): tapping the strip
    // commits the typed bopomofo itself as text.
    {
        const auto symValue = static_cast<uint32_t>(keyEvent.key().sym());
        if (symValue > 0x100E000 && symValue <= 0x100E000 + 0x400) {
            keyEvent.filterAndAccept();
            commitAllZhuyin(ic);
            return;
        }
    }

    // Touch keyboard: the candidate list is always open (see updateUI), and it is
    // only used by tapping. Close it, so libchewing handles the key as normal
    // typing; updateUI() opens it again afterwards.
    candPos_ = 0;
    if (*config_.AutoOpenCandidate) {
        closeCandidateRestoreZuin(ctx, pendingZuin_, cursorAtEnd_);
    } else if (handleCandidateKeyEvent(keyEvent)) {
        keyEvent.filterAndAccept();
        return;
    }

    const bool immediateConversion =
        *config_.AutoSyllableBreak && *config_.Layout == ChewingLayout::Default;
    // any key except typing and backspace invalidates the provisional syllable
    if (!keyEvent.key().check(FcitxKey_space) && !keyEvent.key().isSimple() &&
        !keyEvent.key().check(FcitxKey_BackSpace)) {
        provisional_.clear();
    }
    // Backspace removes the last typed bopomofo symbol, not the whole character
    if (immediateConversion && !provisional_.empty() &&
        keyEvent.key().check(FcitxKey_BackSpace)) {
        chewing_handle_Backspace(ctx);
        auto symbols = zhuyin::decode(provisional_);
        provisional_.clear();
        if (!symbols.empty()) {
            symbols.pop_back();
        }
        typeSymbols(ctx, symbols);
        completeProvisional(ic);
        takeCommit(ctx, ic);
        if (chewing_buffer_Check(ctx) == 0 &&
            chewing_bopomofo_Check(ctx) == 0) {
            keyEvent.filterAndAccept();
            reset(entry, keyEvent);
            return;
        }
        keyEvent.filterAndAccept();
        updateUI(ic);
        return;
    }
    // Backspace on a finished syllable at the end (typed tone, or accepted with
    // space) removes only its last bopomofo symbol: tone, then final, ...
    if (immediateConversion && provisional_.empty() &&
        keyEvent.key().check(FcitxKey_BackSpace) &&
        chewing_bopomofo_Check(ctx) == 0 && chewing_buffer_Len(ctx) > 0 &&
        chewing_cursor_Current(ctx) >= chewing_buffer_Len(ctx)) {
        auto items = bufferItems(ctx);
        if (!items.empty() && items.back().phone) {
            auto symbols = zhuyin::decode(phoneToZhuyin(items.back().phone));
            if (!symbols.empty()) {
                symbols.pop_back();
                chewing_handle_Backspace(ctx);
                typeSymbols(ctx, symbols);
                completeProvisional(ic);
                takeCommit(ctx, ic);
                keyEvent.filterAndAccept();
                if (chewing_buffer_Check(ctx) == 0 &&
                    chewing_bopomofo_Check(ctx) == 0) {
                    reset(entry, keyEvent);
                    return;
                }
                updateUI(ic);
                return;
            }
        }
    }
    // Space after a provisional syllable simply accepts it
    if (immediateConversion && !provisional_.empty() &&
        keyEvent.key().check(FcitxKey_space)) {
        provisional_.clear();
        keyEvent.filterAndAccept();
        updateUI(ic);
        return;
    }

    int chewingReturnValue = 0;
    if (keyEvent.key().check(FcitxKey_space)) {
        chewingReturnValue = chewing_handle_Space(ctx);
    } else if (keyEvent.key().check(FcitxKey_Tab)) {
        chewingReturnValue = chewing_handle_Tab(ctx);
    } else if (keyEvent.key().isSimple()) {
        if (keyEvent.rawKey().states().test(KeyState::Shift)) {
            chewing_set_easySymbolInput(ctx, *config_.EasySymbolInput ? 1 : 0);
        }
        int scan_code = keyEvent.key().sym() & 0xff;
        if (*config_.Layout == ChewingLayout::HanYuPinYin) {
            auto zuin = safeChewing_bopomofo_String(ctx);
            // Workaround a bug in libchewing fixed in 2017 but never has
            // stable release.
            if (zuin.size() >= 9) {
                keyEvent.filterAndAccept();
                return;
            }
        }
        // length cap: further input is blocked until the user selects/commits
        if (immediateConversion &&
            chewing_buffer_Len(ctx) >= MAX_COMPOSE_LEN) {
            const bool extendsSyllable =
                !provisional_.empty() &&
                !zhuyin::needSyllableBreak(provisional_,
                                           static_cast<char>(scan_code));
            if (!extendsSyllable) {
                chewing_set_easySymbolInput(ctx, 0);
                keyEvent.filterAndAccept();
                updateUI(ic);
                return;
            }
        }
        // tone-less typing: close the current syllable (space = first tone)
        // when the new key can not belong to it
        if (immediateConversion && !provisional_.empty()) {
            if (zhuyin::needSyllableBreak(provisional_,
                                          static_cast<char>(scan_code))) {
                // the new key starts a new syllable, keep the converted one
                provisional_.clear();
            } else {
                // the key still belongs to the syllable: take the character
                // back and type the syllable again, then the new key
                if (chewing_cand_TotalPage(ctx) > 0) {
                    chewing_cand_close(ctx);
                }
                chewing_handle_Backspace(ctx);
                auto symbols = zhuyin::decode(provisional_);
                provisional_.clear();
                typeSymbols(ctx, symbols);
            }
        } else if (immediateConversion &&
                   zhuyin::needSyllableBreak(safeChewing_bopomofo_String(ctx),
                                             static_cast<char>(scan_code))) {
            chewing_handle_Space(ctx);
            takeCommit(ctx, ic);
        }
        // Space may have opened the candidate window; in that state libchewing
        // ignores the next bopomofo key, so make sure it is closed
        if (chewing_cand_TotalPage(ctx) > 0) {
            chewing_cand_close(ctx);
        }
        pendingZuin_.clear();
        chewingReturnValue = chewing_handle_Default(ctx, scan_code);
        chewing_set_easySymbolInput(ctx, 0);
        if (immediateConversion && !chewing_keystroke_CheckIgnore(ctx)) {
            takeCommit(ctx, ic);
            completeProvisional(ic);
            takeCommit(ctx, ic);
            keyEvent.filterAndAccept();
            updateUI(ic);
            return;
        }
    } else if (keyEvent.key().check(FcitxKey_BackSpace)) {
        if ((chewing_buffer_Check(ctx)) == 0 &&
            (chewing_bopomofo_Check(ctx) == 0)) {
            return;
        }
        chewingReturnValue = chewing_handle_Backspace(ctx);
        if ((chewing_buffer_Check(ctx)) == 0 &&
            (chewing_bopomofo_Check(ctx) == 0)) {
            keyEvent.filterAndAccept();
            reset(entry, keyEvent);
            return;
        }
    } else if (keyEvent.key().check(FcitxKey_Escape)) {
        chewingReturnValue = chewing_handle_Esc(ctx);
    } else if (keyEvent.key().check(FcitxKey_Delete)) {
        if ((chewing_buffer_Check(ctx)) == 0 &&
            (chewing_bopomofo_Check(ctx) == 0)) {
            return;
        }
        chewingReturnValue = chewing_handle_Del(ctx);
        if ((chewing_buffer_Check(ctx)) == 0 &&
            (chewing_bopomofo_Check(ctx) == 0)) {
            keyEvent.filterAndAccept();
            reset(entry, keyEvent);
            return;
        }
    } else if (keyEvent.key().check(FcitxKey_Up)) {
        chewingReturnValue = chewing_handle_Up(ctx);
    } else if (keyEvent.key().check(FcitxKey_Down)) {
        chewingReturnValue = chewing_handle_Down(ctx);
    } else if (keyEvent.key().check(FcitxKey_Page_Down)) {
        chewingReturnValue = chewing_handle_PageDown(ctx);
    } else if (keyEvent.key().check(FcitxKey_Page_Up)) {
        chewingReturnValue = chewing_handle_PageUp(ctx);
    } else if (keyEvent.key().check(FcitxKey_Right)) {
        chewingReturnValue = chewing_handle_Right(ctx);
    } else if (keyEvent.key().check(FcitxKey_Left)) {
        chewingReturnValue = chewing_handle_Left(ctx);
    } else if (keyEvent.key().check(FcitxKey_Home)) {
        chewingReturnValue = chewing_handle_Home(ctx);
    } else if (keyEvent.key().check(FcitxKey_End)) {
        chewingReturnValue = chewing_handle_End(ctx);
    } else if (keyEvent.key().check(FcitxKey_space, KeyState::Shift)) {
        chewingReturnValue = chewing_handle_ShiftSpace(ctx);
    } else if (keyEvent.key().check(FcitxKey_Left, KeyState::Shift)) {
        chewingReturnValue = chewing_handle_ShiftLeft(ctx);
    } else if (keyEvent.key().check(FcitxKey_Right, KeyState::Shift)) {
        chewingReturnValue = chewing_handle_ShiftRight(ctx);
    } else if ((keyEvent.key().check(FcitxKey_Return) ||
                keyEvent.key().check(FcitxKey_KP_Enter))) {
        provisional_.clear();
        if (chewing_bopomofo_Check(ctx)) {
            // finish the unfinished syllable instead of losing it
            chewing_handle_Space(ctx);
            if (chewing_cand_TotalPage(ctx) > 0) {
                chewing_cand_close(ctx);
            }
            if (chewing_bopomofo_Check(ctx)) {
                chewing_clean_bopomofo_buf(ctx);
            }
        }
        chewingReturnValue = chewing_handle_Enter(ctx);
    } else if (keyEvent.key().states() == KeyState::Ctrl &&
               Key(keyEvent.key().sym()).isDigit()) {
        chewingReturnValue = chewing_handle_CtrlNum(ctx, keyEvent.key().sym());
    } else {
        // to do: more chewing_handle
        updateUI(ic);
        return;
    }

    CHEWING_DEBUG() << "Chewing return value: " << chewingReturnValue;
    if (chewing_keystroke_CheckIgnore(ctx)) {
        CHEWING_DEBUG() << "Keystroke ignored";
        updateUI(ic);
        return;
    }
    if (chewing_keystroke_CheckAbsorb(ctx)) {
        CHEWING_DEBUG() << "Keystroke absorbed";
        keyEvent.filterAndAccept();
    }
    if (takeCommit(ctx, ic)) {
        keyEvent.filterAndAccept();
    }
    updateUI(ic);
}

void ChewingEngine::filterKey(const InputMethodEntry & /*entry*/,
                              KeyEvent &keyEvent) {
    if (keyEvent.isRelease()) {
        return;
    }
    auto *ic = keyEvent.inputContext();
    if (ic->inputPanel().candidateList() &&
        (keyEvent.key().isSimple() || keyEvent.key().isCursorMove() ||
         keyEvent.key().check(FcitxKey_space, KeyState::Shift) ||
         keyEvent.key().check(FcitxKey_Tab) ||
         keyEvent.key().check(FcitxKey_Return, KeyState::Shift))) {
        keyEvent.filterAndAccept();
        return;
    }

    if (!ic->inputPanel().candidateList()) {
        // Check if this key will produce something, if so, flush
        if (!keyEvent.key().hasModifier() &&
            Key::keySymToUnicode(keyEvent.key().sym())) {
            flushBuffer(keyEvent);
        }
    }
}

void ChewingEngine::updatePreeditImpl(InputContext *ic) {
    ic->inputPanel().setClientPreedit(Text());
    ic->inputPanel().setPreedit(Text());
    ic->inputPanel().setAuxDown(Text());

    ChewingContext *ctx = context_.get();
    std::string buffer = safeChewing_buffer_String(ctx);
    std::string_view text = buffer;
    std::string zuin = safeChewing_bopomofo_String(ctx);
    if (zuin.empty() && !pendingZuin_.empty()) {
        zuin = pendingZuin_;
    }
    const bool candOpen = chewing_cand_TotalPage(ctx) > 0;

    CHEWING_DEBUG() << "Text: " << text << " Zuin: " << zuin;

    /* there is nothing */
    if (zuin.empty() && text.empty()) {
        return;
    }

    auto len = utf8::lengthValidated(text);
    if (len == utf8::INVALID_LENGTH) {
        return;
    }
    // composing text is shown only in the keyboard's own bar (PreeditUi / strip),
    // never inline in the app window
    const bool useClientPreedit = false;
    const auto format =
        useClientPreedit ? TextFormatFlag::Underline : TextFormatFlag::NoFlag;
    Text preedit;

    // While the candidate window is open libchewing moves its cursor to the
    // start of the selected phrase; use the cursor from before it was opened.
    int cur = candOpen ? savedCursor_ : chewing_cursor_Current(ctx);
    size_t zuinAt = len;
    if (cur >= 0 && static_cast<size_t>(cur) < len) {
        zuinAt = cur;
    }
    // the character whose candidates are shown
    int hl = -1;
    if (candOpen && len > 0) {
        hl = static_cast<size_t>(candPos_) < len ? candPos_ : 0;
        if (hl < 0) {
            hl = 0;
        }
    }
    // what is shown for every character: its bopomofo (touch keyboard) or itself
    std::vector<std::string> disp;
    if (*config_.AutoOpenCandidate) {
        for (const auto &it : bufferItems(ctx)) {
            disp.push_back(it.display());
        }
    }
    if (disp.size() != len) {
        disp.clear();
        for (size_t i = 0; i < len; i++) {
            size_t b0 = utf8::ncharByteLength(text.begin(), i);
            size_t b1 = utf8::ncharByteLength(text.begin(), i + 1);
            disp.emplace_back(text.substr(b0, b1 - b0));
        }
    }
    auto charBytes = [&](size_t from, size_t count) {
        std::string out;
        for (size_t i = from; i < from + count && i < disp.size(); i++) {
            out += disp[i];
        }
        return out;
    };
    preedit.setCursor(static_cast<int>(charBytes(0, zuinAt).size()));
    // text before / after the zuin, with the selected character highlighted
    auto appendRange = [&](size_t from, size_t to) {
        size_t i = from;
        while (i < to) {
            if (hl >= 0 && static_cast<size_t>(hl) >= from &&
                static_cast<size_t>(hl) < to) {
                if (i < static_cast<size_t>(hl)) {
                    preedit.append(charBytes(i, hl - i), format);
                    i = hl;
                    continue;
                }
                if (i == static_cast<size_t>(hl)) {
                    preedit.append(charBytes(i, 1),
                                   {TextFormatFlag::HighLight, format});
                    i++;
                    continue;
                }
            }
            preedit.append(charBytes(i, to - i), format);
            i = to;
        }
    };
    appendRange(0, zuinAt);
    preedit.append(std::move(zuin), {TextFormatFlag::HighLight, format});
    appendRange(zuinAt, len);

    if (auto aux = safeChewing_aux_String(ctx); !aux.empty()) {
        ic->inputPanel().setAuxDown(Text(std::move(aux)));
    }

    if (useClientPreedit) {
        ic->inputPanel().setClientPreedit(preedit);
    } else {
        ic->inputPanel().setPreedit(preedit);
    }
}

void ChewingEngine::updatePreedit(InputContext *ic) {
    updatePreeditImpl(ic);
    ic->updatePreedit();
}

void ChewingEngine::updateUI(InputContext *ic) {
    CHEWING_DEBUG() << "updateUI";
    // keep the candidate list open while there is something to convert
    if (*config_.AutoOpenCandidate) {
        auto *ctx = context_.get();
        if (chewing_buffer_Check(ctx) && chewing_cand_TotalPage(ctx) == 0) {
            pendingZuin_ = safeChewing_bopomofo_String(ctx);
            // the real cursor always stays at the end (typing / backspace);
            // only the candidates move to character candPos_ (0 = first)
            const int blen = chewing_buffer_Len(ctx);
            savedCursor_ = blen;
            if (candPos_ >= blen) {
                candPos_ = blen - 1;
            }
            if (candPos_ < 0) {
                candPos_ = 0;
            }
            cursorAtEnd_ = true;
            chewing_handle_Home(ctx);
            for (int i = 0; i < candPos_; i++) {
                chewing_handle_Right(ctx);
            }
            chewing_cand_open(ctx);
        } else if (chewing_cand_TotalPage(ctx) == 0) {
            pendingZuin_.clear();
        }
    }
    // clean up window asap
    ic->inputPanel().reset();
    ic->inputPanel().setCandidateList(
        std::make_unique<ChewingCandidateList>(this, ic));
    if (ic->inputPanel().candidateList()->empty()) {
        ic->inputPanel().setCandidateList(nullptr);
    }

    updatePreedit(ic);
    ic->updateUserInterface(UserInterfaceComponent::InputPanel);
}

void ChewingEngine::flushBuffer(InputContextEvent &event) {
    auto *ctx = context_.get();
    std::string text;
    if (*config_.switchInputMethodBehavior ==
            SwitchInputMethodBehavior::CommitPreedit ||
        *config_.switchInputMethodBehavior ==
            SwitchInputMethodBehavior::CommitDefault) {
        chewing_cand_close(ctx);
        if (chewing_buffer_Check(ctx)) {
            // When not success, chewing_commit_preedit_buf will not change the
            // output value. while chewing_handle_* will always update button
            // result.
            if (chewing_commit_preedit_buf(ctx) == 0) {
                text.append(safeChewing_commit_String(ctx));
            }
        }
    }

    if (*config_.switchInputMethodBehavior ==
        SwitchInputMethodBehavior::CommitPreedit) {
        text.append(safeChewing_buffer_String(ctx));
        text.append(safeChewing_bopomofo_String(ctx));
    }
    if (!text.empty()) {
        event.inputContext()->commitString(text);
    }
    doReset(event);
}

} // namespace fcitx

FCITX_ADDON_FACTORY_V2(chewing, fcitx::ChewingEngineFactory);
