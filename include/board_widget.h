#ifndef BOARD_WIDGET_H
#define BOARD_WIDGET_H

#include "cell_widget.h"
#include "sudoku_board.h"

#include <QGridLayout>
#include <QKeyEvent>
#include <QVector>
#include <QWidget>

class BoardWidget : public QWidget
{
	Q_OBJECT

  public:
	explicit BoardWidget(QWidget *parent = nullptr);
	void clear_board();

	void select_cell(int row, int column);

	int get_selected_row() const;
	int get_selected_column() const;

	void fill_from_sudoku_board(const SudokuBoard &sudoku_board);
	void highlight_conflicts(const SudokuBoard &sudoku_board);

	void highlight_strategy_positions(const QVector< SudokuBoard::Position > &positions);
	void clear_strategy_highlights();

  protected:
	void keyPressEvent(QKeyEvent *event) override;

  private:
	CellWidget *get_cell(int row, int column) const;
	bool is_valid_position(int row, int column) const;

	QVector< CellWidget * > cells_;

	void disable_highlights();
	void update_highlights();
	void disable_conflicts();

	bool is_in_selected_area(int row, int column) const;

	int selected_row_;
	int selected_column_;

  signals:
	void cell_selected(int row, int column);

	void digit_key_pressed(int value);
	void pencil_key_pressed();
	void erase_key_pressed();
	void fill_candidates_key_pressed();
	void undo_key_pressed();
	void strategy_key_pressed();
};

#endif	  // BOARD_WIDGET_H
