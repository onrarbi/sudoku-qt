#include "cell_widget.h"

#include "sudoku_constants.h"

namespace
{
	using namespace SudokuConstants;
	constexpr int min_cell_size = 40;
	constexpr int thin_border_width = 1;
	constexpr int thick_border_width = 3;
	constexpr double number_font_scale = 1.6;
	constexpr int candidate_font_scale = 5;

	QColor default_background_color()
	{
		return QColor(255, 255, 255);
	}

	QColor selected_background_color()
	{
		return QColor(195, 220, 250);
	}

	QColor same_value_background_color()
	{
		return QColor(181, 195, 222);
	}

	QColor area_background_color()
	{
		return QColor(221, 238, 255);
	}

	QColor fixed_background_color()
	{
		return QColor(238, 238, 238);
	}

	QColor conflict_background_color()
	{
		return QColor(255, 210, 210);
	}

	QColor selected_conflict_background_color()
	{
		return QColor(245, 180, 200);
	}

	QColor strategy_background_color()
	{
		return QColor(127, 227, 127);
	}

	QColor border_color()
	{
		return QColor(140, 140, 140);
	}

	QColor fixed_number_color()
	{
		return QColor(43, 43, 43);
	}

	QColor user_number_color()
	{
		return QColor(50, 80, 150);
	}

	QColor conflict_number_color()
	{
		return QColor(193, 0, 32);
	}

	QColor candidate_number_color()
	{
		return QColor(90, 90, 90);
	}
}	 // namespace

CellWidget::CellWidget(int row, int column, QWidget *parent) :
	QWidget(parent), row_(row), column_(column), value_(empty_value), fixed_(false), selected_highlighted_(false),
	same_value_highlighted_(false), area_highlighted_(false), conflict_highlighted_(false), strategy_highlighted_(false)
{
	setMinimumSize(min_cell_size, min_cell_size);
	setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
}

int CellWidget::get_row() const
{
	return row_;
}

int CellWidget::get_column() const
{
	return column_;
}

int CellWidget::get_value() const
{
	return value_;
}

bool CellWidget::is_fixed() const
{
	return fixed_;
}

void CellWidget::set_value(int value, bool fixed)
{
	if (!is_valid_value(value))
	{
		return;
	}

	value_ = value;
	fixed_ = fixed && value_ != empty_value;

	if (value != empty_value)
	{
		candidates_.clear();
	}

	update();
}

void CellWidget::clear_cell()
{
	value_ = empty_value;
	fixed_ = false;
	candidates_.clear();

	update();
}

void CellWidget::set_highlight(bool &highlighted, bool enabled)
{
	highlighted = enabled;

	update();
}

void CellWidget::highlight_selected(bool enabled)
{
	set_highlight(selected_highlighted_, enabled);
}

void CellWidget::highlight_same_value(bool enabled)
{
	set_highlight(same_value_highlighted_, enabled);
}

void CellWidget::highlight_area(bool enabled)
{
	set_highlight(area_highlighted_, enabled);
}

void CellWidget::highlight_conflict(bool enabled)
{
	set_highlight(conflict_highlighted_, enabled);
}

void CellWidget::highlight_strategy(bool enabled)
{
	set_highlight(strategy_highlighted_, enabled);
}

void CellWidget::disable_highlights()
{
	selected_highlighted_ = false;
	same_value_highlighted_ = false;
	area_highlighted_ = false;

	update();
}

void CellWidget::set_candidates(const QVector< int > &candidates)
{
	candidates_ = candidates;

	update();
}

void CellWidget::mousePressEvent(QMouseEvent *event)
{
	if (event->button() != Qt::LeftButton)
	{
		QWidget::mousePressEvent(event);
		return;
	}

	emit clicked(row_, column_);
	event->accept();
}

void CellWidget::paintEvent(QPaintEvent *event)
{
	Q_UNUSED(event);

	QPainter painter(this);

	painter.fillRect(rect(), get_background_color());

	draw_grid(painter);

	if (value_ == empty_value)
	{
		draw_candidates(painter);
	}
	else
	{
		draw_value(painter);
	}
}

bool CellWidget::is_valid_value(int value) const
{
	return value == empty_value || (min_value <= value && value <= max_value);
}

bool CellWidget::has_candidate(int value) const
{
	return candidates_.contains(value);
}

QColor CellWidget::get_background_color() const
{
	if (conflict_highlighted_ && selected_highlighted_)
	{
		return selected_conflict_background_color();
	}

	if (conflict_highlighted_)
	{
		return conflict_background_color();
	}

	if (strategy_highlighted_)
	{
		return strategy_background_color();
	}

	if (selected_highlighted_)
	{
		return selected_background_color();
	}

	if (same_value_highlighted_)
	{
		return same_value_background_color();
	}

	if (area_highlighted_)
	{
		return area_background_color();
	}

	if (fixed_)
	{
		return fixed_background_color();
	}

	return default_background_color();
}

QColor CellWidget::get_number_color() const
{
	if (fixed_)
	{
		return fixed_number_color();
	}

	if (conflict_highlighted_)
	{
		return conflict_number_color();
	}

	return user_number_color();
}

void CellWidget::draw_grid(QPainter &painter)
{
	QPen thin_pen(border_color(), thin_border_width);
	QPen thick_pen(border_color(), thick_border_width);

	const int right = width() - 1;
	const int bottom = height() - 1;

	painter.setPen(row_ % block_size == 0 ? thick_pen : thin_pen);
	painter.drawLine(0, 0, right, 0);

	painter.setPen(column_ % block_size == 0 ? thick_pen : thin_pen);
	painter.drawLine(0, 0, 0, bottom);

	if (row_ == board_size - 1)
	{
		painter.setPen(thick_pen);
		painter.drawLine(0, bottom, right, bottom);
	}

	if (column_ == board_size - 1)
	{
		painter.setPen(thick_pen);
		painter.drawLine(right, 0, right, bottom);
	}
}

void CellWidget::draw_candidates(QPainter &painter)
{
	QFont candidate_font = painter.font();
	candidate_font.setPixelSize(height() / candidate_font_scale);
	candidate_font.setWeight(QFont::Normal);

	painter.setFont(candidate_font);
	painter.setPen(candidate_number_color());

	const int candidate_width = width() / block_size;
	const int candidate_height = height() / block_size;

	for (int candidate = min_value; candidate <= max_value; candidate++)
	{
		if (!has_candidate(candidate))
		{
			continue;
		}

		const int candidate_index = candidate - min_value;
		const int candidate_row = candidate_index / block_size;
		const int candidate_column = candidate_index % block_size;

		QRect candidate_rect(candidate_column * candidate_width, candidate_row * candidate_height, candidate_width, candidate_height);

		painter.drawText(candidate_rect, Qt::AlignCenter, QString::number(candidate));
	}
}

void CellWidget::draw_value(QPainter &painter)
{
	QFont number_font = painter.font();
	number_font.setPixelSize(height() / number_font_scale);
	number_font.setWeight(fixed_ ? QFont::DemiBold : QFont::Normal);

	painter.setFont(number_font);
	painter.setPen(get_number_color());

	painter.drawText(rect(), Qt::AlignCenter, QString::number(value_));
}
