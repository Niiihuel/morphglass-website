//
//  Created by niihuel on 2026/12/28.
//  Copyright (c) 2026 niihuel. All rights reserved.
//

#include "Performance/PerformanceController.h"
#include "Morphglass/Animation/PropertyAnimator.h"
#include "Morphglass/Animation/ViewAnimation/ViewAnimation.h"
#include "Morphglass/Charts/Chart.h"
#include "Morphglass/Views/Label/Label.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <emscripten/emscripten.h>
#include <string>
#include <utility>
#include <vector>

using namespace morphglass;

// clang-format off
EM_JS(char *, performance_figures, (int panel), {
    return stringToNewUTF8(globalThis.parent.document.querySelectorAll("[data-chart]")[panel]?.dataset.chart ?? "");
});

// Whether the page has its columns one under the other.
EM_JS(bool, performance_is_narrow, (), {
    return globalThis.parent.matchMedia("(max-width: 860px)").matches;
});
// clang-format on

namespace {
struct Bar {
    std::string name;
    double value = 0;
    std::string tip;
    bool isMain = false;
};

// Something that happened, on a line of time.
struct Moment {
    double second = 0;
    std::string name;
};

struct Column {
    // "spread", "time", "change", or "figure" without a chart.
    std::string kind;
    std::string title;
    std::string figure;
    std::string unit;
    std::vector<Bar> bars;
    std::vector<Moment> moments;
};

using Row = std::vector<Column>;
using Metric = std::vector<Row>;

// A line for each thing, and a tab between its parts, as performance.py writes them.
std::vector<Metric> readFigures(int panel) {
    char *written = performance_figures(panel);
    const std::string text = written;
    std::free(written);
    std::vector<Metric> metrics;
    for (size_t from = 0; from < text.size();) {
        const size_t end = std::min(text.find('\n', from), text.size());
        std::vector<std::string> parts;
        for (size_t at = from; at <= end;) {
            const size_t tab = std::min(text.find('\t', at), end);
            parts.push_back(text.substr(at, tab - at));
            at = tab + 1;
        }
        from = end + 1;
        parts.resize(5);
        const auto &kind = parts[0];
        if (kind == "metric") {
            metrics.emplace_back();
        } else if (metrics.empty()) {
            continue;
        } else if (kind == "row") {
            metrics.back().emplace_back();
        } else if (metrics.back().empty()) {
            continue;
        } else if (kind == "column") {
            metrics.back().back().push_back({parts[1], parts[2], parts[3], parts[4], {}, {}});
        } else if (!metrics.back().back().empty()) {
            auto &column = metrics.back().back().back();
            const double value = std::strtod(parts[2].c_str(), nullptr);
            if (kind == "bar") {
                column.bars.push_back({parts[1], value, parts[3], parts[4] == "main"});
            } else if (kind == "moment") {
                column.moments.push_back({value, parts[1]});
            }
        }
    }
    return metrics;
}

Color either(Color light, Color dark) {
    return Color::dynamic([light, dark](const TraitCollection &traits) {
        return traits.userInterfaceStyle == UserInterfaceStyle::Dark ? dark : light;
    });
}

// The page's --soft (site.css).
const Color soft =
    either({60 / 255.f, 60 / 255.f, 67 / 255.f, 0.8f}, {235 / 255.f, 235 / 255.f, 245 / 255.f, 0.7f});
// The blue over the card, and not transparent: the lines of the plot are under the bars.
const Color quietBlue = either({0.61f, 0.8f, 0.98f}, {0.07f, 0.3f, 0.49f});

std::shared_ptr<Label> makeLabel(double size, FontWeight weight, Color color) {
    auto label = std::make_shared<Label>();
    label->setFont(Font::systemFont(size, weight));
    label->setTextColor(std::move(color));
    return label;
}

constexpr double titleHeight = 21;
constexpr double figureHeight = 58;
constexpr double aboveChart = 14;

// A title, its figure, and what the figure comes from.
class ColumnView final : public View {
    public:
    static std::shared_ptr<ColumnView> create() {
        auto view = std::make_shared<ColumnView>();
        view->configure();
        return view;
    }

    void configure() {
        figure_->setContentTransition(ContentTransition::numericText());
        for (const auto &label : {title_, figure_, unit_}) {
            addSubview(label);
        }
        chart_->setLegend({.isHidden = true});
        chart_->setXSelectionHandler([this](const Plottable &value) { choose(value); });
        addSubview(chart_);
    }

    void setColumn(Column column) {
        column_ = std::move(column);
        chosen_ = -1;
        title_->setText(column_.title);
        figure_->setText(column_.figure);
        unit_->setText(column_.unit);
        chart_->setHidden(column_.kind == "figure");
        updateAxes();
        updateMarks();
        setNeedsLayout();
    }

    bool hasChart() const {
        return column_.kind != "figure";
    }

