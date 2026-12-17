#include "ChargePointListWidget.h"

#include <QHeaderView>
#include <QItemSelectionModel>
#include <QLabel>
#include <QSortFilterProxyModel>
#include <QStackedWidget>
#include <QTableView>
#include <QVBoxLayout>

#include "core/ChargePointModel.h"
#include "gui/Theme.h"

namespace {

/// Sorts the model and adds status dots and colours (the core model has no GUI dependencies, so they live here).
/// Status is never shown by colour alone: the dot sits next to the status text.
class ColoringProxy : public QSortFilterProxyModel
{
public:
    using QSortFilterProxyModel::QSortFilterProxyModel;

    QVariant data(const QModelIndex &index, int role) const override
    {
        if ((role != Qt::ForegroundRole && role != Qt::DecorationRole) || !index.isValid())
            return QSortFilterProxyModel::data(index, role);

        const bool connected = QSortFilterProxyModel::data(index, ChargePointModel::ConnectedRole).toBool();
        const QString status = QSortFilterProxyModel::data(index, ChargePointModel::StatusRole).toString();

        if (role == Qt::DecorationRole) {
            if (index.column() == ChargePointModel::ConnectionColumn)
                return Theme::dot(connected ? Theme::Dot::Connected : Theme::Dot::Disconnected);
            if (index.column() == ChargePointModel::StatusColumn && connected && !status.isEmpty())
                return Theme::dot(statusDot(status));
            return {};
        }

        if (!connected)
            return Theme::DarkGrey;
        if (index.column() == ChargePointModel::StatusColumn && status.contains("Faulted"))
            return Theme::Error;
        return {};
    }

private:
    /// Dot for the most important status in the text (a multi-connector text mixes statuses).
    static Theme::Dot statusDot(const QString &status)
    {
        if (status.contains("Faulted"))
            return Theme::Dot::Faulted;
        if (status.contains("Unavailable"))
            return Theme::Dot::Unavailable;
        if (status.contains("Charging"))
            return Theme::Dot::Charging;
        if (status.contains("Available"))
            return Theme::Dot::Available;
        return Theme::Dot::Busy; // Preparing, Suspended*, Finishing, Reserved
    }
};

} // namespace

ChargePointListWidget::ChargePointListWidget(ChargePointModel *model, const QString &emptyHint, QWidget *parent)
    : QWidget(parent), m_model(model)
{
    m_proxy = new ColoringProxy(this);
    m_proxy->setSourceModel(model);

    m_table = new QTableView(this);
    m_table->setModel(m_proxy);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setSortingEnabled(true);
    m_table->sortByColumn(ChargePointModel::IdColumn, Qt::AscendingOrder);
    m_table->verticalHeader()->hide();
    m_table->horizontalHeader()->setStretchLastSection(true);
    m_table->setShowGrid(false);

    auto *hint = new QLabel(emptyHint, this);
    hint->setObjectName("emptyHint");
    hint->setProperty("role", "emptyState");
    hint->setAlignment(Qt::AlignCenter);
    hint->setWordWrap(true);
    hint->setTextInteractionFlags(Qt::TextSelectableByMouse);

    m_pages = new QStackedWidget(this);
    m_pages->addWidget(hint);
    m_pages->addWidget(m_table);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(m_pages);

    connect(m_table->selectionModel(), &QItemSelectionModel::currentRowChanged, this,
            [this] { emit chargePointSelected(selectedId()); });
    // Column widths are fitted when rows appear; later changes keep what the user dragged.
    connect(model, &QAbstractItemModel::rowsInserted, this, [this] {
        updatePage();
        m_table->resizeColumnsToContents();
    });
    connect(model, &QAbstractItemModel::modelReset, this, [this] {
        updatePage();
        m_table->resizeColumnsToContents();
    });
    updatePage();
    m_table->resizeColumnsToContents();
}

void ChargePointListWidget::updatePage()
{
    m_pages->setCurrentIndex(m_model->rowCount() == 0 ? 0 : 1);
}

QString ChargePointListWidget::selectedId() const
{
    const QModelIndex current = m_table->currentIndex();
    return current.isValid() ? current.data(ChargePointModel::IdRole).toString() : QString();
}

void ChargePointListWidget::selectId(const QString &chargePointId)
{
    for (int row = 0; row < m_proxy->rowCount(); ++row) {
        const QModelIndex idx = m_proxy->index(row, 0);
        if (idx.data(ChargePointModel::IdRole).toString() == chargePointId) {
            m_table->setCurrentIndex(idx);
            return;
        }
    }
}
