#include "gui/Theme.h"

#include <QApplication>
#include <QImageReader>
#include <QFontDatabase>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPainter>
#include <QPalette>
#include <QProxyStyle>
#include <QPushButton>
#include <QStyleFactory>

namespace Theme {

namespace {

/// Fusion with roomier table rows (style sheets cannot set the default row height).
class Style : public QProxyStyle
{
public:
    Style() : QProxyStyle(QStyleFactory::create("Fusion")) {}

    int pixelMetric(PixelMetric metric, const QStyleOption *option, const QWidget *widget) const override
    {
        if (metric == PM_HeaderDefaultSectionSizeVertical)
            return QFontMetrics(QApplication::font()).height() + 14;
        return QProxyStyle::pixelMetric(metric, option, widget);
    }

    void polish(QWidget *widget) override
    {
        if (auto *header = qobject_cast<QHeaderView *>(widget))
            header->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        QProxyStyle::polish(widget);
    }
};

QString hex(const QColor &c)
{
    return c.name(QColor::HexRgb);
}

/// Application style sheet. Spacing follows a 4 px grid; radii are 2 px; no shadows or gradients.
QString styleSheet()
{
    QString qss = R"(
/* Page background is Light Green; content sits on white cards. Dialogs stay white. */
QMainWindow { background: @lightgreen; }
QDialog, QScrollArea, QScrollArea > QWidget > QWidget { background: @white; }
QWidget#card { background: @white; border: 1px solid @lightgrey; border-radius: 2px; }
QWidget { color: @black; }
QToolTip { background: @black; color: @white; border: none; padding: 4px 8px; }

/* Header: the green brand surface, black text. */
QWidget#appHeader { background: @green; }
QLabel#appName { font-size: 17px; padding-right: 32px; }
QLabel#logoPlaceholder { border: 1px dashed @black; padding: 4px 8px; margin: 12px 8px; font-size: 11px; }
QToolButton#windowButton { background: transparent; border: none; border-radius: 2px; padding: 6px; margin-left: 4px; }
QToolButton#windowButton:hover { background: @lightgreen; }
QToolButton#windowButton:pressed { background: @lightgrey; }
QTabBar#mainNav { background: transparent; }
QTabBar#mainNav::tab { background: transparent; border: none; border-bottom: 3px solid transparent;
                       padding: 10px 4px 9px 4px; margin-right: 24px; font-weight: 500; }
QTabBar#mainNav::tab:selected { border-bottom-color: @black; }
QTabBar#mainNav::tab:hover:!selected { border-bottom-color: @darkgrey; }

/* Section tabs inside a page: quiet text tabs, black underline on the active one. */
QTabWidget::pane { border: none; border-top: 1px solid @lightgrey; top: -1px; }
QTabBar::tab { background: transparent; border: none; border-bottom: 2px solid transparent;
               padding: 8px 2px; margin-right: 20px; color: @darkgrey; }
QTabBar::tab:selected { color: @black; border-bottom-color: @black; font-weight: 500; }
QTabBar::tab:hover:!selected { color: @black; }

/* Footer status bar: black band, green text. */
QStatusBar { background: @black; color: @green; }
QStatusBar QLabel { color: @green; padding: 2px 16px; }
QStatusBar::item { border: none; }

/* Buttons: secondary by default (black outline), orange only for the primary action. */
QPushButton, QToolButton { background: @white; color: @black; border: 1px solid @black; border-radius: 2px;
                           padding: 5px 16px; font-weight: 500; }
QPushButton:hover, QToolButton:hover { background: @lightgreen; }
QPushButton:pressed, QToolButton:pressed, QToolButton:open { background: @green; }
QPushButton:focus, QToolButton:focus { border: 2px solid @orange; padding: 4px 15px; }
QPushButton:disabled, QToolButton:disabled { background: @lightgrey; border-color: @lightgrey; color: @darkgrey; }
QPushButton[primary="true"] { background: @orange; border-color: @orange; color: @black; font-weight: 600; }
QPushButton[primary="true"]:hover { background: #E08A44; border-color: #E08A44; }
QPushButton[primary="true"]:focus { border: 2px solid @black; }
QPushButton[primary="true"]:disabled { background: @lightgrey; border-color: @lightgrey; color: @darkgrey; }
QToolButton[popupMode="2"] { padding-right: 28px; }
QToolButton[popupMode="2"]:focus { padding-right: 27px; }
QToolButton::menu-indicator { subcontrol-origin: padding; subcontrol-position: right center; right: 10px; }

/* Inputs: white, dark grey edge, orange focus ring. */
QLineEdit, QAbstractSpinBox, QComboBox, QPlainTextEdit {
    background: @white; border: 1px solid @darkgrey; border-radius: 2px; padding: 4px 6px;
    selection-background-color: @green; selection-color: @black; }
QLineEdit:hover, QAbstractSpinBox:hover, QComboBox:hover, QPlainTextEdit:hover { border-color: @black; }
QLineEdit:focus, QAbstractSpinBox:focus, QComboBox:focus, QPlainTextEdit:focus {
    border: 2px solid @orange; padding: 3px 5px; }
QLineEdit:disabled, QAbstractSpinBox:disabled, QComboBox:disabled, QPlainTextEdit:disabled {
    background: @lightgrey; border-color: @lightgrey; color: @darkgrey; }
QAbstractSpinBox { padding-right: 24px; }
QAbstractSpinBox:focus { padding-right: 23px; }
QAbstractSpinBox::up-button, QAbstractSpinBox::down-button { subcontrol-origin: border; width: 20px; border: none;
                                                             border-left: 1px solid @lightgrey; background: transparent; }
QAbstractSpinBox::up-button { subcontrol-position: top right; }
QAbstractSpinBox::down-button { subcontrol-position: bottom right; }
QAbstractSpinBox::up-button:hover, QAbstractSpinBox::down-button:hover { background: @lightgreen; }
QAbstractSpinBox::up-arrow { image: url(:/theme/chevron-up.png); width: 10px; height: 10px; }
QAbstractSpinBox::down-arrow { image: url(:/theme/chevron-down.png); width: 10px; height: 10px; }
QAbstractSpinBox::up-arrow:disabled, QAbstractSpinBox::up-arrow:off { image: url(:/theme/chevron-up-disabled.png); }
QAbstractSpinBox::down-arrow:disabled, QAbstractSpinBox::down-arrow:off { image: url(:/theme/chevron-down-disabled.png); }
QDateTimeEdit[calendarPopup="true"] { padding-right: 28px; }
QDateTimeEdit[calendarPopup="true"]:focus { padding-right: 27px; }
QDateTimeEdit::drop-down { subcontrol-origin: padding; subcontrol-position: center right; width: 24px; border: none; }
QDateTimeEdit::down-arrow { image: url(:/theme/chevron-down.png); width: 12px; height: 12px; }
QDateTimeEdit::down-arrow:disabled { image: url(:/theme/chevron-down-disabled.png); }
QComboBox { padding-right: 28px; }
QComboBox:focus { padding-right: 27px; }
QComboBox::drop-down { subcontrol-origin: padding; subcontrol-position: center right; width: 24px; border: none; }
QComboBox::down-arrow { image: url(:/theme/chevron-down.png); width: 12px; height: 12px; }
QComboBox::down-arrow:disabled { image: url(:/theme/chevron-down-disabled.png); }
QPlainTextEdit[readOnly="true"] { background: @white; border-color: @lightgrey; }
QComboBox QAbstractItemView { background: @white; border: 1px solid @middlegrey;
                              selection-background-color: @lightgreen; selection-color: @black; }

/* Tables: white rows split by thin lines, light grey header, green selection. */
QTableView { background: @white; border: 1px solid @lightgrey; gridline-color: @lightgrey;
             selection-background-color: @green; selection-color: @black; outline: 0; }
QTableView::item { border-bottom: 1px solid @lightgrey; padding: 0 8px; }
QTableView::item:hover { background: @lightgreen; }
QTableView::item:selected { background: @green; color: @black; }
QHeaderView::section { background: @lightgrey; color: @black; border: none; border-right: 1px solid @white;
                       padding: 6px 8px; font-weight: 500; }
QTableCornerButton::section { background: @lightgrey; border: none; }

QListWidget { background: @white; border: 1px solid @darkgrey; border-radius: 2px; outline: 0; }
QListWidget::item { padding: 3px 4px; }
QListWidget::item:hover { background: @lightgreen; }
QListWidget::item:selected { background: @green; color: @black; }

/* Group boxes become titled sections with a thin frame. */
QGroupBox { border: 1px solid @lightgrey; border-radius: 2px; margin-top: 28px; padding: 8px 12px 12px 12px;
            font-weight: 500; }
QGroupBox::title { subcontrol-origin: margin; subcontrol-position: top left; left: 0; padding: 0 0 8px 0; font-size: 15px; }

QMenu { background: @white; border: 1px solid @middlegrey; padding: 4px 0; }
QMenu::item { padding: 6px 24px 6px 28px; }
QMenu::item:selected { background: @lightgreen; color: @black; }
QMenu::separator { height: 1px; background: @lightgrey; margin: 4px 0; }

QSplitter::handle { background: transparent; }
QSplitter::handle:hover { background: @green; }
QSplitter::handle:horizontal { width: 9px; }
QSplitter::handle:vertical { height: 9px; }

QScrollBar:vertical { background: transparent; width: 10px; margin: 0; }
QScrollBar:horizontal { background: transparent; height: 10px; margin: 0; }
QScrollBar::handle { background: @middlegrey; border-radius: 3px; margin: 2px; }
QScrollBar::handle:vertical { min-height: 24px; }
QScrollBar::handle:horizontal { min-width: 24px; }
QScrollBar::handle:hover { background: @darkgrey; }
QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; }
QScrollBar::add-page, QScrollBar::sub-page { background: none; }

/* Text roles. */
QLabel[role="title"] { font-size: 24px; font-weight: 300; }
QLabel[role="fieldLabel"] { color: @darkgrey; }
QLabel[role="hint"] { color: @darkgrey; }
QLabel[role="emptyState"] { background: transparent; color: @black; border: 1px dashed @middlegrey; border-radius: 2px; padding: 32px; }

/* Command outcome: quiet confirmation with a green bar, or an error in red. */
QLabel[outcome="ok"] { color: @black; background: @lightgreen; border: none; border-left: 4px solid @green; }
QLabel[outcome="error"] { color: @error; background: #F6E3E1; border: none; border-left: 4px solid @error; }

QLabel#startupErrorBanner { color: @error; background: #F6E3E1; border-left: 4px solid @error;
                            padding: 10px 16px; font-weight: 500; }
)";
    const std::pair<const char *, QColor> colours[] = {
        {"@white", White},           {"@black", Black},           {"@lightgreen", LightGreen},
        {"@lightgrey", LightGrey},   {"@lightorange", LightOrange}, {"@middlegrey", MiddleGrey},
        {"@darkgrey", DarkGrey},     {"@green", Green},           {"@orange", Orange},
        {"@error", Error},
    };
    for (const auto &[name, colour] : colours)
        qss.replace(QLatin1String(name), hex(colour));
    return qss;
}

