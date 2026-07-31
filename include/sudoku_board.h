#ifndef SUDOKU_BOARD_H
#define SUDOKU_BOARD_H

#include <QString>
#include <QStringList>
#include <QVector>

class SudokuBoard
{
  public:
	SudokuBoard();

	struct Position
	{
		int row;
		int column;
	};

	QVector< Position > get_conflicted_positions() const;

	bool set_fixed_value(int row, int column, int value);
	bool set_user_value(int row, int column, int value);
	bool clear_user_value(int row, int column);

	QVector< int > get_candidates(int row, int column) const;
	int get_cell_value(int row, int column) const;
	bool is_fixed_cell(int row, int column) const;
	bool is_filled() const;
	bool has_conflicts() const;

	bool set_candidate(int row, int column, int value);
	bool clear_candidates(int row, int column);
	bool remove_candidates_from_cells(const QVector< Position > &positions, const QVector< int > &candidates);
	bool fill_candidates();
	bool can_set_value(int row, int column, int value) const;

	bool has_history() const;
	void clear_history();
	bool undo();

	QStringList history_to_text() const;
	QStringList candidates_to_text() const;
	QStringList fixed_to_text() const;
	QStringList values_to_text() const;

	bool load_from_text(
		const QStringList &values_lines,
		const QStringList &fixed_lines,
		const QStringList &candidates_lines,
		const QStringList &history_lines,
		QString &error_message);

	void clear_board();

  private:
	struct Cell
	{
		int value;
		bool fixed;
		QVector< int > candidates;
	};

	struct CellState
	{
		int value;
		QVector< int > candidates;
	};

	struct CellChange
	{
		int position;
		CellState old_state;
		CellState new_state;
	};

	struct Move
	{
		QVector< CellChange > changes;
	};

	QVector< Cell > cells_;
	QVector< Move > history_;

	int get_cell_index(int row, int column) const;
	Position get_cell_position(int index) const;
	bool is_valid_position(int row, int column) const;
	bool is_settable_value(int value) const;
	bool is_valid_value(int value) const;

	void mark_conflicts_in_row(bool conflicted[]) const;
	void mark_conflicts_in_column(bool conflicted[]) const;
	void mark_conflicts_in_block(bool conflicted[]) const;
	void mark_conflicts_in_area(const int positions[], bool conflicted[]) const;

	bool has_value_in_row(int row, int value) const;
	bool has_value_in_column(int column, int value) const;
	bool has_value_in_block(int row, int column, int value) const;

	CellState get_cell_state(int position) const;
	void set_cell_state(int position, const CellState &state);
	bool is_same_state(const CellState &first_state, const CellState &second_state) const;
	bool add_cell_to_history(int position, const CellState &old_state);
	bool add_move_to_history(const QVector< CellChange > &changes);
	bool append_cell_change(QVector< CellChange > &changes, int position, const CellState &old_state) const;

	QString candidates_list_to_text(const QVector< int > &candidates) const;

	bool load_candidates_from_text(const QStringList &lines, QString &error_message);
	bool load_history_from_text(const QStringList &lines, QString &error_message);
	bool text_to_candidates(const QString &text, QVector< int > &candidates) const;

	bool read_history_move(const QStringList &lines, int &line_index, Move &move, QString &error_message) const;
	bool read_history_cell_change(const QStringList &lines, int &line_index, CellChange &change, QString &error_message) const;
};

#endif	  // SUDOKU_BOARD_H
