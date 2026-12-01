// Finding, in the Markdown source, the word that was clicked in the preview.
//
// The preview is HTML and the editor holds Markdown, and nothing in the page
// records which source line an element came from.  So the page reports the
// clicked word together with the text around it (template-webview2.html, the
// "click:" message), and this unit looks for that word in the source, choosing
// between several occurrences by how well the neighbouring words agree.
// Markup between the words (emphasis marks, link targets, table pipes) is
// tolerated: neighbours are matched in order, with gaps allowed.
//
// Pure, wx-free and WebView2-free for the reason LinkTarget.h gives: the
// message comes out of a page rendered from an untrusted document, and a
// matcher is wrong at its edges, which is where a test can reach and a GUI
// cannot.  Offsets are BYTE offsets into UTF-8, as Scintilla's are, so a
// result goes straight to the editor's selection.

#ifndef MDBOSS_APP_PREVIEW_CLICK_H
#define MDBOSS_APP_PREVIEW_CLICK_H

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>

namespace mdboss {

// Which characters above ASCII make up a word, as the JavaScript the page
// uses to find the clicked word's ends (`c` is a UTF-16 code unit there).
// The matcher here applies the same rule to code points, so the two must
// change together; a test checks the template carries exactly this text.
// ASCII letters and digits are words too.  Left out: the multiplication and
// division signs, General Punctuation (dashes, curly quotes, the ellipsis)
// and CJK punctuation, so that "word" in `**word**` followed by an em dash is
// the same word on both sides.
inline constexpr std::string_view kPreviewWordRuleJs =
    "c >= 0xC0 && c !== 0xD7 && c !== 0xF7 && "
    "!(c >= 0x2000 && c <= 0x206F) && !(c >= 0x3000 && c <= 0x303F)";

// What the page said about one click.
struct PreviewClick {
    double ratio = 0.0;     // how far through the page's text the click was, 0..1
    std::string word;       // the clicked word
    std::string before;     // the page's text just before it
    std::string after;      // and just after
};

// Reads the text of a "click:" message (without that prefix): four fields
// separated by U+001F -- ratio, word, before, after.  Empty for anything
// else: a wrong field count, a ratio that is not a number, a word that is
// not exactly one word, or a field longer than the page ever sends.
std::optional<PreviewClick> parse_preview_click(std::string_view payload);

// Where the click is in the source.
struct SourceSpan {
    std::size_t offset = 0;
    std::size_t length = 0;
    // True when the clicked word itself is not in the source (it was drawn
    // by a diagram, by KaTeX, or written as an entity) and the span is the
    // whole line its neighbours are on.
    bool whole_line = false;

    bool found() const { return length > 0; }
};

// The clicked word in `source`, or the line it must be on, or nothing.
//
// Among several occurrences of the word the one whose neighbours best agree
// with the click's wins; equal ones are settled by which is nearest to
// `ratio` of the way through the source.  When the word does not occur at
// all, the nearest neighbouring words are tried instead and the answer is
// their whole line, but only when the context agrees well enough that the
// line is not a guess.
SourceSpan locate_preview_click(std::string_view source,
                                const PreviewClick& click);

}  // namespace mdboss

#endif  // MDBOSS_APP_PREVIEW_CLICK_H