    void layoutSubviews() override {
        View::layoutSubviews();
        const auto size = bounds().size;
        double top = 0;
        if (!column_.title.empty()) {
            const double points = std::clamp(size.width * 0.19, 37.0, 52.0);
            figure_->setFont(Font::systemFont(points, FontWeight::Bold));
            unit_->setFont(Font::systemFont(points * 0.42, FontWeight::Medium));
            title_->setFrame({0, 0, size.width, titleHeight});
            const double width = std::ceil(figure_->sizeThatFits(size).width);
            figure_->setFrame({0, titleHeight, width, figureHeight});
            unit_->setFrame({width + 4, titleHeight + points * 0.17, size.width - width - 4, figureHeight});
            top = titleHeight + figureHeight + aboveChart;
        }
        chart_->setFrame({0, top, size.width, std::max(0.0, size.height - top)});
        if (column_.kind == "time") {
            // Its bars are as wide as a quarter of a second.
            updateMarks();
        }
    }

    private:
    bool isTime() const {
        return column_.kind == "time";
    }

    void updateAxes() {
        const auto plain = [](std::string text) {
            return AxisValueLabel{.text = std::move(text), .font = Font::systemFont(12), .color = soft};
        };
        const auto shares = [plain](const AxisValue &value) {
            const double *number = value.value.number();
            return AxisMark{
                .gridLine = AxisGridLine{}, .label = plain(std::to_string(std::lround(*number)) + " %")
            };
        };
        if (column_.kind == "change") {
            chart_->setXAxis(std::vector<AxisMarks>{});
            chart_->setYAxis(
                {{{.position = AxisMarkPosition::Leading, .content = [plain](const AxisValue &value) {
                       return AxisMark{.label = plain(*value.value.category())};
                   }}}}
            );
            double most = 0;
            for (const auto &bar : column_.bars) {
                most = std::max(most, bar.value);
            }
            // Room for the value at the end of the longest.
            chart_->setXScale({.domain = {0, most * 1.4}});
        } else if (isTime()) {
            chart_->setXScale({.domain = {0, static_cast<double>(column_.bars.size()) / 4}});
            chart_->setXAxis(
                {{{.values = AxisMarkValues::every(1), .content = [plain](const AxisValue &value) {
                       return AxisMark{
                           .label = plain(std::to_string(std::lround(*value.value.number())) + " s")
                       };
                   }}}}
            );
            chart_->setYAxis({{{.values = AxisMarkValues::automatic(3)}}});
            double most = 0;
            for (const auto &bar : column_.bars) {
                most = std::max(most, bar.value);
            }
            // Room for the names of the moments over the bars.
            chart_->setYScale({.domain = {0, most * 1.35}});
        } else {
            std::vector<Plottable> names;
            for (const auto &bar : column_.bars) {
                names.push_back(bar.name);
            }
            chart_->setXScale({.domain = std::move(names)});
            chart_->setXAxis({{{.content = [plain](const AxisValue &value) {
                return AxisMark{.label = plain(*value.value.category())};
            }}}});
            chart_->setYAxis({{{.values = AxisMarkValues::automatic(3), .content = shares}}});
        }
    }

    // A word beside a mark.
    static ChartAnnotation note(const std::string &text, AnnotationPosition position, bool isStrong) {
        auto label = makeLabel(
            isStrong ? 13 : 12,
            isStrong ? FontWeight::Semibold : FontWeight::Regular,
            isStrong ? Color::label() : soft
        );
        label->setText(text);
        return {
            .content = label,
            .position = position,
            .spacing = 5,
            .overflowX = AnnotationOverflow::FitToChart,
            .overflowY = AnnotationOverflow::FitToChart
        };
    }

    void updateMarks() {
        std::vector<ChartMark> marks;
        const bool isChange = column_.kind == "change";
        for (size_t index = 0; index < column_.bars.size(); ++index) {
            const auto &bar = column_.bars[index];
            const bool isChosen = static_cast<int>(index) == chosen_;
            // shortcut: 0.0.8 draws a bar of nothing 8 points tall; without this once the library does not.
            if (bar.value == 0) {
                continue;
            }
            ChartMark mark;
            const auto quiet = isChange ? Color::systemGray3() : quietBlue;
            mark.foregroundStyle = bar.isMain ? Color::systemBlue() : quiet;
            mark.cornerRadius = isTime() ? 2.5 : 6;
            mark.opacity = chosen_ < 0 || isChosen ? 1 : 0.5;
            mark.accessibilityLabel = bar.name;
            mark.accessibilityValue = bar.tip;
            mark.identifier = std::to_string(index);
            if (isChange) {
                mark.x = {"Value", bar.value};
                mark.y = {"When", bar.name};
                mark.annotations = {note(bar.tip, AnnotationPosition::Trailing, bar.isMain)};
            } else if (isTime()) {
                mark.x = {"Second", (static_cast<double>(index) + 0.5) / 4};
                mark.y = {"Frames", bar.value};
                mark.width =
                    std::max(2.0, bounds().size.width / static_cast<double>(column_.bars.size()) - 5);
            } else {
                mark.x = {"Milliseconds", bar.name};
                mark.y = {"Share", bar.value};
            }
            if (isChosen && !isChange) {
                mark.annotations = {note(bar.tip, AnnotationPosition::Top, true)};
            }
            marks.push_back(std::move(mark));
        }
        for (const auto &moment : column_.moments) {
            marks.push_back(
                {.kind = ChartMarkKind::Rule,
                 .x = {"Second", moment.second},
                 .foregroundStyle = Color::separator(),
                 .zIndex = -1,
                 .annotations = {note(moment.name, AnnotationPosition::TopTrailing, false)},
                 .identifier = moment.name + std::to_string(moment.second)}
            );
        }
        chart_->setMarks(std::move(marks));
    }

