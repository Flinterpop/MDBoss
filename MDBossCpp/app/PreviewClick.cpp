#include "PreviewClick.h"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdlib>
#include <vector>

namespace mdboss {
namespace {

constexpr char kFieldSeparator = '\x1f';
constexpr std::size_t kFieldCount = 4;
// The page sends at most 160 UTF-16 units of context a side, which is at
// most three bytes each; anything longer did not come from the template.
constexpr std::size_t kMaxContextBytes = 1024;
constexpr std::size_t kMaxWordBytes = 256;
constexpr std::size_t kMaxRatioBytes = 16;
// A source longer than this many words is searched only that far.
constexpr std::size_t kMaxSourceWords = 2000000;
// Neighbours compared on each side of a candidate, and how far from the
// candidate a neighbour may be found (markup adds words of its own: a link's
// target, an image's path).
constexpr std::size_t kContextWords = 8;
constexpr std::size_t kWindowWords = 24;
// How many of the nearest neighbours are tried when the word is missing, and
// the agreement a line found that way needs.
constexpr std::size_t kFallbackAnchors = 3;
constexpr int kMinFallbackScore = 2;

struct Decoded {
    char32_t code_point = 0;   // 0 for a byte that is not valid UTF-8
    std::size_t length = 1;
};

bool is_continuation(char ch)
{
    return (static_cast<unsigned char>(ch) & 0xC0U) == 0x80U;
}

// The character starting at `at`.  An invalid or cut-off sequence is one
// byte long and no character at all, so a scan always moves on.
Decoded decode_at(std::string_view text, std::size_t at)
{
    assert(at < text.size());
    const auto lead = static_cast<unsigned char>(text[at]);
    if (lead < 0x80U) {
        return {static_cast<char32_t>(lead), 1};
    }
    std::size_t length = 0;
    char32_t value = 0;
    if ((lead & 0xE0U) == 0xC0U) {
        length = 2;
        value = lead & 0x1FU;
    } else if ((lead & 0xF0U) == 0xE0U) {
        length = 3;
        value = lead & 0x0FU;
    } else if ((lead & 0xF8U) == 0xF0U) {
        length = 4;
        value = lead & 0x07U;
    } else {
        return {0, 1};
    }
    if (at + length > text.size()) {
        return {0, 1};
    }
    for (std::size_t i = 1; i < length; ++i) {
        if (!is_continuation(text[at + i])) {
            return {0, 1};
        }
        value = (value << 6) |
                (static_cast<unsigned char>(text[at + i]) & 0x3FU);
    }
    return {value, length};
}

// kPreviewWordRuleJs, applied to a code point.  Above U+FFFF the page sees
// two surrogates, which that rule takes as word characters, so those are
// words here too.
bool is_word_char(char32_t cp)
{
    if (cp < 0x80) {
        return (cp >= U'0' && cp <= U'9') || (cp >= U'A' && cp <= U'Z') ||
               (cp >= U'a' && cp <= U'z');
    }
    if (cp < 0xC0 || cp == 0xD7 || cp == 0xF7) {
        return false;
    }
    const bool general_punctuation = cp >= 0x2000 && cp <= 0x206F;
    const bool cjk_punctuation = cp >= 0x3000 && cp <= 0x303F;
    return !general_punctuation && !cjk_punctuation;
}

struct Token {
    std::size_t offset = 0;
    std::size_t length = 0;
};

// Every word of `text`, in order, up to `max_tokens`.
std::vector<Token> tokenize(std::string_view text, std::size_t max_tokens)
{
    assert(max_tokens > 0);
    std::vector<Token> tokens;
    constexpr std::size_t kNone = static_cast<std::size_t>(-1);
    std::size_t start = kNone;
    std::size_t at = 0;
    while (at < text.size() && tokens.size() < max_tokens) {
        const Decoded ch = decode_at(text, at);
        assert(ch.length >= 1 && at + ch.length <= text.size());
        if (is_word_char(ch.code_point)) {
            if (start == kNone) {
                start = at;
            }
        } else if (start != kNone) {
            tokens.push_back({start, at - start});
            start = kNone;
        }
        at += ch.length;
    }
    if (start != kNone && tokens.size() < max_tokens) {
        tokens.push_back({start, at - start});
    }
    return tokens;
}

std::string_view text_of(std::string_view text, const Token& token)
{
    assert(token.offset + token.length <= text.size());
    return text.substr(token.offset, token.length);
}

using Words = std::vector<std::string_view>;

// The click's context as words, nearest to the clicked word first.
Words nearest_first(std::string_view context, bool reading_backwards)
{
    const std::vector<Token> tokens = tokenize(context, kMaxContextBytes);
    Words words;
    const std::size_t count = std::min(tokens.size(), kContextWords);
    for (std::size_t i = 0; i < count; ++i) {
        const std::size_t index =
            reading_backwards ? tokens.size() - 1 - i : i;
        words.push_back(text_of(context, tokens[index]));
    }
    assert(words.size() <= kContextWords);
    return words;
}

// The source as words, and the two contexts of one click.
struct Search {
    std::string_view source;
    const std::vector<Token>* tokens = nullptr;
};

// How well the words on one side of the candidate agree with `context`.
// Each context word is looked for in order, further and further from the
// candidate; one found right where it is expected counts double.
int side_score(const Search& search, std::size_t candidate,
               const Words& context, bool backwards)
{
    assert(search.tokens != nullptr && candidate < search.tokens->size());
    const std::vector<Token>& tokens = *search.tokens;
    const std::size_t available =
        backwards ? candidate : tokens.size() - 1 - candidate;
    const std::size_t window = std::min(available, kWindowWords);
    int score = 0;
    std::size_t next = 0;   // distance - 1 of the nearest word not yet used
    for (const std::string_view wanted : context) {
        for (std::size_t k = next; k < window; ++k) {
            const std::size_t index =
                backwards ? candidate - 1 - k : candidate + 1 + k;
            if (text_of(search.source, tokens[index]) == wanted) {
                score += (k == next) ? 2 : 1;
                next = k + 1;
                break;
            }
        }
    }
    return score;
}

struct Best {
    bool found = false;
    std::size_t token = 0;
    int score = -1;
};

// The occurrence of `word` whose neighbours agree best; ties go to the one
// nearest `wanted_offset`.
Best best_occurrence(const Search& search, std::string_view word,
                     const Words& before, const Words& after,
                     double wanted_offset)
{
    assert(search.tokens != nullptr);
    const std::vector<Token>& tokens = *search.tokens;
    Best best;
    double best_distance = 0.0;
    for (std::size_t i = 0; i < tokens.size(); ++i) {
        if (text_of(search.source, tokens[i]) != word) {
            continue;
        }
        const int score = side_score(search, i, before, true) +
                          side_score(search, i, after, false);
        const double distance = std::fabs(
            static_cast<double>(tokens[i].offset) - wanted_offset);
        if (!best.found || score > best.score ||
            (score == best.score && distance < best_distance)) {
            best = {true, i, score};
            best_distance = distance;
        }
    }
    return best;
}

Words without_first(const Words& words, std::size_t count)
{
    assert(count <= words.size());
    return Words(words.begin() + static_cast<std::ptrdiff_t>(count),
                 words.end());
}

// The line holding `offset`, without its line ending.
SourceSpan line_span(std::string_view source, std::size_t offset)
{
    assert(offset <= source.size());
    std::size_t start = offset;
    while (start > 0 && source[start - 1] != '\n') {
        --start;
    }
    std::size_t end = offset;
    while (end < source.size() && source[end] != '\n' &&
           source[end] != '\r') {
        ++end;
    }
    return {start, end - start, true};
}

// The clicked word is not in the source: find its line from the nearest
// neighbours instead, each tried as the anchor with the rest as its context.
SourceSpan locate_by_neighbours(const Search& search, const Words& before,
                                const Words& after, double wanted_offset)
{
    Best best;
    const std::size_t tries = kFallbackAnchors;
    for (std::size_t i = 0; i < tries && !best.found; ++i) {
        if (i < before.size()) {
            const Best found =
                best_occurrence(search, before[i],
                                without_first(before, i + 1), after,
                                wanted_offset);
            if (found.found && found.score >= kMinFallbackScore) {
                best = found;
            }
        }
        if (!best.found && i < after.size()) {
            const Best found =
                best_occurrence(search, after[i], before,
                                without_first(after, i + 1), wanted_offset);
            if (found.found && found.score >= kMinFallbackScore) {
                best = found;
            }
        }
    }
    if (!best.found) {
        return {};
    }
    return line_span(search.source, (*search.tokens)[best.token].offset);
}

std::vector<std::string_view> split_fields(std::string_view payload)
{
    std::vector<std::string_view> fields;
    std::size_t start = 0;
    // One past the count is enough to know there are too many.
    while (fields.size() <= kFieldCount) {
        const std::size_t end = payload.find(kFieldSeparator, start);
        if (end == std::string_view::npos) {
            fields.push_back(payload.substr(start));
            break;
        }
        fields.push_back(payload.substr(start, end - start));
        start = end + 1;
    }
    return fields;
}

std::optional<double> parse_ratio(std::string_view field)
{
    if (field.empty() || field.size() > kMaxRatioBytes) {
        return std::nullopt;
    }
    const std::string text(field);   // strtod needs the terminator
    char* end = nullptr;
    const double value = std::strtod(text.c_str(), &end);
    if (end != text.c_str() + text.size() || !std::isfinite(value)) {
        return std::nullopt;
    }
    return std::min(1.0, std::max(0.0, value));
}

bool is_one_word(std::string_view word)
{
    if (word.empty() || word.size() > kMaxWordBytes) {
        return false;
    }
    const std::vector<Token> tokens = tokenize(word, 2);
    return tokens.size() == 1 && tokens[0].offset == 0 &&
           tokens[0].length == word.size();
}

}  // namespace

std::optional<PreviewClick> parse_preview_click(std::string_view payload)
{
    const std::vector<std::string_view> fields = split_fields(payload);
    if (fields.size() != kFieldCount) {
        return std::nullopt;
    }
    const std::optional<double> ratio = parse_ratio(fields[0]);
    if (!ratio || !is_one_word(fields[1]) ||
        fields[2].size() > kMaxContextBytes ||
        fields[3].size() > kMaxContextBytes) {
        return std::nullopt;
    }
    PreviewClick click;
    click.ratio = *ratio;
    click.word = std::string(fields[1]);
    click.before = std::string(fields[2]);
    click.after = std::string(fields[3]);
    assert(click.ratio >= 0.0 && click.ratio <= 1.0);
    assert(!click.word.empty());
    return click;
}

SourceSpan locate_preview_click(std::string_view source,
                                const PreviewClick& click)
{
    if (source.empty() || click.word.empty()) {
        return {};
    }
    const std::vector<Token> tokens = tokenize(source, kMaxSourceWords);
    const Search search{source, &tokens};
    const Words before = nearest_first(click.before, true);
    const Words after = nearest_first(click.after, false);
    const double ratio = std::min(1.0, std::max(0.0, click.ratio));
    const double wanted = ratio * static_cast<double>(source.size());

    SourceSpan span;
    const Best exact =
        best_occurrence(search, click.word, before, after, wanted);
    if (exact.found) {
        span = {tokens[exact.token].offset, tokens[exact.token].length, false};
    } else {
        span = locate_by_neighbours(search, before, after, wanted);
    }
    assert(span.offset + span.length <= source.size());
    assert(!span.found() || span.whole_line ||
           source.substr(span.offset, span.length) == click.word);
    return span;
}

}  // namespace mdboss
