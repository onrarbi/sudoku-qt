#include "board_widget.h"

#include "sudoku_constants.h"

namespace
{
	using namespace SudokuConstants;
	constexpr int no_cell_selected = -1;
	constexpr int grid_margin = 10;
}	 // namespace

BoardWidget::BoardWidget(QWidget *parent) :
	QWidget(parent), selected_row_(no_cell_selected), selected_column_(no_cell_selected)
{
	setFocusPolicy(Qt::StrongFocus);

	QGridLayout *grid = new QGridLayout(this);
	grid->setContentsMargins(grid_margin, grid_margin, grid_margin, grid_margin);
	grid->setSpacing(0);

	cells_.resize(cells_count);

	for (int row = 0; row < board_size; row++)
	{
		for (int column = 0; column < board_size; column++)
		{
			CellWidget *cell = new CellWidget(row, column, this);
			cells_[row * board_size + column] = cell;

			grid->addWidget(cell, row, column);

			connect(
				cell,
				&CellWidget::clicked,
				this,
				[this](int row, int column)
				{
					select_cell(row, column);
					setFocus();
				});
		}
	}
}

void BoardWidget::clear_board()
{
	selected_row_ = no_cell_selected;
	selected_column_ = no_cell_selected;

	disable_highlights();
	disable_conflicts();
	clear_strategy_highlights();

	for (CellWidget *cell : cells_)
	{
		if (cell != nullptr)
		{
			cell->clear_cell();
		}
	}
}

int BoardWidget::get_selected_row() const
{
	return selected_row_;
}

int BoardWidget::get_selected_column() const
{
	return selected_column_;
}

void BoardWidget::fill_from_sudoku_board(const SudokuBoard &sudoku_board)
{
	for (CellWidget *cell : cells_)
	{
		if (cell == nullptr)
		{
			continue;
		}

		const int row = cell->get_row();
		const int column = cell->get_column();

		cell->set_value(sudoku_board.get_cell_value(row, column), sudoku_board.is_fixed_cell(row, column));

		cell->set_candidates(sudoku_board.get_candidates(row, column));
	}

	update_highlights();
}

void BoardWidget::highlight_conflicts(const SudokuBoard &sudoku_board)
{
	disable_conflicts();

	QVector< SudokuBoard::Position > conflicted_positions = sudoku_board.get_conflicted_positions();
	for (const SudokuBoard::Position &position : conflicted_positions)
	{
		CellWidget *cell = get_cell(position.row, position.column);
		if (cell != nullptr)
		{
			cell->highlight_conflict(true);
		}
	}
}

void BoardWidget::highlight_strategy_positions(const QVector< SudokuBoard::Position > &positions)
{
	clear_strategy_highlights();

	for (const SudokuBoard::Position &position : positions)
	{
		CellWidget *cell = get_cell(position.row, position.column);
		if (cell != nullptr)
		{
			cell->highlight_strategy(true);
		}
	}
}

void BoardWidget::clear_strategy_highlights()
{
	for (CellWidget *cell : cells_)
	{
		if (cell != nullptr)
		{
			cell->highlight_strategy(false);
		}
	}
}

void BoardWidget::keyPressEvent(QKeyEvent *event)
{
	const int key = event->key();

	switch (key)
	{
	case Qt::Key_P:
		emit pencil_key_pressed();
		event->accept();
		return;

	case Qt::Key_F:
		emit fill_candidates_key_pressed();
		event->accept();
		return;

	case Qt::Key_H:
		emit strategy_key_pressed();
		event->accept();
		return;

	case Qt::Key_Z:
		emit undo_key_pressed();
		event->accept();
		return;

	default:
		break;
	}

	if (selected_row_ == no_cell_selected || selected_column_ == no_cell_selected)
	{
		QWidget::keyPressEvent(event);
		return;
	}

	if (Qt::Key_1 <= key && key <= Qt::Key_0 + max_value)
	{
		const int value = key - Qt::Key_0;

		emit digit_key_pressed(value);

		event->accept();
		return;
	}

	int new_row = selected_row_;
	int new_column = selected_column_;

	switch (key)
	{
	case Qt::Key_Backspace:
	case Qt::Key_Delete:
		emit erase_key_pressed();
		event->accept();
		return;

	case Qt::Key_Left:
		new_column--;
		break;

	case Qt::Key_Right:
		new_column++;
		break;

	case Qt::Key_Up:
		new_row--;
		break;

	case Qt::Key_Down:
		new_row++;
		break;

	default:
		QWidget::keyPressEvent(event);
		return;
	}

	select_cell(new_row, new_column);
	event->accept();
}

CellWidget *BoardWidget::get_cell(int row, int column) const
{
	if (!is_valid_position(row, column))
	{
		return nullptr;
	}

	return cells_[row * board_size + column];
}

bool BoardWidget::is_valid_position(int row, int column) const
{
	return 0 <= row && 0 <= column && row < board_size && column < board_size;
}

void BoardWidget::select_cell(int row, int column)
{
	CellWidget *cell = get_cell(row, column);
	if (cell == nullptr)
	{
		return;
	}

	disable_highlights();

	selected_row_ = row;
	selected_column_ = column;

	update_highlights();

	emit cell_selected(row, column);
}

void BoardWidget::disable_highlights()
{
	for (CellWidget *cell : cells_)
	{
		if (cell != nullptr)
		{
			cell->disable_highlights();
		}
	}
}

void BoardWidget::update_highlights()
{
	CellWidget *selected_cell = get_cell(selected_row_, selected_column_);
	if (selected_cell == nullptr)
	{
		return;
	}

	const int selected_value = selected_cell->get_value();

	for (CellWidget *cell : cells_)
	{
		if (cell == nullptr)
		{
			continue;
		}

		const bool is_selected_cell = (cell == selected_cell);
		const bool is_same_value = selected_value != empty_value && cell->get_value() == selected_value;
		const bool is_area = is_in_selected_area(cell->get_row(), cell->get_column());

		cell->highlight_same_value(is_same_value && !is_selected_cell);
		cell->highlight_area(is_area && !is_selected_cell);
	}
	selected_cell->highlight_selected(true);
}

void BoardWidget::disable_conflicts()
{
	for (CellWidget *cell : cells_)
	{
		if (cell != nullptr)
		{
			cell->highlight_conflict(false);
		}
	}
}

bool BoardWidget::is_in_selected_area(int row, int column) const
{
	return row == selected_row_ || column == selected_column_ ||
		   (row / block_size == selected_row_ / block_size && column / block_size == selected_column_ / block_size);
}