void repolish(QWidget *w)
{
    w->style()->unpolish(w);
    w->style()->polish(w);
    w->update();
}

/// The official logo, if its file was added to assets/brand/ (see src/CMakeLists.txt), rendered at
/// @p height logical pixels for a screen with device pixel ratio @p ratio. Null if there is no logo.
QPixmap logo(int height, qreal ratio)
{
    for (const char *path : {":/brand/zaptec-logo.svg", ":/brand/zaptec-logo.png"}) {
        QImageReader reader(path);
        if (!reader.canRead())
            continue;
        const QSize size = reader.size(); // SVGs are rendered at the requested size, so they stay sharp
        if (size.isValid() && size.height() > 0)
            reader.setScaledSize(QSize(qRound(size.width() * height * ratio / size.height()), qRound(height * ratio)));
        QPixmap pixmap = QPixmap::fromImage(reader.read());
        if (pixmap.isNull())
            continue;
        pixmap.setDevicePixelRatio(ratio);
        return pixmap;
    }
    return {};
}

} // namespace

void apply(QApplication &app)
{
    QApplication::setStyle(new Style);

    QPalette p;
    p.setColor(QPalette::Window, LightGreen);
    p.setColor(QPalette::WindowText, Black);
    p.setColor(QPalette::Base, White);
    p.setColor(QPalette::AlternateBase, LightGreen);
    p.setColor(QPalette::Text, Black);
    p.setColor(QPalette::Button, White);
    p.setColor(QPalette::ButtonText, Black);
    p.setColor(QPalette::Highlight, Green);
    p.setColor(QPalette::HighlightedText, Black);
    p.setColor(QPalette::ToolTipBase, Black);
    p.setColor(QPalette::ToolTipText, White);
    p.setColor(QPalette::PlaceholderText, DarkGrey);
    p.setColor(QPalette::Link, Black);
    p.setColor(QPalette::Accent, Orange);
    for (auto role : {QPalette::WindowText, QPalette::Text, QPalette::ButtonText})
        p.setColor(QPalette::Disabled, role, DarkGrey);
    app.setPalette(p);

    // Söhne is the brand font (licensed per user, never bundled); Segoe UI is the brand's Office font.
    // Without either, the platform UI font is used.
    QFont font = QApplication::font();
    font.setFamilies({"Söhne", "Segoe UI", font.family()});
    app.setFont(font);

    app.setStyleSheet(styleSheet());
}

