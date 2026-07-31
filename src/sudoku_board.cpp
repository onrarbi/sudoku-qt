#include "sudoku_board.h"

#include "sudoku_constants.h"

namespace
{
	using namespace SudokuConstants;
}

SudokuBoard::SudokuBoard()
{
	cells_.resize(cells_count);
	clear_board();
}

QVector< SudokuBoard::Position > SudokuBoard::get_conflicted_positions() const
{
	bool conflicted[cells_count] = {};

	mark_conflicts_in_row(conflicted);
	mark_conflicts_in_column(conflicted);
	mark_conflicts_in_block(conflicted);

	QVector< Position > conflicted_positions;

	for (int index = 0; index < cells_count; index++)
	{
		if (conflicted[index])
		{
			conflicted_positions.push_back(get_cell_position(index));
		}
	}

	return conflicted_positions;
}

bool SudokuBoard::set_fixed_value(int row, int column, int value)
{
	if (!is_valid_position(row, column) || !is_settable_value(value))
	{
		return false;
	}

	const int position = get_cell_index(row, column);
	Cell &cell = cells_[position];

	if (cell.fixed || cell.value != empty_value || !can_set_value(row, column, value))
	{
		return false;
	}

	cell.value = value;
	cell.fixed = true;
	cell.candidates.clear();

	return true;
}

bool SudokuBoard::set_user_value(int row, int column, int value)
{
	if (!is_valid_position(row, column) || !is_settable_value(value))
	{
		return false;
	}

	const int position = get_cell_index(row, column);
	Cell &cell = cells_[position];

	if (cell.fixed)
	{
		return false;
	}

	CellState old_state = get_cell_state(position);

	cell.value = value;
	cell.candidates.clear();

	return add_cell_to_history(position, old_state);
}

bool SudokuBoard::clear_user_value(int row, int column)
{
	if (!is_valid_position(row, column))
	{
		return false;
	}

	const int position = get_cell_index(row, column);
	Cell &cell = cells_[position];

	if (cell.fixed || cell.value == empty_value)
	{
		return false;
	}

	CellState old_state = get_cell_state(position);

	cell.value = empty_value;
	cell.candidates.clear();

	return add_cell_to_history(position, old_state);
}

QVector< int > SudokuBoard::get_candidates(int row, int column) const
{
	if (!is_valid_position(row, column))
	{
		return QVector< int >();
	}

	return cells_[get_cell_index(row, column)].candidates;
}

int SudokuBoard::get_cell_value(int row, int column) const
{
	if (!is_valid_position(row, column))
	{
		return empty_value;
	}

	return cells_[get_cell_index(row, column)].value;
}

bool SudokuBoard::is_fixed_cell(int row, int column) const
{
	if (!is_valid_position(row, column))
	{
		return false;
	}

	return cells_[get_cell_index(row, column)].fixed;
}

bool SudokuBoard::is_filled() const
{
	for (const Cell &cell : cells_)
	{
		if (cell.value == empty_value)
		{
			return false;
		}
	}

	return true;
}

bool SudokuBoard::has_conflicts() const
{
	return !get_conflicted_positions().isEmpty();
}

bool SudokuBoard::set_candidate(int row, int column, int value)
{
	if (!is_valid_position(row, column) || !is_settable_value(value))
	{
		return false;
	}

	const int position = get_cell_index(row, column);
	Cell &cell = cells_[position];

	if (cell.fixed || cell.value != empty_value)
	{
		return false;
	}

	CellState old_state = get_cell_state(position);

	if (cell.candidates.contains(value))
	{
		cell.candidates.removeOne(value);
		return add_cell_to_history(position, old_state);
	}

	if (!can_set_value(row, column, value))
	{
		return false;
	}

	cell.candidates.push_back(value);
	return add_cell_to_history(position, old_state);
}

bool SudokuBoard::clear_candidates(int row, int column)
{
	if (!is_valid_position(row, column))
	{
		return false;
	}

	const int position = get_cell_index(row, column);
	Cell &cell = cells_[position];

	if (cell.fixed || cell.value != empty_value || cell.candidates.isEmpty())
	{
		return false;
	}

	CellState old_state = get_cell_state(position);
	cell.candidates.clear();
	return add_cell_to_history(position, old_state);
}

bool SudokuBoard::remove_candidates_from_cells(const QVector< Position > &positions, const QVector< int > &candidates)
{
	QVector< CellChange > changes;

	for (const Position &position_data : positions)
	{
		if (!is_valid_position(position_data.row, position_data.column))
		{
			continue;
		}

		const int position = get_cell_index(position_data.row, position_data.column);
		Cell &cell = cells_[position];
		if (cell.fixed || cell.value != empty_value)
		{
			continue;
		}

		const CellState old_state = get_cell_state(position);

		for (int candidate : candidates)
		{
			cell.candidates.removeOne(candidate);
		}

		append_cell_change(changes, position, old_state);
	}

	return add_move_to_history(changes);
}

