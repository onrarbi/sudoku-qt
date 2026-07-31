#include "sudoku_solver.h"

#include "sudoku_constants.h"

namespace
{
	using namespace SudokuConstants;
	constexpr int pair_group_size = 2;
	constexpr int triple_group_size = 3;
}	 // namespace

SudokuSolver::StrategyResult SudokuSolver::apply_strategy(SudokuBoard &sudoku_board) const
{
	StrategyResult result = apply_hidden_singles(sudoku_board);

	if (result.changed)
	{
		return result;
	}

	result = apply_naked_group(sudoku_board, pair_group_size, "Naked pair");

	if (result.changed)
	{
		return result;
	}

	result = apply_hidden_group(sudoku_board, pair_group_size, "Hidden pair");

	if (result.changed)
	{
		return result;
	}

	result = apply_pointing_pairs(sudoku_board);

	if (result.changed)
	{
		return result;
	}

	result = apply_box_line_reduction(sudoku_board);

	if (result.changed)
	{
		return result;
	}

	result = apply_naked_group(sudoku_board, triple_group_size, "Naked triple");

	if (result.changed)
	{
		return result;
	}

	result = apply_hidden_group(sudoku_board, triple_group_size, "Hidden triple");

	if (result.changed)
	{
		return result;
	}

	result.changed = false;
	result.message = "No strategies were found";

	return result;
}

SudokuSolver::StrategyResult SudokuSolver::apply_hidden_singles(SudokuBoard &sudoku_board) const
{
	StrategyResult result;
	result.changed = false;

	const QVector< Area > areas = get_all_areas();

	for (const Area &area : areas)
	{
		if (try_hidden_singles(sudoku_board, area, result))
		{
			return result;
		}
	}

	result.message = "Hidden singles were not found";
	return result;
}

SudokuSolver::StrategyResult SudokuSolver::apply_naked_group(SudokuBoard &sudoku_board, int group_size, const QString &strategy_name) const
{
	StrategyResult result;
	result.changed = false;

	const QVector< Area > areas = get_all_areas();

	for (const Area &area : areas)
	{
		if (try_naked_group(sudoku_board, area, group_size, strategy_name, result))
		{
			return result;
		}
	}

	result.message = strategy_name + " was not found";
	return result;
}

SudokuSolver::StrategyResult SudokuSolver::apply_hidden_group(SudokuBoard &sudoku_board, int group_size, const QString &strategy_name) const
{
	StrategyResult result;
	result.changed = false;

	const QVector< Area > areas = get_all_areas();

	for (const Area &area : areas)
	{
		if (try_hidden_group(sudoku_board, area, group_size, strategy_name, result))
		{
			return result;
		}
	}

	result.message = strategy_name + " was not found";

	return result;
}

SudokuSolver::StrategyResult SudokuSolver::apply_pointing_pairs(SudokuBoard &sudoku_board) const
{
	StrategyResult result;

	const QVector< Area > block_areas = get_block_areas();
	const QVector< Area > row_areas = get_row_areas();
	const QVector< Area > column_areas = get_column_areas();

	for (const Area &block_area : block_areas)
	{
		for (const Area &line_area : row_areas)
		{
			for (int candidate = min_value; candidate <= max_value; candidate++)
			{
				if (try_remove_candidate_from_area(sudoku_board, block_area, line_area, candidate, "Pointing pairs", result))
				{
					return result;
				}
			}
		}

		for (const Area &line_area : column_areas)
		{
			for (int candidate = min_value; candidate <= max_value; candidate++)
			{
				if (try_remove_candidate_from_area(sudoku_board, block_area, line_area, candidate, "Pointing pairs", result))
				{
					return result;
				}
			}
		}
	}

	result.message = "Pointing pairs were not found";
	return result;
}