    void choose(const Plottable &value) {
        int chosen = -1;
        if (const auto *name = value.category()) {
            const auto found =
                std::ranges::find_if(column_.bars, [&](const Bar &bar) { return bar.name == *name; });
            chosen = found == column_.bars.end() ? -1 : static_cast<int>(found - column_.bars.begin());
        } else if (const auto *second = value.number(); second && isTime()) {
            chosen = std::clamp(static_cast<int>(*second * 4), 0, static_cast<int>(column_.bars.size()) - 1);
        }
        if (chosen != std::exchange(chosen_, chosen)) {
            View::animate(0.2, [this] { updateMarks(); });
        }
    }

    Column column_;
    int chosen_ = -1;
    std::shared_ptr<Label> title_ = makeLabel(15, FontWeight::Medium, soft);
    std::shared_ptr<Label> figure_ = makeLabel(48, FontWeight::Bold, Color::label());
    std::shared_ptr<Label> unit_ = makeLabel(20, FontWeight::Medium, soft);
    std::shared_ptr<Chart> chart_ = Chart::create();
};

class PerformanceController;
PerformanceController *shown = nullptr;

class PerformanceController final : public ViewController {
    public:
    PerformanceController() {
        shown = this;
    }

    ~PerformanceController() override {
        shown = nullptr;
    }

    void show(int panel, size_t metric) {
        if (panel != panel_) {
            panel_ = panel;
            metrics_ = readFigures(panel);
            metric_ = metric < metrics_.size() ? metric : 0;
            for (const auto &row : std::exchange(rows_, {})) {
                for (const auto &column : row) {
                    column->removeFromSuperview();
                }
            }
            fill();
            return;
        }
        if (metric >= metrics_.size() || metric == metric_) {
            return;
        }
        metric_ = metric;
        PropertyAnimator::run(Animation::snappy(), [this] {
            fill();
            view()->layoutIfNeeded();
        });
    }

    protected:
    void viewDidLoad() override {
        ViewController::viewDidLoad();
        // That of the card around it (--shade, in site.css).
        view()->setBackgroundColor(Color::secondarySystemBackground());
        show(0, 0);
    }

    void viewDidLayoutSubviews() override {
        ViewController::viewDidLayoutSubviews();
        constexpr double gap = 44;
        constexpr double rowGap = 30;
        const auto size = view()->bounds().size;
        // Of a row with charts and of one with only figures, one under the other where the page is narrow.
        const bool isNarrow = performance_is_narrow();
        double fixed = 0;
        double charts = 0;
        for (const auto &row : rows_) {
            const double lines = isNarrow ? static_cast<double>(row.size()) : 1;
            fixed += rowGap * lines;
            if (row.front()->hasChart()) {
                charts += lines;
            } else {
                fixed += (titleHeight + figureHeight) * lines;
            }
        }
        const double height = std::max(0.0, size.height + rowGap - fixed) / std::max(1.0, charts);
        double top = 0;
        for (const auto &row : rows_) {
            const double count = isNarrow ? 1 : static_cast<double>(row.size());
            const double width = (size.width - gap * (count - 1)) / count;
            const double tall = row.front()->hasChart() ? height : titleHeight + figureHeight;
            double left = 0;
            for (const auto &column : row) {
                column->setFrame({std::round(left), top, std::round(width), tall});
                if (isNarrow) {
                    top += tall + rowGap;
                } else {
                    left += width + gap;
                }
            }
            top += isNarrow ? 0 : tall + rowGap;
        }
    }

    private:
    // The columns of a metric take the place of those of the one before, and their bars go from there.
    void fill() {
        if (metrics_.empty()) {
            return;
        }
        const auto &metric = metrics_[metric_];
        rows_.resize(metric.size());
        for (size_t row = 0; row < metric.size(); ++row) {
            while (rows_[row].size() < metric[row].size()) {
                rows_[row].push_back(ColumnView::create());
                view()->addSubview(rows_[row].back());
            }
            for (size_t column = 0; column < metric[row].size(); ++column) {
                rows_[row][column]->setColumn(metric[row][column]);
            }
        }
        view()->setNeedsLayout();
    }

    int panel_ = -1;
    std::vector<Metric> metrics_;
    size_t metric_ = 0;
    std::vector<std::vector<std::shared_ptr<ColumnView>>> rows_;
};
} // namespace

extern "C" EMSCRIPTEN_KEEPALIVE void performance_show(int panel, int metric) {
    if (shown && panel >= 0 && metric >= 0) {
        shown->show(panel, static_cast<size_t>(metric));
    }
}

std::shared_ptr<ViewController> makePerformanceViewController() {
    return std::make_shared<PerformanceController>();
}
