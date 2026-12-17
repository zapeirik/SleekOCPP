#pragma once

class QMainWindow;
class QWidget;

/**
 * Makes the green application header the window's title bar, so no white system title bar sits above it.
 *
 * - macOS (Qt 6.9+): the content extends under a transparent title bar; the native window buttons stay,
 *   and the header content moves down by the title bar height.
 * - Other platforms: the window is frameless. The header gets minimise / maximise / close buttons, drags the
 *   window, maximises on double-click, and the window edges resize it.
 *
 * Set the environment variable SLEEKOCPP_NATIVE_TITLEBAR=1 to keep the system title bar.
 */
namespace WindowChrome {

/// @p header must be the widget returned by Theme::makeHeader() and a child of @p window.
void install(QMainWindow *window, QWidget *header);

} // namespace WindowChrome