SudokuSolver::StrategyResult SudokuSolver::apply_box_line_reduction(SudokuBoard &sudoku_board) const
{
	StrategyResult result;

	const QVector< Area > row_areas = get_row_areas();
	const QVector< Area > column_areas = get_column_areas();
	const QVector< Area > block_areas = get_block_areas();

	for (const Area &line_area : row_areas)
	{
		for (const Area &block_area : block_areas)
		{
			for (int candidate = min_value; candidate <= max_value; candidate++)
			{
				if (try_remove_candidate_from_area(sudoku_board, line_area, block_area, candidate, "Box/Line reduction", result))
				{
					return result;
				}
			}
		}
	}

	for (const Area &line_area : column_areas)
	{
		for (const Area &block_area : block_areas)
		{
			for (int candidate = min_value; candidate <= max_value; candidate++)
			{
				if (try_remove_candidate_from_area(sudoku_board, line_area, block_area, candidate, "Box/Line reduction", result))
				{
					return result;
				}
			}
		}
	}

	result.message = "Box/Line reduction was not found";
	return result;
}

bool SudokuSolver::try_hidden_singles(SudokuBoard &sudoku_board, const Area &area, StrategyResult &result) const
{
	for (int value = min_value; value <= max_value; value++)
	{
		int count = 0;
		SudokuBoard::Position changed_position;

		for (const SudokuBoard::Position &position : area)
		{
			if (sudoku_board.get_cell_value(position.row, position.column) != empty_value)
			{
				continue;
			}

			const QVector< int > candidates = sudoku_board.get_candidates(position.row, position.column);

			if (candidates.contains(value) && sudoku_board.can_set_value(position.row, position.column, value))
			{
				changed_position = position;
				count++;
			}
		}

		if (count == 1)
		{
			if (!sudoku_board.set_user_value(changed_position.row, changed_position.column, value))
			{
				return false;
			}

			result.changed = true;
			result.strategy_name = "Hidden singles";
			result.positions.push_back(changed_position);
			result.message =
				"Hidden single: " + QString::number(value) + " at row " + QString::number(changed_position.row + 1) +
				", column " + QString::number(changed_position.column + 1);
			return true;
		}
	}

	return false;
}

bool SudokuSolver::try_naked_group(SudokuBoard &sudoku_board, const Area &area, int group_size, const QString &strategy_name, StrategyResult &result) const
{
	QVector< Area > groups;
	Area current_group;

	collect_positions(area, 0, group_size, current_group, groups);

	for (const Area &group_positions : groups)
	{
		const QVector< int > group_candidates = get_candidates_union(sudoku_board, group_positions);

		if (group_candidates.size() != group_size)
		{
			continue;
		}

		const Area positions_to_change = get_positions_for_candidate_removing(sudoku_board, area, group_positions, group_candidates);

		if (positions_to_change.isEmpty() || !sudoku_board.remove_candidates_from_cells(positions_to_change, group_candidates))
		{
			continue;
		}

		result.changed = true;
		result.strategy_name = strategy_name;
		result.message = strategy_name + ": removed " + candidates_to_text(group_candidates);

		for (const SudokuBoard::Position &position : group_positions)
		{
			result.positions.push_back(position);
		}

		for (const SudokuBoard::Position &position : positions_to_change)
		{
			result.positions.push_back(position);
		}

		return true;
	}

	return false;
}

bool SudokuSolver::try_hidden_group(SudokuBoard &sudoku_board, const Area &area, int group_size, const QString &strategy_name, StrategyResult &result) const
{
	QVector< QVector< int > > candidate_groups;
	QVector< int > current_group;

	collect_candidates(min_value, group_size, current_group, candidate_groups);

	for (const QVector< int > &candidate_group : candidate_groups)
	{
		const Area group_positions = get_positions_with_candidates(sudoku_board, area, candidate_group);

		if (group_positions.size() != group_size)
		{
			continue;
		}

		bool every_candidate_is_used = true;

		for (int candidate : candidate_group)
		{
			if (get_positions_with_candidate(sudoku_board, area, candidate).isEmpty())
			{
				every_candidate_is_used = false;
				break;
			}
		}

		if (!every_candidate_is_used)
		{
			continue;
		}

		const QVector< int > extra_candidates = get_extra_candidates(sudoku_board, group_positions, candidate_group);

		if (extra_candidates.isEmpty() || !sudoku_board.remove_candidates_from_cells(group_positions, extra_candidates))
		{
			continue;
		}

		result.changed = true;
		result.strategy_name = strategy_name;
		result.message = strategy_name + ": removed all except " + candidates_to_text(candidate_group);

		for (const SudokuBoard::Position &position : group_positions)
		{
			result.positions.push_back(position);
		}

		return true;
	}

	return false;
}

