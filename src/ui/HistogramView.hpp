#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>

#include <wx/gauge.h>
#include <wx/scrolwin.h>
#include <wx/sizer.h>
#include <wx/stattext.h>

template <typename HistogramType>
std::size_t DrawHistogram(wxScrolledWindow& chart, const HistogramType& histogram) {
    auto* rows = chart.GetSizer();
    rows->Clear(true);
    std::size_t highest = 1;
    std::size_t included = 0;
    const auto& partition = histogram.GetPartition();
    const auto interval_count = partition.GetIntervalCount();
    for (std::size_t index = 0; index < interval_count; ++index) {
        const auto count = histogram.GetFrequency(index);
        highest = std::max(highest, count);
        included += count;
    }

    constexpr int bar_scale = 1000;
    for (std::size_t index = 0; index < interval_count; ++index) {
        const auto count = histogram.GetFrequency(index);
        const bool closed = partition.include_last_boundary && index + 1 == interval_count;
        const auto label = wxString::Format("[%d, %d", partition.boundaries[index],
                                           partition.boundaries[index + 1]) + (closed ? "]" : ")");
        rows->Add(new wxStaticText(&chart, wxID_ANY, label), 0, wxALIGN_CENTER_VERTICAL);
        auto* bar = new wxGauge(&chart, wxID_ANY, bar_scale);
        const double fraction = static_cast<double>(count) / static_cast<double>(highest);
        bar->SetValue(static_cast<int>(std::ceil(fraction * bar_scale)));
        rows->Add(bar, 0, wxEXPAND);

        rows->Add(new wxStaticText(&chart, wxID_ANY,
            wxString::Format("%llu", static_cast<unsigned long long>(count))), 0, wxALIGN_CENTER_VERTICAL);
    }
    chart.FitInside();
    chart.Scroll(0, 0);
    chart.Layout();
    return included;
}