QFont monoFont()
{
    QFont mono = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    mono.setPointSizeF(QGuiApplication::font().pointSizeF());
    return mono;
}

void makeCard(QWidget *widget)
{
    widget->setObjectName("card");
    widget->setAttribute(Qt::WA_StyledBackground);
    QPalette p = widget->palette();
    p.setColor(QPalette::Window, White); // children that fill with the window colour stay white
    widget->setPalette(p);
}

void setPrimary(QPushButton *button)
{
    button->setProperty("primary", true);
    button->setDefault(false);
    repolish(button);
}

void showOutcome(QLabel *label, const QString &text, bool ok)
{
    label->setProperty("outcome", ok ? "ok" : "error");
    label->setMargin(8); // style sheet padding is not re-applied when the property changes
    label->setText(text);
    repolish(label);
    label->show();
}

void clearOutcome(QLabel *label)
{
    label->setProperty("outcome", QVariant());
    label->clear();
    label->hide();
    repolish(label);
}

QPixmap dot(Dot kind)
{
    const qreal ratio = qApp ? qApp->devicePixelRatio() : 1.0;
    const int size = 12;
    QPixmap pixmap(QSize(size, size) * ratio);
    pixmap.setDevicePixelRatio(ratio);
    pixmap.fill(Qt::transparent);

    QColor fill = Qt::transparent, edge = Black;
    switch (kind) {
    case Dot::Connected: fill = Black; break;
    case Dot::Available: fill = Green; break;
    case Dot::Charging: fill = Black; break;
    case Dot::Busy: fill = LightGreen; edge = DarkGrey; break;
    case Dot::Unavailable: fill = LightOrange; edge = DarkGrey; break;
    case Dot::Faulted: fill = Error; edge = Error; break;
    case Dot::Disconnected: edge = DarkGrey; break;
    }

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(QPen(edge, 1.5));
    painter.setBrush(fill);
    painter.drawEllipse(QRectF(1.5, 1.5, size - 3, size - 3));
    return pixmap;
}