bool SudokuSolver::try_remove_candidate_from_area(
	SudokuBoard &sudoku_board,
	const Area &source_area,
	const Area &target_area,
	int candidate,
	const QString &strategy_name,
	StrategyResult &result) const
{
	const Area candidate_positions = get_positions_with_candidate(sudoku_board, source_area, candidate);

	if (candidate_positions.size() < pair_group_size)
	{
		return false;
	}

	for (const SudokuBoard::Position &position : candidate_positions)
	{
		if (!contains_position(target_area, position))
		{
			return false;
		}
	}

	Area positions_to_change;

	for (const SudokuBoard::Position &position : target_area)
	{
		if (contains_position(source_area, position) || sudoku_board.get_cell_value(position.row, position.column) != empty_value)
		{
			continue;
		}

		if (sudoku_board.get_candidates(position.row, position.column).contains(candidate))
		{
			positions_to_change.push_back(position);
		}
	}

	if (positions_to_change.isEmpty() || !sudoku_board.remove_candidates_from_cells(positions_to_change, QVector< int >{ candidate }))
	{
		return false;
	}

	result.changed = true;
	result.strategy_name = strategy_name;
	result.message = strategy_name + ": removed " + QString::number(candidate);

	for (const SudokuBoard::Position &position : candidate_positions)
	{
		result.positions.push_back(position);
	}

	for (const SudokuBoard::Position &position : positions_to_change)
	{
		result.positions.push_back(position);
	}

	return true;
}

void SudokuSolver::collect_positions(const Area &area, int start_index, int group_size, QVector< SudokuBoard::Position > &current_group, QVector< Area > &groups) const
{
	if (current_group.size() == group_size)
	{
		groups.push_back(current_group);
		return;
	}

	for (int i = start_index; i < area.size(); i++)
	{
		current_group.push_back(area[i]);
		collect_positions(area, i + 1, group_size, current_group, groups);
		current_group.removeLast();
	}
}

void SudokuSolver::collect_candidates(int start_value, int group_size, QVector< int > &current_group, QVector< QVector< int > > &groups) const
{
	if (current_group.size() == group_size)
	{
		groups.push_back(current_group);
		return;
	}

	for (int value = start_value; value <= max_value; value++)
	{
		current_group.push_back(value);
		collect_candidates(value + 1, group_size, current_group, groups);
		current_group.removeLast();
	}
}

QVector< int > SudokuSolver::get_candidates_union(const SudokuBoard &sudoku_board, const Area &positions) const
{
	QVector< int > candidates_union;

	for (const SudokuBoard::Position &position : positions)
	{
		if (sudoku_board.get_cell_value(position.row, position.column) != empty_value)
		{
			return QVector< int >();
		}

		const QVector< int > candidates = sudoku_board.get_candidates(position.row, position.column);

		if (candidates.isEmpty())
		{
			return QVector< int >();
		}

		for (int candidate : candidates)
		{
			if (!candidates_union.contains(candidate))
			{
				candidates_union.push_back(candidate);
			}
		}
	}

	return candidates_union;
}

SudokuSolver::Area SudokuSolver::get_positions_with_candidate(const SudokuBoard &sudoku_board, const Area &area, int candidate) const
{
	Area positions;

	for (const SudokuBoard::Position &position : area)
	{
		if (sudoku_board.get_cell_value(position.row, position.column) != empty_value)
		{
			continue;
		}

		const QVector< int > candidates = sudoku_board.get_candidates(position.row, position.column);

		if (candidates.contains(candidate))
		{
			positions.push_back(position);
		}
	}

	return positions;
}

