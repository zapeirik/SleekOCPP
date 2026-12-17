#include "gui/WindowChrome.h"

#include <QGuiApplication>
#include <QHBoxLayout>
#include <QMainWindow>
#include <QMouseEvent>
#include <QPainter>
#include <QToolButton>
#include <QWindow>

#include "gui/Theme.h"

namespace {

#if defined(Q_OS_MACOS) && QT_VERSION >= QT_VERSION_CHECK(6, 9, 0)

/// macOS: content under a transparent title bar. Keeps the header content below the native window buttons.
class SafeAreaHelper : public QObject
{
public:
    SafeAreaHelper(QMainWindow *window, QWidget *header) : QObject(window), m_window(window), m_header(header)
    {
        m_base = header->layout()->contentsMargins();
        window->setWindowFlag(Qt::ExpandedClientAreaHint);
        window->setWindowFlag(Qt::NoTitleBarBackgroundHint);
        // Only the header makes room for the title bar; everything else is laid out below it.
        for (QWidget *w : {static_cast<QWidget *>(window), window->centralWidget(), header})
            w->setAttribute(Qt::WA_ContentsMarginsRespectsSafeArea, false);
        // Whatever shows above the header (the title bar strip) is green like the header; the page below stays light green.
        QWidget *central = window->centralWidget();
        central->setObjectName("appCentral");
        central->setAttribute(Qt::WA_StyledBackground);
        window->setStyleSheet(QString("QMainWindow { background: %1; } QWidget#appCentral { background: %2; }")
                                  .arg(Theme::Green.name(), Theme::LightGreen.name()));
        window->installEventFilter(this);
        header->installEventFilter(this);
    }

    bool eventFilter(QObject *object, QEvent *event) override
    {
        if (object == m_window && event->type() == QEvent::Show && !m_connected && m_window->windowHandle()) {
            m_connected = true;
            connect(m_window->windowHandle(), &QWindow::safeAreaMarginsChanged, this, [this] { update(); });
            update();
        }
        // The expanded client area has no native drag region, so the header moves the window.
        if (object == m_header && event->type() == QEvent::MouseButtonPress && m_window->windowHandle()) {
            auto *e = static_cast<QMouseEvent *>(event);
            if (e->button() == Qt::LeftButton && !m_header->childAt(e->position().toPoint())) {
                m_window->windowHandle()->startSystemMove();
                return true;
            }
        }
        if (object == m_header && event->type() == QEvent::MouseButtonDblClick) {
            m_window->isMaximized() ? m_window->showNormal() : m_window->showMaximized();
            return true;
        }
        return false;
    }

private:
    void update()
    {
        const QMargins safe = m_window->windowHandle()->safeAreaMargins();
        QMargins m = m_base;
        m.setTop(m_base.top() + safe.top());
        m_header->layout()->setContentsMargins(m);
    }

    QMainWindow *m_window;
    QWidget *m_header;
    QMargins m_base;
    bool m_connected = false;
};

#else

enum class Glyph { Minimise, Maximise, Restore, Close };

/// Thin black line icons for the window buttons, drawn to match the outline style of the app.
QIcon glyph(Glyph kind, qreal ratio)
{
    const int size = 16;
    QPixmap pixmap(QSize(size, size) * ratio);
    pixmap.setDevicePixelRatio(ratio);
    pixmap.fill(Qt::transparent);
    QPainter p(&pixmap);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(QPen(Theme::Black, 1.25, Qt::SolidLine, Qt::SquareCap, Qt::MiterJoin));
    p.setBrush(Qt::NoBrush);
    switch (kind) {
    case Glyph::Minimise:
        p.drawLine(QPointF(3.5, 8.5), QPointF(12.5, 8.5));
        break;
    case Glyph::Maximise:
        p.drawRect(QRectF(3.5, 3.5, 9, 9));
        break;
    case Glyph::Restore:
        p.drawRect(QRectF(3.5, 5.5, 7, 7));
        p.drawPolyline(QPolygonF({QPointF(5.5, 5.5), QPointF(5.5, 3.5), QPointF(12.5, 3.5), QPointF(12.5, 10.5),
                                  QPointF(10.5, 10.5)}));
        break;
    case Glyph::Close:
        p.drawLine(QPointF(4, 4), QPointF(12, 12));
        p.drawLine(QPointF(12, 4), QPointF(4, 12));
        break;
    }
    return QIcon(pixmap);
}

/// Frameless window: header buttons, dragging by the header, and resizing from the window edges.
class FramelessHelper : public QObject
{
public:
    FramelessHelper(QMainWindow *window, QWidget *header) : QObject(window), m_window(window), m_header(header)
    {
        window->setWindowFlag(Qt::FramelessWindowHint);
        const qreal ratio = header->devicePixelRatioF();

        auto *layout = qobject_cast<QHBoxLayout *>(header->layout());
        QMargins margins = layout->contentsMargins();
        margins.setRight(8);
        layout->setContentsMargins(margins);
        auto button = [&](Glyph kind, const QString &tip) {
            auto *b = new QToolButton(header);
            b->setObjectName("windowButton");
            b->setIcon(glyph(kind, ratio));
            b->setIconSize(QSize(16, 16));
            b->setToolTip(tip);
            b->setFocusPolicy(Qt::NoFocus);
            layout->addWidget(b, 0, Qt::AlignVCenter);
            return b;
        };
        auto *minimise = button(Glyph::Minimise, "Minimise");
        m_maximise = button(Glyph::Maximise, "Maximise");
        auto *close = button(Glyph::Close, "Close");
        m_maximiseIcon = glyph(Glyph::Maximise, ratio);
        m_restoreIcon = glyph(Glyph::Restore, ratio);
        connect(minimise, &QToolButton::clicked, window, &QWidget::showMinimized);
        connect(m_maximise, &QToolButton::clicked, this, &FramelessHelper::toggleMaximised);
        connect(close, &QToolButton::clicked, window, &QWidget::close);

        header->installEventFilter(this);
        window->installEventFilter(this);
    }

