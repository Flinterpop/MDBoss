// A click in the preview, found again in the Markdown source.
//
// The message comes out of a page rendered from an untrusted document, so the
// refusals matter as much as the hits; and the matcher has to pick the right
// one of several identical words, which is where it would be quietly wrong.

#include <algorithm>
#include <fstream>
#include <sstream>
#include <string>

#include <catch2/catch_test_macros.hpp>

#include "PreviewClick.h"

namespace {

using mdboss::PreviewClick;
using mdboss::SourceSpan;

const std::string kSep = "\x1f";

PreviewClick click_on(const std::string& word, const std::string& before,
                      const std::string& after, double ratio = 0.0)
{
    PreviewClick click;
    click.ratio = ratio;
    click.word = word;
    click.before = before;
    click.after = after;
    return click;
}

std::string selected(const std::string& source, const SourceSpan& span)
{
    return source.substr(span.offset, span.length);
}

}  // namespace

TEST_CASE("a click message is four fields and nothing else", "[previewclick]")
{
    const auto click = mdboss::parse_preview_click(
        "0.2500" + kSep + "fox" + kSep + "the quick brown " + kSep +
        " jumps over");
    REQUIRE(click.has_value());
    CHECK(click->ratio == 0.25);
    CHECK(click->word == "fox");
    CHECK(click->before == "the quick brown ");
    CHECK(click->after == " jumps over");

    // Empty context is a click on the only word there is.
    CHECK(mdboss::parse_preview_click("0" + kSep + "fox" + kSep + kSep)
              .has_value());

    CHECK_FALSE(mdboss::parse_preview_click("").has_value());
    CHECK_FALSE(mdboss::parse_preview_click("0.5" + kSep + "fox").has_value());
    CHECK_FALSE(mdboss::parse_preview_click("0.5" + kSep + "fox" + kSep + "a" +
                                            kSep + "b" + kSep + "c")
                    .has_value());
    CHECK_FALSE(mdboss::parse_preview_click("half" + kSep + "fox" + kSep +
                                            kSep)
                    .has_value());
    CHECK_FALSE(mdboss::parse_preview_click("0.5x" + kSep + "fox" + kSep +
                                            kSep)
                    .has_value());
    CHECK_FALSE(mdboss::parse_preview_click("nan" + kSep + "fox" + kSep + kSep)
                    .has_value());
}

TEST_CASE("the word must be exactly one word", "[previewclick]")
{
    for (const char* word : {"", "two words", "fox.", " fox", "a-b"}) {
        INFO(word);
        CHECK_FALSE(mdboss::parse_preview_click("0.5" + kSep + word + kSep +
                                                kSep)
                        .has_value());
    }
    CHECK_FALSE(mdboss::parse_preview_click("0.5" + kSep +
                                            std::string(300, 'a') + kSep + kSep)
                    .has_value());
    CHECK_FALSE(mdboss::parse_preview_click("0.5" + kSep + "fox" + kSep +
                                            std::string(2000, 'a') + kSep)
                    .has_value());
}

TEST_CASE("a ratio outside the page is clamped, not refused", "[previewclick]")
{
    const auto high = mdboss::parse_preview_click("7" + kSep + "fox" + kSep +
                                                  kSep);
    REQUIRE(high.has_value());
    CHECK(high->ratio == 1.0);
    const auto low = mdboss::parse_preview_click("-3" + kSep + "fox" + kSep +
                                                 kSep);
    REQUIRE(low.has_value());
    CHECK(low->ratio == 0.0);
}

TEST_CASE("a word that occurs once is selected exactly", "[previewclick]")
{
    const std::string source = "# Title\n\nThe quick brown fox jumps.\n";
    const SourceSpan span = mdboss::locate_preview_click(
        source, click_on("brown", "Title The quick ", " fox jumps."));
    REQUIRE(span.found());
    CHECK_FALSE(span.whole_line);
    CHECK(span.offset == source.find("brown"));
    CHECK(selected(source, span) == "brown");
}

TEST_CASE("the neighbours choose between identical words", "[previewclick]")
{
    const std::string source =
        "Set the gain before the mixer.\n"
        "\n"
        "Check the gain after the filter.\n"
        "\n"
        "Never touch the gain during a run.\n";
    const std::size_t first = source.find("gain");
    const std::size_t second = source.find("gain", first + 1);
    const std::size_t third = source.find("gain", second + 1);

    // The ratio points at the WRONG end each time: the context must win.
    CHECK(mdboss::locate_preview_click(
              source, click_on("gain", "Set the ", " before the mixer.", 1.0))
              .offset == first);
    CHECK(mdboss::locate_preview_click(
              source,
              click_on("gain", "mixer. Check the ", " after the filter.", 0.0))
              .offset == second);
    CHECK(mdboss::locate_preview_click(
              source,
              click_on("gain", "filter. Never touch the ", " during a run.",
                       0.0))
              .offset == third);
}

