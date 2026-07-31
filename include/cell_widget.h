#ifndef CELL_WIDGET_H
#define CELL_WIDGET_H

#include <QColor>
#include <QFont>
#include <QMouseEvent>
#include <QPainter>
#include <QPen>
#include <QSizePolicy>
#include <QString>
#include <QVector>
#include <QWidget>

class CellWidget : public QWidget
{
	Q_OBJECT

  public:
	explicit CellWidget(int row, int column, QWidget *parent = nullptr);
	int get_row() const;
	int get_column() const;
	int get_value() const;
	bool is_fixed() const;

	void set_value(int value, bool fixed);
	void clear_cell();

	void highlight_selected(bool enabled);
	void highlight_same_value(bool enabled);
	void highlight_area(bool enabled);
	void highlight_conflict(bool enabled);
	void highlight_strategy(bool enabled);
	void disable_highlights();

	void set_candidates(const QVector< int > &candidates);

  protected:
	void mousePressEvent(QMouseEvent *event) override;
	void paintEvent(QPaintEvent *event) override;

  private:
	bool is_valid_value(int value) const;
	bool has_candidate(int value) const;

	int row_;
	int column_;
	int value_;
	bool fixed_;
	QVector< int > candidates_;

	void set_highlight(bool &highlighted, bool enabled);

	bool selected_highlighted_;
	bool same_value_highlighted_;
	bool area_highlighted_;
	bool conflict_highlighted_;
	bool strategy_highlighted_;

	QColor get_background_color() const;
	QColor get_number_color() const;

	void draw_grid(QPainter &painter);
	void draw_candidates(QPainter &painter);
	void draw_value(QPainter &painter);

  signals:
	void clicked(int row, int column);
};

#endif	  // CELL_WIDGET_H
