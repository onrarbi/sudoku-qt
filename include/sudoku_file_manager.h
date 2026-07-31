#ifndef SUDOKU_FILE_MANAGER_H
#define SUDOKU_FILE_MANAGER_H

#include "sudoku_board.h"

#include <QFile>
#include <QString>
#include <QStringList>
#include <QTextStream>

class SudokuFileManager
{
  public:
	bool load_board(const QString &file_name, SudokuBoard &sudoku_board, QString &error_message) const;
	bool save_result(const QString &file_name, const SudokuBoard &sudoku_board, int seconds_passed, QString &error_message) const;
	bool load_result(const QString &file_name, SudokuBoard &sudoku_board, int &seconds_passed, QString &error_message) const;

  private:
	bool read_board_section(const QStringList &lines, int &index, const QString &section_name, QStringList &section_lines, QString &error_message) const;
	bool read_board_data(const QStringList &lines, int &index, QStringList &values_lines, QStringList &fixed_lines, QStringList &candidates_lines, QString &error_message) const;
	bool read_file_lines(const QString &file_name, QStringList &lines, QString &error_message) const;
	bool read_time_section(const QStringList &lines, int &index, int &seconds_passed, QString &error_message) const;
	bool read_history_section(const QStringList &lines, int &index, QStringList &history_lines, QString &error_message) const;
};

#endif	  // SUDOKU_FILE_MANAGER_H