    ~FramelessHelper() override { setResizeCursor({}); }

    bool eventFilter(QObject *object, QEvent *event) override
    {
        if (object == m_header)
            return headerEvent(event);
        if (object == m_window) {
            if (event->type() == QEvent::Show && !m_handle && m_window->windowHandle()) {
                // Mouse events of the whole window, before any child widget gets them.
                m_handle = m_window->windowHandle();
                m_handle->installEventFilter(this);
            } else if (event->type() == QEvent::WindowStateChange) {
                const bool maximised = m_window->isMaximized();
                m_maximise->setIcon(maximised ? m_restoreIcon : m_maximiseIcon);
                m_maximise->setToolTip(maximised ? "Restore" : "Maximise");
            }
            return false;
        }
        if (object == m_handle)
            return windowEvent(event);
        return false;
    }

private:
    /// Presses on the header background (not on tabs or buttons, which accept their own presses).
    bool headerEvent(QEvent *event)
    {
        if (event->type() != QEvent::MouseButtonPress && event->type() != QEvent::MouseButtonDblClick)
            return false;
        if (static_cast<QMouseEvent *>(event)->button() != Qt::LeftButton || !m_handle)
            return false;
        if (event->type() == QEvent::MouseButtonDblClick)
            toggleMaximised();
        else
            m_handle->startSystemMove();
        return true;
    }

    bool windowEvent(QEvent *event)
    {
        switch (event->type()) {
        case QEvent::MouseMove: {
            const auto *e = static_cast<QMouseEvent *>(event);
            if (e->buttons() == Qt::NoButton)
                setResizeCursor(edgesAt(e->position()));
            return false;
        }
        case QEvent::MouseButtonPress: {
            const auto *e = static_cast<QMouseEvent *>(event);
            const Qt::Edges edges = edgesAt(e->position());
            if (e->button() != Qt::LeftButton || !edges)
                return false;
            m_handle->startSystemResize(edges);
            return true;
        }
        case QEvent::Leave:
            setResizeCursor({});
            return false;
        default:
            return false;
        }
    }

    Qt::Edges edgesAt(const QPointF &pos) const
    {
        if (m_window->isMaximized() || m_window->isFullScreen())
            return {};
        const int border = 6;
        const QSize size = m_handle->size();
        Qt::Edges edges;
        if (pos.x() < border)
            edges |= Qt::LeftEdge;
        if (pos.x() >= size.width() - border)
            edges |= Qt::RightEdge;
        if (pos.y() < border)
            edges |= Qt::TopEdge;
        if (pos.y() >= size.height() - border)
            edges |= Qt::BottomEdge;
        return edges;
    }

    void setResizeCursor(Qt::Edges edges)
    {
        if (edges == m_cursorEdges)
            return;
        if (m_cursorEdges)
            QGuiApplication::restoreOverrideCursor();
        m_cursorEdges = edges;
        if (!edges)
            return;
        Qt::CursorShape shape = Qt::SizeVerCursor;
        if (edges == (Qt::LeftEdge | Qt::TopEdge) || edges == (Qt::RightEdge | Qt::BottomEdge))
            shape = Qt::SizeFDiagCursor;
        else if (edges == (Qt::RightEdge | Qt::TopEdge) || edges == (Qt::LeftEdge | Qt::BottomEdge))
            shape = Qt::SizeBDiagCursor;
        else if (edges & (Qt::LeftEdge | Qt::RightEdge))
            shape = Qt::SizeHorCursor;
        QGuiApplication::setOverrideCursor(shape);
    }

    void toggleMaximised()
    {
        if (m_window->isMaximized())
            m_window->showNormal();
        else
            m_window->showMaximized();
    }

    QMainWindow *m_window;
    QWidget *m_header;
    QWindow *m_handle = nullptr;
    QToolButton *m_maximise;
    QIcon m_maximiseIcon, m_restoreIcon;
    Qt::Edges m_cursorEdges;
};

#endif

} // namespace

namespace WindowChrome {

void install(QMainWindow *window, QWidget *header)
{
    if (qEnvironmentVariableIntValue("SLEEKOCPP_NATIVE_TITLEBAR") != 0)
        return;
#if defined(Q_OS_MACOS)
#if QT_VERSION >= QT_VERSION_CHECK(6, 9, 0)
    new SafeAreaHelper(window, header);
#else
    Q_UNUSED(window); // the native title bar stays
    Q_UNUSED(header);
#endif
#else
    new FramelessHelper(window, header);
#endif
}

} // namespace WindowChrome
