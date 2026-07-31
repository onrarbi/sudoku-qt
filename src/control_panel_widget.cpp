#include "control_panel_widget.h"

#include "sudoku_constants.h"

namespace
{
	using namespace SudokuConstants;
	constexpr int button_minimum_size = 40;
	constexpr int button_margin = 6;
	constexpr int button_spacing = 3;
	constexpr int digit_button_font_size = 20;
	constexpr int tool_button_font_size = 12;
	constexpr int message_font_size = 10;
	constexpr int message_minimum_height = 20;
}	 // namespace

ControlPanelWidget::ControlPanelWidget(QWidget *parent) :
	QWidget(parent), pencil_button_(new QPushButton("Pencil", this)), erase_button_(new QPushButton("Erase", this)),
	fill_candidates_button_(new QPushButton("Fill candidates", this)), undo_button_(new QPushButton("Undo", this)),
	strategy_button_(new QPushButton("Hint", this)), message_label_(new QLabel(this))
{
	QVBoxLayout *main_layout = new QVBoxLayout(this);
	QHBoxLayout *digits_layout = new QHBoxLayout();
	QHBoxLayout *tools_layout = new QHBoxLayout();

	main_layout->setContentsMargins(button_margin, button_margin, button_margin, button_margin);
	main_layout->setSpacing(button_spacing);
	digits_layout->setSpacing(button_spacing);
	tools_layout->setSpacing(button_spacing);

	setup_digit_buttons(digits_layout);
	setup_tool_buttons(tools_layout);
	setup_message_label(main_layout);

	main_layout->addLayout(digits_layout);
	main_layout->addLayout(tools_layout);
}

bool ControlPanelWidget::is_pencil_mode() const
{
	return pencil_button_->isChecked();
}

void ControlPanelWidget::set_pencil_mode(bool enabled)
{
	if (pencil_button_->isChecked() != enabled)
	{
		pencil_button_->setChecked(enabled);
	}
}

void ControlPanelWidget::set_message(const QString &message)
{
	if (message.isEmpty())
	{
		message_label_->setText(" ");
		return;
	}

	message_label_->setText(message);
}

void ControlPanelWidget::setup_button(QPushButton *button, const QFont &font)
{
	button->setFont(font);
	button->setFocusPolicy(Qt::NoFocus);
	button->setMinimumSize(button_minimum_size, button_minimum_size);
	button->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
}

void ControlPanelWidget::setup_digit_buttons(QHBoxLayout *digits_layout)
{
	QFont digit_button_font = font();
	digit_button_font.setPointSize(digit_button_font_size);

	for (int value = min_value; value <= max_value; value++)
	{
		QPushButton *button = new QPushButton(QString::number(value), this);

		setup_button(button, digit_button_font);

		digit_buttons_.push_back(button);
		digits_layout->addWidget(button);

		connect(button, &QPushButton::clicked, this, [this, value]() { emit digit_button_pressed(value); });
	}
}

void ControlPanelWidget::setup_tool_buttons(QHBoxLayout *tools_layout)
{
	QFont tool_button_font = font();
	tool_button_font.setPointSize(tool_button_font_size);

	setup_button(pencil_button_, tool_button_font);
	setup_button(erase_button_, tool_button_font);
	setup_button(fill_candidates_button_, tool_button_font);
	setup_button(undo_button_, tool_button_font);
	setup_button(strategy_button_, tool_button_font);

	pencil_button_->setCheckable(true);

	connect(pencil_button_, &QPushButton::toggled, this, &ControlPanelWidget::pencil_button_pressed);
	connect(erase_button_, &QPushButton::clicked, this, &ControlPanelWidget::erase_button_pressed);
	connect(fill_candidates_button_, &QPushButton::clicked, this, &ControlPanelWidget::fill_candidates_button_pressed);
	connect(undo_button_, &QPushButton::clicked, this, &ControlPanelWidget::undo_button_pressed);
	connect(strategy_button_, &QPushButton::clicked, this, &ControlPanelWidget::strategy_button_pressed);

	tools_layout->addWidget(pencil_button_);
	tools_layout->addWidget(erase_button_);
	tools_layout->addWidget(fill_candidates_button_);
	tools_layout->addWidget(undo_button_);
	tools_layout->addWidget(strategy_button_);
}

void ControlPanelWidget::setup_message_label(QVBoxLayout *main_layout)
{
	QFont message_font = font();
	message_font.setPointSize(message_font_size);

	message_label_->setFont(message_font);
	message_label_->setAlignment(Qt::AlignCenter);
	message_label_->setMinimumHeight(message_minimum_height);

	main_layout->addWidget(message_label_);
}