SudokuSolver::Area
	SudokuSolver::get_positions_with_candidates(const SudokuBoard &sudoku_board, const Area &area, const QVector< int > &candidates) const
{
	Area positions;

	for (int candidate : candidates)
	{
		const Area candidate_positions = get_positions_with_candidate(sudoku_board, area, candidate);

		for (const SudokuBoard::Position &position : candidate_positions)
		{
			if (!contains_position(positions, position))
			{
				positions.push_back(position);
			}
		}
	}

	return positions;
}

SudokuSolver::Area SudokuSolver::get_positions_for_candidate_removing(
	const SudokuBoard &sudoku_board,
	const Area &area,
	const Area &group_positions,
	const QVector< int > &group_candidates) const
{
	Area positions_to_change;

	for (const SudokuBoard::Position &position : area)
	{
		if (contains_position(group_positions, position) || sudoku_board.get_cell_value(position.row, position.column) != empty_value)
		{
			continue;
		}

		const QVector< int > candidates = sudoku_board.get_candidates(position.row, position.column);

		for (int candidate : group_candidates)
		{
			if (candidates.contains(candidate))
			{
				positions_to_change.push_back(position);
				break;
			}
		}
	}

	return positions_to_change;
}

QVector< int > SudokuSolver::get_extra_candidates(const SudokuBoard &sudoku_board, const Area &positions, const QVector< int > &required_candidates) const
{
	QVector< int > extra_candidates;

	for (const SudokuBoard::Position &position : positions)
	{
		const QVector< int > candidates = sudoku_board.get_candidates(position.row, position.column);

		for (int candidate : candidates)
		{
			if (required_candidates.contains(candidate))
			{
				continue;
			}

			if (!extra_candidates.contains(candidate))
			{
				extra_candidates.push_back(candidate);
			}
		}
	}

	return extra_candidates;
}

bool SudokuSolver::contains_position(const Area &positions, const SudokuBoard::Position &position) const
{
	for (const SudokuBoard::Position &current_position : positions)
	{
		if (current_position.row == position.row && current_position.column == position.column)
		{
			return true;
		}
	}

	return false;
}

QVector< SudokuSolver::Area > SudokuSolver::get_row_areas() const
{
	QVector< Area > areas;

	for (int row = 0; row < board_size; row++)
	{
		Area area;

		for (int column = 0; column < board_size; column++)
		{
			area.push_back(make_position(row, column));
		}

		areas.push_back(area);
	}

	return areas;
}

QVector< SudokuSolver::Area > SudokuSolver::get_column_areas() const
{
	QVector< Area > areas;

	for (int column = 0; column < board_size; column++)
	{
		Area area;

		for (int row = 0; row < board_size; row++)
		{
			area.push_back(make_position(row, column));
		}

		areas.push_back(area);
	}

	return areas;
}

QVector< SudokuSolver::Area > SudokuSolver::get_block_areas() const
{
	QVector< Area > areas;

	for (int block = 0; block < board_size; block++)
	{
		Area area;

		const int start_row = block / block_size * block_size;
		const int start_column = block % block_size * block_size;

		for (int i = 0; i < board_size; i++)
		{
			const int row = start_row + i / block_size;
			const int column = start_column + i % block_size;
			area.push_back(make_position(row, column));
		}

		areas.push_back(area);
	}

	return areas;
}

QVector< SudokuSolver::Area > SudokuSolver::get_all_areas() const
{
	QVector< Area > areas = get_row_areas();

	const QVector< Area > column_areas = get_column_areas();
	const QVector< Area > block_areas = get_block_areas();

	for (const Area &area : column_areas)
	{
		areas.push_back(area);
	}

	for (const Area &area : block_areas)
	{
		areas.push_back(area);
	}

	return areas;
}

SudokuBoard::Position SudokuSolver::make_position(int row, int column) const
{
	SudokuBoard::Position position;
	position.row = row;
	position.column = column;

	return position;
}

QString SudokuSolver::candidates_to_text(const QVector< int > &candidates) const
{
	QString text;

	for (int i = 0; i < candidates.size(); i++)
	{
		if (i != 0)
		{
			text += ", ";
		}
		text += QString::number(candidates[i]);
	}

	return text;
}
