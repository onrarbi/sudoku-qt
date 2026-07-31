#include "mainwindow.h"

#include "sudoku_constants.h"

namespace
{
	using namespace SudokuConstants;
	constexpr int default_window_width = 500;
	constexpr int default_window_height = 620;
	constexpr int minimum_window_width = 360;
	constexpr int minimum_window_height = 460;
	constexpr int seconds_in_minute = 60;
	constexpr int timer_interval = 1000;
}	 // namespace

MainWindow::MainWindow(QWidget *parent) :
	QMainWindow(parent), board_(new BoardWidget(this)), control_panel_(new ControlPanelWidget(this)), game_finished_(false),
	pencil_mode_(false), timer_(new QTimer(this)), timer_label_(new QLabel(this)), timer_started_(false), seconds_passed_(0)
{
	setWindowTitle("Sudoku");
	setWindowIcon(QIcon(":/icons/sudoku.png"));

	QWidget *central_widget = new QWidget(this);
	setCentralWidget(central_widget);

	board_->setParent(central_widget);
	control_panel_->setParent(central_widget);

	setMinimumSize(minimum_window_width, minimum_window_height);
	resize(default_window_width, default_window_height);

	open_action_ = create_action("&Open sudoku", QKeySequence::Open, style()->standardIcon(QStyle::SP_DialogOpenButton));
	save_action_ = create_action("&Save game", QKeySequence::Save, style()->standardIcon(QStyle::SP_DialogSaveButton));
	load_action_ = create_action("&Load game", QKeySequence("Ctrl+L"), style()->standardIcon(QStyle::SP_DirOpenIcon));

	menuBar()->setNativeMenuBar(false);
	QMenu *file_menu = menuBar()->addMenu("File");
	file_menu->addAction(open_action_);
	file_menu->addAction(save_action_);
	file_menu->addAction(load_action_);

	timer_->setInterval(timer_interval);

	statusBar()->addPermanentWidget(timer_label_);

	create_connections();

	update_timer_label();
	update_board();
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
	QMainWindow::resizeEvent(event);
	if (board_ == nullptr || centralWidget() == nullptr || control_panel_ == nullptr)
	{
		return;
	}

	constexpr int spacing = 0;

	const int panel_height = control_panel_->sizeHint().height();
	const int available_width = centralWidget()->width();
	const int available_height = centralWidget()->height() - panel_height - spacing;

	const int side = qMax(0, qMin(centralWidget()->width(), available_height));
	const int x = (available_width - side) / 2;
	const int board_y = qMax(0, (available_height - side) / 2);
	const int panel_y = board_y + side + spacing;

	board_->setGeometry(x, board_y, side, side);
	control_panel_->setGeometry(x, panel_y, side, panel_height);
}

QAction *MainWindow::create_action(const QString &text, const QKeySequence &shortcut, const QIcon &icon)
{
	QAction *action = new QAction(icon, text, this);
	action->setShortcut(shortcut);

	return action;
}

void MainWindow::create_connections()
{
	connect(open_action_, &QAction::triggered, this, &MainWindow::open_sudoku_file);
	connect(save_action_, &QAction::triggered, this, &MainWindow::save_sudoku_file);
	connect(load_action_, &QAction::triggered, this, &MainWindow::load_sudoku_file);

	connect(board_, &BoardWidget::digit_key_pressed, this, &MainWindow::set_digit);
	connect(board_, &BoardWidget::pencil_key_pressed, this, [this]() { change_pencil_mode(!pencil_mode_); });
	connect(board_, &BoardWidget::erase_key_pressed, this, &MainWindow::erase_cell);
	connect(board_, &BoardWidget::fill_candidates_key_pressed, this, &MainWindow::fill_candidates);
	connect(board_, &BoardWidget::undo_key_pressed, this, &MainWindow::undo_move);
	connect(board_, &BoardWidget::strategy_key_pressed, this, &MainWindow::apply_strategy);
	connect(board_, &BoardWidget::cell_selected, this, [this](int, int) { clear_strategy_result(); });

	connect(control_panel_, &ControlPanelWidget::digit_button_pressed, this, &MainWindow::set_digit);
	connect(control_panel_, &ControlPanelWidget::pencil_button_pressed, this, &MainWindow::change_pencil_mode);
	connect(control_panel_, &ControlPanelWidget::erase_button_pressed, this, &MainWindow::erase_cell);
	connect(control_panel_, &ControlPanelWidget::fill_candidates_button_pressed, this, &MainWindow::fill_candidates);
	connect(control_panel_, &ControlPanelWidget::undo_button_pressed, this, &MainWindow::undo_move);
	connect(control_panel_, &ControlPanelWidget::strategy_button_pressed, this, &MainWindow::apply_strategy);

	connect(timer_, &QTimer::timeout, this, &MainWindow::add_time);
	update_timer_label();
}

void MainWindow::change_cell_value(int row, int column, int value)
{
	bool changed = value == empty_value ? sudoku_board_.clear_user_value(row, column) : sudoku_board_.set_user_value(row, column, value);

	if (changed)
	{
		start_timer();
		update_board();
		check_game_finished();
	}
}

void MainWindow::open_sudoku_file()
{
	QString file_name = QFileDialog::getOpenFileName(this, "Open sudoku", QString(), "Text files (*.txt);;All files (*)");
	if (file_name.isEmpty())
	{
		return;
	}

	QString error_message;

	if (!sudoku_file_manager_.load_board(file_name, sudoku_board_, error_message))
	{
		QMessageBox::warning(this, "Open error", error_message);
		return;
	}

	game_finished_ = false;
	reset_timer();
	clear_strategy_result();
	update_board();
}