QWidget *makeHeader(QWidget *nav, QWidget *parent)
{
    auto *header = new QWidget(parent);
    header->setObjectName("appHeader");
    header->setAttribute(Qt::WA_StyledBackground);
    auto *layout = new QHBoxLayout(header);
    layout->setContentsMargins(16, 0, 24, 0);
    layout->setSpacing(0);

    // The official SVG already has a margin of about 22 % of its height on every side. With the extra
    // label margins, the clear space around the logo is at least the width of the Z-mark, as the brand requires.
    auto *logoLabel = new QLabel(header);
    const QPixmap logoPixmap = logo(36, header->devicePixelRatioF());
    if (logoPixmap.isNull()) {
        // Never draw an imitation of the logo. The official file goes in assets/brand/.
        logoLabel->setObjectName("logoPlaceholder");
        logoLabel->setText("Zaptec logo");
        logoLabel->setToolTip("Placeholder: add the official logo as assets/brand/zaptec-logo.svg or .png");
    } else {
        logoLabel->setObjectName("logo");
        logoLabel->setAccessibleName("Zaptec");
        logoLabel->setPixmap(logoPixmap);
        logoLabel->setContentsMargins(0, 11, 0, 11);
    }
    layout->addWidget(logoLabel, 0, Qt::AlignVCenter);
    layout->addSpacing(24);

    auto *name = new QLabel("SleekOCPP", header);
    name->setObjectName("appName");
    layout->addWidget(name, 0, Qt::AlignVCenter);
    layout->addWidget(nav, 0, Qt::AlignBottom);
    layout->addStretch(1);
    return header;
}

} // namespace Theme