bool SudokuBoard::fill_candidates()
{
	QVector< CellChange > changes;

	for (int index = 0; index < cells_.size(); index++)
	{
		Cell &cell = cells_[index];
		const CellState old_state = get_cell_state(index);

		cell.candidates.clear();

		if (cell.value != empty_value)
		{
			append_cell_change(changes, index, old_state);
			continue;
		}

		const Position cell_position = get_cell_position(index);

		for (int value = min_value; value <= max_value; value++)
		{
			if (can_set_value(cell_position.row, cell_position.column, value))
			{
				cell.candidates.push_back(value);
			}
		}

		append_cell_change(changes, index, old_state);
	}

	return add_move_to_history(changes);
}

bool SudokuBoard::can_set_value(int row, int column, int value) const
{
	if (!is_valid_position(row, column) || !is_settable_value(value))
	{
		return false;
	}

	return !has_value_in_row(row, value) && !has_value_in_column(column, value) && !has_value_in_block(row, column, value);
}

bool SudokuBoard::has_history() const
{
	return !history_.isEmpty();
}

void SudokuBoard::clear_history()
{
	history_.clear();
}

void SudokuBoard::clear_board()
{
	for (Cell &cell : cells_)
	{
		cell.value = empty_value;
		cell.candidates.clear();
		cell.fixed = false;
	}
	clear_history();
}

bool SudokuBoard::undo()
{
	if (!has_history())
	{
		return false;
	}

	const Move move = history_.takeLast();

	for (const CellChange &change : move.changes)
	{
		set_cell_state(change.position, change.old_state);
	}

	return true;
}

QStringList SudokuBoard::history_to_text() const
{
	QStringList lines;

	for (const Move &move : history_)
	{
		lines.push_back("Move " + QString::number(move.changes.size()));
		for (const CellChange &change : move.changes)
		{
			QString line;

			line += QString::number(change.position) + " ";
			line += QString::number(change.old_state.value) + " ";
			line += candidates_list_to_text(change.old_state.candidates) + " ";
			line += QString::number(change.new_state.value) + " ";
			line += candidates_list_to_text(change.new_state.candidates);

			lines.push_back(line);
		}
	}

	return lines;
}

QStringList SudokuBoard::candidates_to_text() const
{
	QStringList lines;

	for (int row = 0; row < board_size; row++)
	{
		QString line;

		for (int column = 0; column < board_size; column++)
		{
			if (column != 0)
			{
				line += " ";
			}

			line += candidates_list_to_text(get_candidates(row, column));
		}

		lines.push_back(line);
	}

	return lines;
}

QStringList SudokuBoard::fixed_to_text() const
{
	QStringList lines;

	for (int row = 0; row < board_size; row++)
	{
		QString line;

		for (int column = 0; column < board_size; column++)
		{
			line += is_fixed_cell(row, column) ? "1" : "0";
		}

		lines.push_back(line);
	}

	return lines;
}

QStringList SudokuBoard::values_to_text() const
{
	QStringList lines;

	for (int row = 0; row < board_size; row++)
	{
		QString line;

		for (int column = 0; column < board_size; column++)
		{
			line += QString::number(get_cell_value(row, column));
		}

		lines.push_back(line);
	}

	return lines;
}

bool SudokuBoard::load_from_text(
	const QStringList &values_lines,
	const QStringList &fixed_lines,
	const QStringList &candidates_lines,
	const QStringList &history_lines,
	QString &error_message)
{
	if (values_lines.size() != board_size || fixed_lines.size() != board_size)
	{
		error_message = "Invalid board size";
		return false;
	}

	clear_board();

	for (int row = 0; row < board_size; row++)
	{
		if (values_lines[row].size() != board_size || fixed_lines[row].size() != board_size)
		{
			error_message = "Invalid board size";
			return false;
		}

		for (int column = 0; column < board_size; column++)
		{
			const int value = values_lines[row][column].digitValue();
			if (!is_valid_value(value))
			{
				error_message = "Sudoku file contains invalid values";
				return false;
			}

			const QChar fixed_value = fixed_lines[row][column];
			if (fixed_value != '0' && fixed_value != '1')
			{
				error_message = "Sudoku file contains invalid fixed values";
				return false;
			}

			const bool fixed = (fixed_value == '1');
			if (fixed && value == empty_value)
			{
				error_message = "Sudoku file contains fixed empty cell";
				return false;
			}

			const int position = get_cell_index(row, column);

			cells_[position].value = value;
			cells_[position].fixed = fixed;
			cells_[position].candidates.clear();
		}
	}

	if (!load_candidates_from_text(candidates_lines, error_message))
	{
		return false;
	}

	if (!load_history_from_text(history_lines, error_message))
	{
		return false;
	}

	error_message.clear();
	return true;
}

