#pragma once

#include <QColor>
#include <QFont>
#include <QPixmap>

class QApplication;
class QLabel;
class QPushButton;
class QWidget;

/**
 * Zaptec look for the GUI (brand guidelines Z-BOS): palette, fonts and one application style sheet.
 *
 * Colour roles: Zaptec Green is the dominant brand surface (header, selection, empty states),
 * Black carries text, and Orange marks the single primary action of a view. Text-heavy areas
 * (tables, forms) sit on white. Never put white or orange text on green.
 */
namespace Theme {

// Brand palette.
inline const QColor Green{0xC4, 0xD3, 0xB7};
inline const QColor Black{0x22, 0x22, 0x22};
inline const QColor Orange{0xD8, 0x76, 0x28};
inline const QColor White{0xFF, 0xFF, 0xFF};
inline const QColor LightGreen{0xDF, 0xE6, 0xD9};
inline const QColor LightGrey{0xEC, 0xE9, 0xE9};
inline const QColor LightOrange{0xDC, 0xA1, 0x72};
inline const QColor MiddleGrey{0xA4, 0xA3, 0xA0}; ///< Decorative lines only, never text.
inline const QColor DarkGrey{0x58, 0x54, 0x54};   ///< Secondary text.

// Status colours (not defined by the brand; kept muted and always paired with a text label).
inline const QColor Error{0xB3, 0x26, 0x1E};

/// Fusion style, brand palette, font stack and style sheet for the whole application.
void apply(QApplication &app);

/// Fixed-width font at the size of the normal UI font (for JSON frames and payloads).
QFont monoFont();

/// Turns @p widget into a white content card with a thin border (the page background is Light Green).
void makeCard(QWidget *widget);

/// Marks @p button as the primary (orange) action. Use for at most one button per view.
void setPrimary(QPushButton *button);

/// Shows the result of a command in @p label: a quiet confirmation, or an error in red.
void showOutcome(QLabel *label, const QString &text, bool ok);
/// Empties and hides a label filled by showOutcome().
void clearOutcome(QLabel *label);

/// Status indicator for item views: a small dot, filled or hollow.
enum class Dot { Connected, Disconnected, Available, Charging, Busy, Unavailable, Faulted };
QPixmap dot(Dot kind);

/// The green application header: logo (or a labelled placeholder until the official file is added) and app name.
/// @p nav is placed after the name, e.g. a tab bar for the main sections.
QWidget *makeHeader(QWidget *nav, QWidget *parent);

} // namespace Theme
