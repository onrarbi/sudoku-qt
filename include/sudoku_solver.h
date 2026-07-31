#ifndef SUDOKU_SOLVER_H
#define SUDOKU_SOLVER_H

#include "sudoku_board.h"

#include <QString>

class SudokuSolver
{
  public:
	struct StrategyResult
	{
		bool changed = false;
		QString strategy_name;
		QString message;
		QVector< SudokuBoard::Position > positions;
	};

	StrategyResult apply_strategy(SudokuBoard &sudoku_board) const;

  private:
	using Area = QVector< SudokuBoard::Position >;

	StrategyResult apply_hidden_singles(SudokuBoard &sudoku_board) const;
	StrategyResult apply_naked_group(SudokuBoard &sudoku_board, int group_size, const QString &strategy_name) const;
	StrategyResult apply_hidden_group(SudokuBoard &sudoku_board, int group_size, const QString &strategy_name) const;
	StrategyResult apply_pointing_pairs(SudokuBoard &sudoku_board) const;
	StrategyResult apply_box_line_reduction(SudokuBoard &sudoku_board) const;

	bool try_hidden_singles(SudokuBoard &sudoku_board, const Area &area, StrategyResult &result) const;
	bool try_naked_group(SudokuBoard &sudoku_board, const Area &area, int group_size, const QString &strategy_name, StrategyResult &result) const;
	bool try_hidden_group(SudokuBoard &sudoku_board, const Area &area, int group_size, const QString &strategy_name, StrategyResult &result) const;
	bool try_remove_candidate_from_area(
		SudokuBoard &sudoku_board,
		const Area &source_area,
		const Area &target_area,
		int candidate,
		const QString &strategy_name,
		StrategyResult &result) const;

	void collect_positions(const Area &area, int start_index, int group_size, QVector< SudokuBoard::Position > &current_group, QVector< Area > &groups) const;
	void collect_candidates(int start_value, int group_size, QVector< int > &current_group, QVector< QVector< int > > &groups) const;

	QVector< int > get_candidates_union(const SudokuBoard &sudoku_board, const Area &positions) const;
	Area get_positions_with_candidate(const SudokuBoard &sudoku_board, const Area &area, int candidate) const;
	Area get_positions_with_candidates(const SudokuBoard &sudoku_board, const Area &area, const QVector< int > &candidates) const;
	Area get_positions_for_candidate_removing(const SudokuBoard &sudoku_board, const Area &area, const Area &group_positions, const QVector< int > &group_candidates) const;
	QVector< int > get_extra_candidates(const SudokuBoard &sudoku_board, const Area &positions, const QVector< int > &required_candidates) const;

	bool contains_position(const Area &positions, const SudokuBoard::Position &position) const;

	QVector< Area > get_row_areas() const;
	QVector< Area > get_column_areas() const;
	QVector< Area > get_block_areas() const;
	QVector< Area > get_all_areas() const;

	SudokuBoard::Position make_position(int row, int column) const;
	QString candidates_to_text(const QVector< int > &candidates) const;
};

#endif	  // SUDOKU_SOLVER_H