int SudokuBoard::get_cell_index(int row, int column) const
{
	return row * board_size + column;
}

SudokuBoard::Position SudokuBoard::get_cell_position(int index) const
{
	Position position;
	position.row = index / board_size;
	position.column = index % board_size;

	return position;
}

bool SudokuBoard::is_valid_position(int row, int column) const
{
	return 0 <= row && 0 <= column && row < board_size && column < board_size;
}

bool SudokuBoard::is_settable_value(int value) const
{
	return min_value <= value && value <= max_value;
}

bool SudokuBoard::is_valid_value(int value) const
{
	return value == empty_value || is_settable_value(value);
}

void SudokuBoard::mark_conflicts_in_row(bool conflicted[]) const
{
	int positions[board_size];

	for (int row = 0; row < board_size; row++)
	{
		for (int column = 0; column < board_size; column++)
		{
			positions[column] = get_cell_index(row, column);
		}

		mark_conflicts_in_area(positions, conflicted);
	}
}

void SudokuBoard::mark_conflicts_in_column(bool conflicted[]) const
{
	int positions[board_size];

	for (int column = 0; column < board_size; column++)
	{
		for (int row = 0; row < board_size; row++)
		{
			positions[row] = get_cell_index(row, column);
		}

		mark_conflicts_in_area(positions, conflicted);
	}
}

void SudokuBoard::mark_conflicts_in_block(bool conflicted[]) const
{
	int positions[board_size];

	for (int block = 0; block < board_size; block++)
	{
		const int start_row = block / block_size * block_size;
		const int start_column = block % block_size * block_size;

		for (int i = 0; i < board_size; i++)
		{
			const int row = start_row + i / block_size;
			const int column = start_column + i % block_size;

			positions[i] = get_cell_index(row, column);
		}

		mark_conflicts_in_area(positions, conflicted);
	}
}

void SudokuBoard::mark_conflicts_in_area(const int positions[], bool conflicted[]) const
{
	int count[max_value + 1] = {};
	int first_position[max_value + 1] = {};

	for (int i = 0; i < board_size; i++)
	{
		const int position = positions[i];
		const int value = cells_[position].value;
		if (value == empty_value)
		{
			continue;
		}

		if (count[value] == 0)
		{
			first_position[value] = position;
		}
		else
		{
			if (count[value] == 1)
			{
				conflicted[first_position[value]] = true;
			}

			conflicted[position] = true;
		}

		count[value]++;
	}
}

bool SudokuBoard::has_value_in_row(int row, int value) const
{
	for (int column = 0; column < board_size; column++)
	{
		if (get_cell_value(row, column) == value)
		{
			return true;
		}
	}

	return false;
}

bool SudokuBoard::has_value_in_column(int column, int value) const
{
	for (int row = 0; row < board_size; row++)
	{
		if (get_cell_value(row, column) == value)
		{
			return true;
		}
	}

	return false;
}

bool SudokuBoard::has_value_in_block(int row, int column, int value) const
{
	const int start_row = row / block_size * block_size;
	const int start_column = column / block_size * block_size;

	for (int i = 0; i < board_size; i++)
	{
		const int current_row = start_row + i / block_size;
		const int current_column = start_column + i % block_size;

		if (get_cell_value(current_row, current_column) == value)
		{
			return true;
		}
	}

	return false;
}

SudokuBoard::CellState SudokuBoard::get_cell_state(int position) const
{
	CellState state;
	state.value = cells_[position].value;
	state.candidates = cells_[position].candidates;

	return state;
}

void SudokuBoard::set_cell_state(int position, const CellState &state)
{
	cells_[position].value = state.value;
	cells_[position].candidates = state.candidates;

	if (cells_[position].value != empty_value)
	{
		cells_[position].candidates.clear();
	}
}

bool SudokuBoard::is_same_state(const CellState &first_state, const CellState &second_state) const
{
	return first_state.value == second_state.value && first_state.candidates == second_state.candidates;
}

bool SudokuBoard::add_cell_to_history(int position, const CellState &old_state)
{
	QVector< CellChange > changes;
	append_cell_change(changes, position, old_state);

	return add_move_to_history(changes);
}

bool SudokuBoard::add_move_to_history(const QVector< CellChange > &changes)
{
	if (changes.isEmpty())
	{
		return false;
	}

	Move move;
	move.changes = changes;

	history_.push_back(move);

	return true;
}

