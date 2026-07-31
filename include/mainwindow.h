#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "board_widget.h"
#include "control_panel_widget.h"
#include "sudoku_board.h"
#include "sudoku_file_manager.h"
#include "sudoku_solver.h"

#include <QAction>
#include <QFileDialog>
#include <QIcon>
#include <QLabel>
#include <QMainWindow>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QResizeEvent>
#include <QStatusBar>
#include <QStyle>
#include <QTimer>
#include <QVBoxLayout>

class MainWindow : public QMainWindow
{
	Q_OBJECT

  public:
	explicit MainWindow(QWidget *parent = nullptr);
	~MainWindow() = default;

  protected:
	void resizeEvent(QResizeEvent *event) override;

  private:
	BoardWidget *board_;
	ControlPanelWidget *control_panel_;

	SudokuBoard sudoku_board_;
	SudokuFileManager sudoku_file_manager_;
	SudokuSolver sudoku_solver_;

	QAction *open_action_;
	QAction *save_action_;
	QAction *load_action_;

	QAction *create_action(const QString &text, const QKeySequence &shortcut, const QIcon &icon);
	void create_connections();

	void change_cell_value(int row, int column, int value);

	void open_sudoku_file();
	void save_sudoku_file();
	void load_sudoku_file();

	void set_digit(int value);
	void change_pencil_mode(bool enabled);
	void erase_cell();
	void fill_candidates();

	void check_game_finished();

	bool game_finished_;

	bool pencil_mode_;

	void start_timer();
	void stop_timer();
	void add_time();
	void reset_timer();
	void update_timer_label();
	QString get_time() const;

	void undo_move();

	QTimer *timer_;
	QLabel *timer_label_;

	bool timer_started_;
	int seconds_passed_;

	void apply_strategy();

	void update_board();
	void clear_strategy_result();
};

#endif	  // MAINWINDOW_H