TEST_CASE("markup between the words does not hide the match", "[previewclick]")
{
    const std::string source =
        "plain manual here\n"
        "\n"
        "See the **installation** [manual](docs/manual.md) for *more* detail.\n";
    // Rendered: "See the installation manual for more detail."
    const SourceSpan link_text = mdboss::locate_preview_click(
        source, click_on("manual", "here See the installation ",
                         " for more detail."));
    REQUIRE(link_text.found());
    // The link's text, not the word in its target and not the first line's.
    CHECK(link_text.offset == source.find("[manual]") + 1);

    const SourceSpan emphasised = mdboss::locate_preview_click(
        source, click_on("more", "installation manual for ", " detail."));
    CHECK(emphasised.offset == source.find("*more*") + 1);
}

TEST_CASE("equal candidates are settled by where the click was",
          "[previewclick]")
{
    const std::string source = "- item\n- item\n- item\n- item\n";
    const SourceSpan top =
        mdboss::locate_preview_click(source, click_on("item", "", "", 0.0));
    const SourceSpan bottom =
        mdboss::locate_preview_click(source, click_on("item", "", "", 1.0));
    CHECK(top.offset == source.find("item"));
    CHECK(bottom.offset == source.rfind("item"));
}

TEST_CASE("offsets are bytes, in a CRLF file and past multi-byte text",
          "[previewclick]")
{
    // "cafe" with an acute e, then an em dash glued to the next word.
    const std::string source =
        "The caf\xC3\xA9 opens.\r\n\r\n**alpha**\xE2\x80\x94"
        "beta gamma\r\n";
    const SourceSpan cafe = mdboss::locate_preview_click(
        source, click_on("caf\xC3\xA9", "The ", " opens."));
    REQUIRE(cafe.found());
    CHECK(selected(source, cafe) == "caf\xC3\xA9");

    // Rendered "alpha<em dash>beta": the dash is not part of either word.
    const SourceSpan beta = mdboss::locate_preview_click(
        source, click_on("beta", "opens. alpha\xE2\x80\x94", " gamma"));
    REQUIRE(beta.found());
    CHECK(beta.offset == source.find("beta"));
    CHECK(selected(source, beta) == "beta");
}

TEST_CASE("a word the source does not hold gives its neighbours' line",
          "[previewclick]")
{
    // The source spells the word as an entity, so the page's word is absent.
    const std::string source =
        "First paragraph here.\r\n"
        "\r\n"
        "The na&iuml;ve reading is wrong.\r\n";
    const SourceSpan span = mdboss::locate_preview_click(
        source, click_on("na\xC3\xAFve", "paragraph here. The ",
                         " reading is wrong."));
    REQUIRE(span.found());
    CHECK(span.whole_line);
    // The whole line, without its line ending.
    CHECK(selected(source, span) == "The na&iuml;ve reading is wrong.");
}

TEST_CASE("nothing is selected on a guess", "[previewclick]")
{
    const std::string source = "alpha beta gamma\n";
    // The word is absent and so is every neighbour.
    CHECK_FALSE(mdboss::locate_preview_click(
                    source, click_on("zeta", "eta theta ", " iota kappa"))
                    .found());
    // The word is absent and only ONE neighbour agrees: not enough for a line.
    CHECK_FALSE(mdboss::locate_preview_click(
                    source, click_on("zeta", "eta beta ", " iota kappa"))
                    .found());
    CHECK_FALSE(
        mdboss::locate_preview_click("", click_on("alpha", "", "")).found());
    // Invalid UTF-8 in the source is skipped over, not matched or crashed on.
    const std::string broken = "\xFF\xC3 alpha \xE2\x80";
    const SourceSpan span =
        mdboss::locate_preview_click(broken, click_on("alpha", "", ""));
    REQUIRE(span.found());
    CHECK(selected(broken, span) == "alpha");
}

TEST_CASE("the page finds a word's ends by the matcher's own rule",
          "[previewclick][assets]")
{
    const std::string path =
        std::string(MDBOSS_ASSET_DIR) + "/template-webview2.html";
    std::ifstream stream(path, std::ios::binary);
    REQUIRE(stream.good());
    std::ostringstream buffer;
    buffer << stream.rdbuf();
    const std::string page = buffer.str();
    // The rule the page tests characters with is the one PreviewClick.cpp
    // applies to code points; a change to either alone makes clicks miss.
    CHECK(page.find(std::string(mdboss::kPreviewWordRuleJs)) !=
          std::string::npos);
    CHECK(page.find("\"click:\"") != std::string::npos);
    // The field separator, U+001F, written as a number.
    CHECK(page.find("String.fromCharCode(31)") != std::string::npos);
    // The page stays ASCII: an escape decoded by a tool once put the word
    // rule's characters into it raw.
    CHECK(std::none_of(page.begin(), page.end(), [](char ch) {
        return static_cast<unsigned char>(ch) >= 0x80;
    }));
}
