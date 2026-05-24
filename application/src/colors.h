#ifndef COLORS_H
#define COLORS_H

#include <QColor>

namespace AppColors {
    // STATUS COLORS - Healthy (Green family)
    constexpr QColor Healthy(0, 128, 0);
    constexpr QColor HealthyLight(200, 255, 200);
    constexpr QColor HealthyBg(232, 245, 233);
    constexpr QColor HealthyPatch(0, 255, 0, 180);
    constexpr QColor HealthyDark(0, 100, 0);

    // STATUS COLORS - Bleached (Red family)
    constexpr QColor Bleached(200, 0, 0);
    constexpr QColor BleachedLight(255, 200, 200);
    constexpr QColor BleachedBg(255, 235, 238);
    constexpr QColor BleachedPatch(255, 0, 0, 180);
    constexpr QColor BleachedDark(237, 0, 0);

    // STATUS COLORS - Partial/Amber
    constexpr QColor Partial(163, 99, 0);
    constexpr QColor PartialDark(163, 99, 0);
    constexpr QColor PartialBg(255, 248, 225);

    // NEUTRAL/STATE COLORS
    constexpr QColor Unlabeled(148, 148, 148);
    constexpr QColor UnlabeledBg(240, 240, 240);
    constexpr QColor Pending(108, 108, 108);

    // UI COLORS
    constexpr QColor Selected(27, 122, 199);
    constexpr QColor SelectedBorder(25, 118, 210);
    constexpr QColor TextWhite(255, 255, 255);
    constexpr QColor TextBlack(0, 0, 0);
    constexpr QColor Transparent(0, 0, 0, 0);

    // FOCUS INDICATOR COLORS
    constexpr QColor FocusColor(0, 95, 204);

    // TEXT/UI STATE COLORS (semantic aliases)
    constexpr QColor TextSuccess(0, 128, 0);
    constexpr QColor TextWarning(163, 99, 0);
    constexpr QColor TextError(200, 0, 0);
    constexpr QColor TextMuted(108, 108, 108);
    constexpr QColor TextNormal(0, 0, 0);

    // BACKGROUND/UI SURFACE COLORS (semantic aliases)
    constexpr QColor BgWindow(255, 255, 255);
    constexpr QColor BgCard(240, 240, 240);
    constexpr QColor BgSuccess(232, 245, 233);
    constexpr QColor BgWarning(255, 248, 225);
    constexpr QColor BgError(255, 235, 238);

    // BORDER WIDTHS
    constexpr int AutoBorderWidth = 3;
    constexpr int ManualBorderWidth = 6;
    constexpr int FocusBorderWidth = 3;

    // STYLE SHEET HELPERS - inline QString builders for Qt Style Sheets
    namespace Styles {
        inline QString textSuccess() { return QString("color: %1;").arg(TextSuccess.name()); }
        inline QString textWarning() { return QString("color: %1;").arg(TextWarning.name()); }
        inline QString textError() { return QString("color: %1;").arg(TextError.name()); }
        inline QString textMuted() { return QString("color: %1;").arg(TextMuted.name()); }
        inline QString textNormal() { return QString("color: %1;").arg(TextNormal.name()); }
        inline QString textWhite() { return QString("color: %1;").arg(TextWhite.name()); }
        inline QString textBlack() { return QString("color: %1;").arg(TextBlack.name()); }

        inline QString bgSuccess() { return QString("background: %1;").arg(BgSuccess.name()); }
        inline QString bgWarning() { return QString("background: %1;").arg(BgWarning.name()); }
        inline QString bgError() { return QString("background: %1;").arg(BgError.name()); }
        inline QString bgCard() { return QString("background: %1;").arg(BgCard.name()); }
        inline QString bgWindow() { return QString("background: %1;").arg(BgWindow.name()); }

        constexpr const char *bold = "font-weight: bold;";
        constexpr const char *normal = "font-weight: normal;";

        inline QString fontSize(int px) { return QString("font-size: %1px;").arg(px); }

        inline QString statusComplete() {
            return QString("%1 %2").arg(textSuccess()).arg(bold);
        }

        inline QString statusPending() {
            return QString("%1").arg(textMuted());
        }

        inline QString titleNormal() {
            return QString("%1 %2").arg(fontSize(14)).arg(bold);
        }

        inline QString hintText() {
            return QString("%1 %2").arg(fontSize(11)).arg(textMuted());
        }
    }
}

#endif // COLORS_H