bool SudokuBoard::append_cell_change(QVector< CellChange > &changes, int position, const CellState &old_state) const
{
	const CellState new_state = get_cell_state(position);

	if (is_same_state(old_state, new_state))
	{
		return false;
	}

	CellChange change;
	change.position = position;
	change.old_state = old_state;
	change.new_state = new_state;

	changes.push_back(change);

	return true;
}

QString SudokuBoard::candidates_list_to_text(const QVector< int > &candidates) const
{
	if (candidates.isEmpty())
	{
		return "-";
	}

	QString text;

	for (int candidate : candidates)
	{
		text += QString::number(candidate);
	}

	return text;
}

bool SudokuBoard::load_candidates_from_text(const QStringList &lines, QString &error_message)
{
	if (lines.size() != board_size)
	{
		error_message = "Invalid candidates data";
		return false;
	}

	for (int row = 0; row < board_size; row++)
	{
		QStringList candidates_in_row = lines[row].split(" ", QString::SkipEmptyParts);

		if (candidates_in_row.size() != board_size)
		{
			error_message = "Invalid candidates data";
			return false;
		}

		for (int column = 0; column < board_size; column++)
		{
			QVector< int > candidates;

			if (!text_to_candidates(candidates_in_row[column], candidates))
			{
				error_message = "Invalid candidates data";
				return false;
			}

			const int position = get_cell_index(row, column);
			Cell &cell = cells_[position];

			if (cell.value != empty_value && !candidates.isEmpty())
			{
				error_message = "Cell with value in it can not have candidates";
				return false;
			}

			cell.candidates = candidates;
		}
	}

	return true;
}

bool SudokuBoard::load_history_from_text(const QStringList &lines, QString &error_message)
{
	history_.clear();

	int line_index = 0;

	while (line_index < lines.size())
	{
		Move move;

		if (!read_history_move(lines, line_index, move, error_message))
		{
			return false;
		}

		history_.push_back(move);
	}

	return true;
}

bool SudokuBoard::text_to_candidates(const QString &text, QVector< int > &candidates) const
{
	candidates.clear();

	if (text == "-")
	{
		return true;
	}

	for (QChar symbol : text)
	{
		const int value = symbol.digitValue();

		if (!is_settable_value(value) || candidates.contains(value))
		{
			return false;
		}

		candidates.push_back(value);
	}

	return true;
}

bool SudokuBoard::read_history_move(const QStringList &lines, int &line_index, Move &move, QString &error_message) const
{
	const QStringList move_data = lines[line_index].split(" ", QString::SkipEmptyParts);

	if (move_data.size() != 2 || move_data[0] != "Move")
	{
		error_message = "Invalid history data";
		return false;
	}

	bool valid_move_size = false;
	const int move_size = move_data[1].toInt(&valid_move_size);

	if (!valid_move_size || move_size < 0)
	{
		error_message = "Invalid history data";
		return false;
	}

	line_index++;

	for (int i = 0; i < move_size; i++)
	{
		CellChange change;

		if (!read_history_cell_change(lines, line_index, change, error_message))
		{
			return false;
		}

		move.changes.push_back(change);
	}

	return true;
}

bool SudokuBoard::read_history_cell_change(const QStringList &lines, int &line_index, CellChange &change, QString &error_message) const
{
	if (line_index >= lines.size())
	{
		error_message = "Invalid history data";
		return false;
	}

	const QStringList change_data = lines[line_index].split(" ", QString::SkipEmptyParts);

	if (change_data.size() != 5)
	{
		error_message = "Invalid history data";
		return false;
	}

	bool valid_position = false;
	bool valid_old_value = false;
	bool valid_new_value = false;

	const int cell_index = change_data[0].toInt(&valid_position);
	const int old_value = change_data[1].toInt(&valid_old_value);
	const int new_value = change_data[3].toInt(&valid_new_value);

	if (!valid_position || !valid_old_value || !valid_new_value || cell_index < 0 || cell_index >= cells_count ||
		!is_valid_value(old_value) || !is_valid_value(new_value))
	{
		error_message = "Invalid history data";
		return false;
	}

	QVector< int > old_candidates;
	QVector< int > new_candidates;

	if (!text_to_candidates(change_data[2], old_candidates) || !text_to_candidates(change_data[4], new_candidates))
	{
		error_message = "Invalid history data";
		return false;
	}

	change.position = cell_index;
	change.old_state.value = old_value;
	change.new_state.value = new_value;
	change.old_state.candidates = old_candidates;
	change.new_state.candidates = new_candidates;

	line_index++;

	return true;
}
