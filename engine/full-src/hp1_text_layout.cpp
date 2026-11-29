#include "hp1_text_layout.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <dwrite_2.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <limits>
#include <new>
#include <utility>

namespace hp1_text {
namespace {
constexpr std::size_t kMaxText = 32768;
constexpr std::int64_t kMaxEdge = 8192;
constexpr std::uint64_t kMaxPixels = 16u * 1024u * 1024u;

template<class T> class ComPtr {
public:
    ComPtr() = default;
    explicit ComPtr(T* p) : p_(p) {}
    ~ComPtr() { if (p_) p_->Release(); }
    ComPtr(const ComPtr&) = delete;
    ComPtr& operator=(const ComPtr&) = delete;
    ComPtr(ComPtr&& other) noexcept : p_(std::exchange(other.p_, nullptr)) {}
    ComPtr& operator=(ComPtr&& other) noexcept {
        if (this != &other) {
            if (p_) p_->Release();
            p_ = std::exchange(other.p_, nullptr);
        }
        return *this;
    }
    T* get() const { return p_; }
    T* operator->() const { return p_; }
    T** put() { return &p_; } // only used on empty owners.
private:
    T* p_ = nullptr;
};

bool fail(Result& output, Error error, HRESULT hr) {
    output = Result{};
    output.error = error;
    output.hresult = static_cast<std::int32_t>(hr);
    return false;
}

bool valid_utf16(const std::u16string& text) {
    for (std::size_t i = 0; i < text.size(); ++i) {
        const auto c = std::uint16_t(text[i]);
        if (c >= 0xD800 && c <= 0xDBFF) {
            if (++i == text.size()) return false;
            const auto low = std::uint16_t(text[i]);
            if (low < 0xDC00 || low > 0xDFFF) return false;
        } else if (c >= 0xDC00 && c <= 0xDFFF) return false;
    }
    return true;
}

std::wstring to_wide(const std::u16string& text) {
    static_assert(sizeof(wchar_t) == sizeof(char16_t), "Windows UTF-16 required");
    // Copy values instead of aliasing char16_t storage as WCHAR storage.
    return std::wstring(text.begin(), text.end());
}

bool bounded_rect(const RECT& r) {
    const auto w = std::int64_t(r.right) - r.left;
    const auto h = std::int64_t(r.bottom) - r.top;
    return w >= 0 && h >= 0 && w <= kMaxEdge && h <= kMaxEdge &&
           std::uint64_t(w) * std::uint64_t(h) <= kMaxPixels;
}

struct Run {
    ComPtr<IDWriteGlyphRunAnalysis> analysis;
    RECT bounds{};
};

class CoverageRenderer final : public IDWriteTextRenderer {
public:
    CoverageRenderer(IDWriteFactory2* factory, float scale) : factory_(factory), scale_(scale) {}

    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID iid, void** value) override {
        if (!value) return E_POINTER;
        *value = nullptr;
        if (IsEqualIID(iid, __uuidof(IUnknown)) || IsEqualIID(iid, __uuidof(IDWriteTextRenderer)) ||
            IsEqualIID(iid, __uuidof(IDWritePixelSnapping))) {
            *value = static_cast<IDWriteTextRenderer*>(this);
            AddRef();
            return S_OK;
        }
        return E_NOINTERFACE;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return ++refs_; }
    ULONG STDMETHODCALLTYPE Release() override {
        const auto count = --refs_;
        if (!count) delete this;
        return count;
    }
    HRESULT STDMETHODCALLTYPE IsPixelSnappingDisabled(void*, BOOL* disabled) override {
        if (!disabled) return E_POINTER;
        *disabled = TRUE;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE GetCurrentTransform(void*, DWRITE_MATRIX* transform) override {
        if (!transform) return E_POINTER;
        *transform = DWRITE_MATRIX{1, 0, 0, 1, 0, 0};
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE GetPixelsPerDip(void*, FLOAT* scale) override {
        if (!scale) return E_POINTER;
        *scale = scale_;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE DrawGlyphRun(void*, FLOAT x, FLOAT y, DWRITE_MEASURING_MODE,
            const DWRITE_GLYPH_RUN* glyphs, const DWRITE_GLYPH_RUN_DESCRIPTION*, IUnknown*) override {
        if (!glyphs || !std::isfinite(x) || !std::isfinite(y)) return set_error(Error::raster, E_INVALIDARG);
        if (runs.size() >= kMaxText + 1) return set_error(Error::raster_bounds, E_INVALIDARG);
        try {
            Run run;
            const DWRITE_MATRIX transform{scale_, 0, 0, scale_, 0, 0};
            HRESULT hr = factory_->CreateGlyphRunAnalysis(glyphs, &transform,
                DWRITE_RENDERING_MODE_NATURAL_SYMMETRIC, DWRITE_MEASURING_MODE_NATURAL,
                DWRITE_GRID_FIT_MODE_DISABLED, DWRITE_TEXT_ANTIALIAS_MODE_GRAYSCALE,
                x, y, run.analysis.put());
            if (FAILED(hr)) return set_error(Error::raster, hr);
            // Factory2 GRAYSCALE uses one byte per pixel. The retained CPU
            // preview checks real partial alpha, not merely this enum choice.
            hr = run.analysis->GetAlphaTextureBounds(DWRITE_TEXTURE_ALIASED_1x1, &run.bounds);
            if (FAILED(hr)) return set_error(Error::raster, hr);
            if (!bounded_rect(run.bounds)) return set_error(Error::raster_bounds, E_INVALIDARG);
            runs.push_back(std::move(run));
            return S_OK;
        } catch (const std::bad_alloc&) { return set_error(Error::allocation, E_OUTOFMEMORY); }
    }
    HRESULT STDMETHODCALLTYPE DrawUnderline(void*, FLOAT, FLOAT, const DWRITE_UNDERLINE*, IUnknown*) override {
        return set_error(Error::unsupported_draw, E_NOTIMPL);
    }
    HRESULT STDMETHODCALLTYPE DrawStrikethrough(void*, FLOAT, FLOAT, const DWRITE_STRIKETHROUGH*, IUnknown*) override {
        return set_error(Error::unsupported_draw, E_NOTIMPL);
    }
    HRESULT STDMETHODCALLTYPE DrawInlineObject(void*, FLOAT, FLOAT, IDWriteInlineObject*, BOOL, BOOL, IUnknown*) override {
        return set_error(Error::unsupported_draw, E_NOTIMPL);
    }

    std::vector<Run> runs;
    Error error = Error::none;
    HRESULT last_hr = S_OK;
private:
    HRESULT set_error(Error e, HRESULT hr) { error = e; last_hr = hr; return hr; }
    std::atomic<ULONG> refs_{1};
    IDWriteFactory2* factory_; // outer owner outlives synchronous Draw.
    float scale_;
};

bool collect_metrics(IDWriteTextLayout* text, std::size_t text_size, const Request& request, Result& out) {
    DWRITE_TEXT_METRICS metrics{};
    HRESULT hr = text->GetMetrics(&metrics);
    if (FAILED(hr)) return fail(out, Error::metrics, hr);
    out.left = metrics.left; out.top = metrics.top;
    out.width = metrics.width; out.height = metrics.height;
    out.width_including_trailing_whitespace = metrics.widthIncludingTrailingWhitespace;
    if (!std::isfinite(out.left) || !std::isfinite(out.top) || !std::isfinite(out.width) ||
        !std::isfinite(out.height) || !std::isfinite(out.width_including_trailing_whitespace))
        return fail(out, Error::metrics, E_UNEXPECTED);
    out.overflow_x = out.width > request.max_width + 0.001f;
    out.overflow_y = out.height > request.max_height + 0.001f;

    UINT32 count = 0;
    hr = text->GetLineMetrics(nullptr, 0, &count);
    if ((FAILED(hr) && hr != HRESULT_FROM_WIN32(ERROR_INSUFFICIENT_BUFFER)) || count > text_size + 1)
        return fail(out, Error::metrics, FAILED(hr) ? hr : E_UNEXPECTED);
    std::vector<DWRITE_LINE_METRICS> lines(count);
    if (count) {
        hr = text->GetLineMetrics(lines.data(), count, &count);
        if (FAILED(hr)) return fail(out, Error::metrics, hr);
    }
    std::uint32_t position = 0;
    float top = 0;
    for (const auto& line : lines) {
        if (std::uint64_t(position) + line.length > text_size || line.newlineLength > line.length ||
            line.trailingWhitespaceLength > line.length || !std::isfinite(line.height) ||
            !std::isfinite(line.baseline) || line.height < 0)
            return fail(out, Error::metrics, E_UNEXPECTED);
        Line row;
        row.text_start = position; row.text_length = line.length;
        row.newline_length = line.newlineLength;
        row.trailing_whitespace_length = line.trailingWhitespaceLength;
        row.top = top; row.height = line.height; row.baseline = top + line.baseline;
        out.lines.push_back(row);
        position += line.length; top += line.height;
    }
    if (position != text_size) return fail(out, Error::metrics, E_UNEXPECTED);
    if (!out.lines.empty()) out.baseline = out.lines.front().baseline;

    count = 0;
    hr = text->GetClusterMetrics(nullptr, 0, &count);
    if ((FAILED(hr) && hr != HRESULT_FROM_WIN32(ERROR_INSUFFICIENT_BUFFER)) || count > text_size)
        return fail(out, Error::metrics, FAILED(hr) ? hr : E_UNEXPECTED);
    std::vector<DWRITE_CLUSTER_METRICS> clusters(count);
    if (count) {
        hr = text->GetClusterMetrics(clusters.data(), count, &count);
        if (FAILED(hr)) return fail(out, Error::metrics, hr);
    }
    position = 0;
    std::size_t line_index = 0;
    for (const auto& cluster : clusters) {
        if (!cluster.length || std::uint64_t(position) + cluster.length > text_size ||
            !std::isfinite(cluster.width) || cluster.width < 0)
            return fail(out, Error::metrics, E_UNEXPECTED);
        while (line_index + 1 < out.lines.size() &&
            position >= out.lines[line_index].text_start + out.lines[line_index].text_length) ++line_index;
        FLOAT x = 0, y = 0;
        DWRITE_HIT_TEST_METRICS hit{};
        hr = text->HitTestTextPosition(position, FALSE, &x, &y, &hit);
        if (FAILED(hr)) return fail(out, Error::metrics, hr);
        if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(hit.left) ||
            !std::isfinite(hit.top) || !std::isfinite(hit.height))
            return fail(out, Error::metrics, E_UNEXPECTED);
        Cluster row;
        row.text_start = position; row.text_length = cluster.length;
        row.line = static_cast<std::uint32_t>(line_index);
        row.left = hit.left; row.top = hit.top; row.width = cluster.width; row.height = hit.height;
        row.leading_x = x; row.leading_y = y;
        row.whitespace = cluster.isWhitespace != 0; row.newline = cluster.isNewline != 0;
        row.can_wrap_after = cluster.canWrapLineAfter != 0; row.right_to_left = cluster.isRightToLeft != 0;
        out.clusters.push_back(row);
        position += cluster.length;
    }
    if (position != text_size) return fail(out, Error::metrics, E_UNEXPECTED);
    const float infinity = std::numeric_limits<float>::infinity();
    std::vector<float> lefts(out.lines.size(), infinity), rights(out.lines.size(), -infinity),
                       all_rights(out.lines.size(), -infinity);
    for (const auto& cluster : out.clusters) {
        if (cluster.newline) continue;
        if (cluster.line >= out.lines.size()) return fail(out, Error::metrics, E_UNEXPECTED);
        const auto i = cluster.line;
        const auto& line = out.lines[i];
        const auto ink_end = line.text_start + line.text_length - line.trailing_whitespace_length;
        lefts[i] = std::min(lefts[i], cluster.left);
        all_rights[i] = std::max(all_rights[i], cluster.left + cluster.width);
        if (cluster.text_start < ink_end) rights[i] = std::max(rights[i], cluster.left + cluster.width);
    }
    for (std::size_t i = 0; i < out.lines.size(); ++i) {
        auto& line = out.lines[i];
        if (std::isfinite(lefts[i])) {
            line.left = lefts[i];
            line.width = std::isfinite(rights[i]) ? std::max(0.0f, rights[i] - lefts[i]) : 0;
            line.width_including_trailing_whitespace = std::max(0.0f, all_rights[i] - lefts[i]);
        } else {
            FLOAT x = 0, y = 0;
            DWRITE_HIT_TEST_METRICS hit{};
            hr = text->HitTestTextPosition(line.text_start, FALSE, &x, &y, &hit);
            if (FAILED(hr)) return fail(out, Error::metrics, hr);
            line.left = x;
        }
    }
    return true;
}

bool rasterize(CoverageRenderer& renderer, Result& out) {
    RECT total{};
    bool nonempty = false;
    for (const auto& run : renderer.runs) {
        const auto& r = run.bounds;
        if (r.left == r.right || r.top == r.bottom) continue;
        if (!nonempty) { total = r; nonempty = true; }
        else {
            total.left = std::min(total.left, r.left); total.top = std::min(total.top, r.top);
            total.right = std::max(total.right, r.right); total.bottom = std::max(total.bottom, r.bottom);
        }
    }
    out.glyph_runs = static_cast<std::uint32_t>(renderer.runs.size());
    if (!nonempty) return true;
    if (!bounded_rect(total)) return fail(out, Error::raster_bounds, E_INVALIDARG);
    const int width = total.right - total.left, height = total.bottom - total.top;
    std::vector<std::uint8_t> alpha(std::size_t(width) * height, 0);
    for (const auto& run : renderer.runs) {
        const auto& r = run.bounds;
        const int w = r.right - r.left, h = r.bottom - r.top;
        if (!w || !h) continue;
        std::vector<std::uint8_t> pixels(std::size_t(w) * h);
        HRESULT hr = run.analysis->CreateAlphaTexture(DWRITE_TEXTURE_ALIASED_1x1, &r,
            pixels.data(), static_cast<UINT32>(pixels.size()));
        if (FAILED(hr)) return fail(out, Error::raster, hr);
        for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) {
            auto& dst = alpha[std::size_t(y + r.top - total.top) * width + x + r.left - total.left];
            const unsigned a = pixels[std::size_t(y) * w + x];
            dst = static_cast<std::uint8_t>(a + (unsigned(dst) * (255 - a) + 127) / 255);
        }
    }
    int x0 = width, y0 = height, x1 = 0, y1 = 0;
    for (int y = 0; y < height; ++y) for (int x = 0; x < width; ++x) {
        if (!alpha[std::size_t(y) * width + x]) continue;
        x0 = std::min(x0, x); y0 = std::min(y0, y);
        x1 = std::max(x1, x + 1); y1 = std::max(y1, y + 1);
    }
    if (x1 <= x0 || y1 <= y0) return true;
    out.ink_left = total.left + x0; out.ink_top = total.top + y0;
    out.ink_width = x1 - x0; out.ink_height = y1 - y0;
    out.alpha.resize(std::size_t(out.ink_width) * out.ink_height);
    for (int y = 0; y < out.ink_height; ++y)
        std::copy_n(alpha.data() + std::size_t(y + y0) * width + x0, out.ink_width,
                    out.alpha.data() + std::size_t(y) * out.ink_width);
    return true;
}

bool execute(const Request& request, Result& out) {
    if (request.text.size() > kMaxText || request.family.empty() || request.family.size() > 128 ||
        request.family.find(u'\0') != std::u16string::npos ||
        !std::isfinite(request.font_size) || request.font_size < 1 || request.font_size > 512 ||
        !std::isfinite(request.max_width) || request.max_width <= 0 || request.max_width > 8192 ||
        !std::isfinite(request.max_height) || request.max_height <= 0 || request.max_height > 8192 ||
        !std::isfinite(request.pixels_per_dip) || request.pixels_per_dip < 0.25f || request.pixels_per_dip > 8 ||
        (request.alignment != Alignment::left && request.alignment != Alignment::center && request.alignment != Alignment::right))
        return fail(out, Error::invalid_input, E_INVALIDARG);
    if (!valid_utf16(request.text) || !valid_utf16(request.family))
        return fail(out, Error::invalid_utf16, E_INVALIDARG);
    const auto family = to_wide(request.family), characters = to_wide(request.text);
    ComPtr<IDWriteFactory2> factory;
    HRESULT hr = DWriteCreateFactory(DWRITE_FACTORY_TYPE_ISOLATED, __uuidof(IDWriteFactory2),
        reinterpret_cast<IUnknown**>(factory.put()));
    if (FAILED(hr)) return fail(out, Error::factory, hr);
    ComPtr<IDWriteFontCollection> fonts;
    hr = factory->GetSystemFontCollection(fonts.put(), FALSE);
    if (FAILED(hr)) return fail(out, Error::factory, hr);
    UINT32 family_index = 0;
    BOOL exists = FALSE;
    hr = fonts->FindFamilyName(family.c_str(), &family_index, &exists);
    if (FAILED(hr) || !exists) return fail(out, Error::font_missing,
        FAILED(hr) ? hr : HRESULT_FROM_WIN32(ERROR_NOT_FOUND));
    ComPtr<IDWriteTextFormat> format;
    hr = factory->CreateTextFormat(family.c_str(), fonts.get(),
        request.bold ? DWRITE_FONT_WEIGHT_BOLD : DWRITE_FONT_WEIGHT_NORMAL,
        DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, request.font_size, L"ru-RU", format.put());
    if (FAILED(hr)) return fail(out, Error::layout, hr);
    hr = format->SetWordWrapping(request.wrap ? DWRITE_WORD_WRAPPING_WRAP : DWRITE_WORD_WRAPPING_NO_WRAP);
    if (FAILED(hr)) return fail(out, Error::layout, hr);
    const DWRITE_TEXT_ALIGNMENT alignment = request.alignment == Alignment::left ? DWRITE_TEXT_ALIGNMENT_LEADING :
        request.alignment == Alignment::center ? DWRITE_TEXT_ALIGNMENT_CENTER : DWRITE_TEXT_ALIGNMENT_TRAILING;
    hr = format->SetTextAlignment(alignment);
    if (FAILED(hr)) return fail(out, Error::layout, hr);
    hr = format->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_NEAR);
    if (FAILED(hr)) return fail(out, Error::layout, hr);
    ComPtr<IDWriteTextLayout> text;
    hr = factory->CreateTextLayout(characters.data(), static_cast<UINT32>(characters.size()), format.get(),
        request.max_width, request.max_height, text.put());
    if (FAILED(hr)) return fail(out, Error::layout, hr);
    ComPtr<IDWriteTextLayout1> text1;
    hr = text->QueryInterface(__uuidof(IDWriteTextLayout1), reinterpret_cast<void**>(text1.put()));
    if (FAILED(hr)) return fail(out, Error::layout, hr);
    hr = text1->SetPairKerning(TRUE, DWRITE_TEXT_RANGE{0, static_cast<UINT32>(characters.size())});
    if (FAILED(hr)) return fail(out, Error::layout, hr);
    // SetPairKerning covers legacy pair kerning. Explicit OpenType features
    // also enable modern GPOS kerning and normal ligatures in this layout.
    ComPtr<IDWriteTypography> typography;
    hr = factory->CreateTypography(typography.put());
    if (FAILED(hr)) return fail(out, Error::layout, hr);
    hr = typography->AddFontFeature(DWRITE_FONT_FEATURE{DWRITE_FONT_FEATURE_TAG_KERNING, 1});
    if (FAILED(hr)) return fail(out, Error::layout, hr);
    hr = typography->AddFontFeature(DWRITE_FONT_FEATURE{DWRITE_FONT_FEATURE_TAG_STANDARD_LIGATURES, 1});
    if (FAILED(hr)) return fail(out, Error::layout, hr);
    hr = text->SetTypography(typography.get(), DWRITE_TEXT_RANGE{0, static_cast<UINT32>(characters.size())});
    if (FAILED(hr)) return fail(out, Error::layout, hr);
    if (!collect_metrics(text.get(), request.text.size(), request, out)) return false;
    const double physical_width = std::ceil(double(out.width) * request.pixels_per_dip);
    const double physical_height = std::ceil(double(out.height) * request.pixels_per_dip);
    if (physical_width > kMaxEdge || physical_height > kMaxEdge ||
        physical_width * physical_height > double(kMaxPixels))
        return fail(out, Error::raster_bounds, E_INVALIDARG);
    ComPtr<CoverageRenderer> renderer(new CoverageRenderer(factory.get(), request.pixels_per_dip));
    hr = text->Draw(nullptr, renderer.get(), 0, 0);
    if (FAILED(hr)) return fail(out, renderer->error == Error::none ? Error::raster : renderer->error,
        renderer->error == Error::none ? hr : renderer->last_hr);
    return rasterize(*renderer.get(), out);
}
} // namespace

bool layout(const Request& request, Result& output) noexcept {
    try {
        Result result;
        if (!execute(request, result)) { output = std::move(result); return false; }
        output = std::move(result);
        return true;
    } catch (const std::bad_alloc&) { return fail(output, Error::allocation, E_OUTOFMEMORY); }
      catch (...) { return fail(output, Error::layout, E_UNEXPECTED); }
}

const char* error_name(Error error) noexcept {
    switch (error) {
    case Error::none: return "none";
    case Error::invalid_input: return "invalid_input";
    case Error::invalid_utf16: return "invalid_utf16";
    case Error::allocation: return "allocation";
    case Error::factory: return "factory";
    case Error::font_missing: return "font_missing";
    case Error::layout: return "layout";
    case Error::metrics: return "metrics";
    case Error::raster: return "raster";
    case Error::raster_bounds: return "raster_bounds";
    case Error::unsupported_draw: return "unsupported_draw";
    }
    return "unknown";
}
} // namespace hp1_text
