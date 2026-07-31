#ifndef CONTROL_PANEL_WIDGET_H
#define CONTROL_PANEL_WIDGET_H
#include <QFont>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSizePolicy>
#include <QString>
#include <QVBoxLayout>
#include <QVector>
#include <QWidget>

class ControlPanelWidget : public QWidget
{
	Q_OBJECT

  public:
	explicit ControlPanelWidget(QWidget *parent = nullptr);

	bool is_pencil_mode() const;
	void set_pencil_mode(bool enabled);
	void set_message(const QString &message);

  private:
	void setup_button(QPushButton *button, const QFont &font);
	void setup_digit_buttons(QHBoxLayout *digits_layout);
	void setup_tool_buttons(QHBoxLayout *tools_layout);
	void setup_message_label(QVBoxLayout *main_layout);

	QVector< QPushButton * > digit_buttons_;
	QPushButton *pencil_button_;
	QPushButton *erase_button_;
	QPushButton *fill_candidates_button_;
	QPushButton *undo_button_;
	QPushButton *strategy_button_;

	QLabel *message_label_;

  signals:
	void digit_button_pressed(int value);
	void pencil_button_pressed(bool enabled);
	void erase_button_pressed();
	void fill_candidates_button_pressed();
	void undo_button_pressed();
	void strategy_button_pressed();
};

#endif	  // CONTROL_PANEL_WIDGET_H