void MainWindow::save_sudoku_file()
{
	QString file_name = QFileDialog::getSaveFileName(this, "Save sudoku", QString(), "Text files (*.txt);;All files (*)");
	if (file_name.isEmpty())
	{
		return;
	}

	QString error_message;

	if (!sudoku_file_manager_.save_result(file_name, sudoku_board_, seconds_passed_, error_message))
	{
		QMessageBox::warning(this, "Save error", error_message);
		return;
	}

	QMessageBox::information(this, "Sudoku", "Game saved");
}

void MainWindow::load_sudoku_file()
{
	QString file_name = QFileDialog::getOpenFileName(this, "Load sudoku save", QString(), "Text files (*.txt);;All files (*)");
	if (file_name.isEmpty())
	{
		return;
	}

	QString error_message;
	int loaded_seconds = 0;

	if (!sudoku_file_manager_.load_result(file_name, sudoku_board_, loaded_seconds, error_message))
	{
		QMessageBox::warning(this, "Load error", error_message);
		return;
	}

	game_finished_ = false;
	timer_->stop();
	timer_started_ = false;
	seconds_passed_ = loaded_seconds;
	update_timer_label();
	clear_strategy_result();
	update_board();
	board_->setFocus();
}

void MainWindow::set_digit(int value)
{
	if (game_finished_)
	{
		board_->setFocus();
		return;
	}

	clear_strategy_result();

	if (pencil_mode_)
	{
		const bool changed = sudoku_board_.set_candidate(board_->get_selected_row(), board_->get_selected_column(), value);

		if (changed)
		{
			start_timer();
			update_board();
		}

		board_->setFocus();
		return;
	}

	change_cell_value(board_->get_selected_row(), board_->get_selected_column(), value);
	board_->setFocus();
}

void MainWindow::change_pencil_mode(bool enabled)
{
	pencil_mode_ = enabled;
	control_panel_->set_pencil_mode(enabled);
	board_->setFocus();
}

void MainWindow::erase_cell()
{
	if (game_finished_)
	{
		board_->setFocus();
		return;
	}

	clear_strategy_result();

	bool changed = false;

	if (pencil_mode_)
	{
		changed = sudoku_board_.clear_candidates(board_->get_selected_row(), board_->get_selected_column());
	}
	else
	{
		changed = sudoku_board_.clear_user_value(board_->get_selected_row(), board_->get_selected_column());
	}

	if (changed)
	{
		start_timer();
		update_board();
	}

	board_->setFocus();
}

void MainWindow::fill_candidates()
{
	if (game_finished_)
	{
		board_->setFocus();
		return;
	}

	clear_strategy_result();

	if (sudoku_board_.fill_candidates())
	{
		start_timer();
		update_board();
	}

	board_->setFocus();
}

void MainWindow::check_game_finished()
{
	if (game_finished_ || !sudoku_board_.is_filled() || sudoku_board_.has_conflicts())
	{
		return;
	}

	game_finished_ = true;
	stop_timer();

	QMessageBox::information(this, "Sudoku", "Sudoku solved!\nTime: " + get_time());
}

void MainWindow::start_timer()
{
	if (timer_started_ || game_finished_)
	{
		return;
	}

	timer_started_ = true;
	timer_->start();
}

void MainWindow::stop_timer()
{
	timer_started_ = false;
	timer_->stop();
}

void MainWindow::add_time()
{
	seconds_passed_++;
	update_timer_label();
}

void MainWindow::reset_timer()
{
	timer_started_ = false;
	timer_->stop();
	seconds_passed_ = 0;
	update_timer_label();
}

void MainWindow::update_timer_label()
{
	timer_label_->setText("Time: " + get_time());
}

QString MainWindow::get_time() const
{
	const int minutes = seconds_passed_ / seconds_in_minute;
	const int seconds = seconds_passed_ % seconds_in_minute;
	return QString("%1:%2").arg(minutes, 2, 10, QChar('0')).arg(seconds, 2, 10, QChar('0'));
}

void MainWindow::undo_move()
{
	clear_strategy_result();

	if (sudoku_board_.undo())
	{
		game_finished_ = false;
		start_timer();
		update_board();
	}

	board_->setFocus();
}

void MainWindow::apply_strategy()
{
	if (game_finished_)
	{
		board_->setFocus();
		return;
	}

	clear_strategy_result();

	if (sudoku_board_.has_conflicts())
	{
		update_board();
		control_panel_->set_message("Could not apply strategy because of conflicts");
		board_->setFocus();
		return;
	}

	SudokuSolver::StrategyResult result = sudoku_solver_.apply_strategy(sudoku_board_);

	if (!result.changed)
	{
		control_panel_->set_message(result.message);
		board_->setFocus();
		return;
	}

	start_timer();
	update_board();
	board_->highlight_strategy_positions(result.positions);
	control_panel_->set_message(result.message);

	check_game_finished();

	board_->setFocus();
}

void MainWindow::update_board()
{
	board_->fill_from_sudoku_board(sudoku_board_);
	board_->highlight_conflicts(sudoku_board_);
}

void MainWindow::clear_strategy_result()
{
	control_panel_->set_message("");
	board_->clear_strategy_highlights();
}
