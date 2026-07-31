#include "sudoku_file_manager.h"

#include "sudoku_constants.h"

namespace
{
	using namespace SudokuConstants;

	void skip_empty_lines(const QStringList &lines, int &index)
	{
		while (index < lines.size() && lines[index].isEmpty())
		{
			index++;
		}
	}

}	 // namespace

bool SudokuFileManager::load_board(const QString &file_name, SudokuBoard &sudoku_board, QString &error_message) const
{
	QFile sudoku_file(file_name);
	if (!sudoku_file.open(QIODevice::ReadOnly))
	{
		error_message = "Couldn't open the sudoku file";
		return false;
	}

	QTextStream input(&sudoku_file);
	SudokuBoard loaded_board;

	int row = 0;
	while (!input.atEnd())
	{
		QString line = input.readLine();

		if (row >= board_size || line.size() != board_size)
		{
			error_message = "Invalid board size";
			return false;
		}

		for (int column = 0; column < board_size; column++)
		{
			QChar symbol = line[column];
			const int value = symbol.digitValue();

			if (value == empty_value)
			{
				continue;
			}

			if (value < min_value || value > max_value)
			{
				error_message = "Sudoku file contains invalid values";
				return false;
			}

			if (!loaded_board.can_set_value(row, column, value))
			{
				error_message = "File has duplicated values in row, column or block";
				return false;
			}

			if (!loaded_board.set_fixed_value(row, column, value))
			{
				error_message = "Couldn't set fixed value from file";
				return false;
			}
		}

		row++;
	}

	if (row != board_size)
	{
		error_message = "Invalid board size";
		return false;
	}

	sudoku_board = loaded_board;
	error_message.clear();

	return true;
}

bool SudokuFileManager::save_result(const QString &file_name, const SudokuBoard &sudoku_board, int seconds_passed, QString &error_message) const
{
	QFile sudoku_file(file_name);
	if (!sudoku_file.open(QIODevice::WriteOnly))
	{
		error_message = "Couldn't save the sudoku file";
		return false;
	}

	QTextStream output(&sudoku_file);

	output << "time\n";
	output << seconds_passed << "\n\n";
	output << "values\n";
	for (const QString &line : sudoku_board.values_to_text())
	{
		output << line << "\n";
	}
	output << "\nfixed\n";
	for (const QString &line : sudoku_board.fixed_to_text())
	{
		output << line << "\n";
	}
	output << "\ncandidates\n";
	for (const QString &line : sudoku_board.candidates_to_text())
	{
		output << line << "\n";
	}
	output << "\nhistory\n";
	for (const QString &line : sudoku_board.history_to_text())
	{
		output << line << "\n";
	}
	output << "end\n";

	error_message.clear();
	return true;
}

bool SudokuFileManager::load_result(const QString &file_name, SudokuBoard &sudoku_board, int &seconds_passed, QString &error_message) const
{
	QStringList lines;

	if (!read_file_lines(file_name, lines, error_message))
	{
		return false;
	}

	int index = 0;

	int loaded_seconds = 0;
	if (!read_time_section(lines, index, loaded_seconds, error_message))
	{
		return false;
	}

	QStringList values_lines;
	QStringList fixed_lines;
	QStringList candidates_lines;
	if (!read_board_data(lines, index, values_lines, fixed_lines, candidates_lines, error_message))
	{
		return false;
	}

	QStringList history_lines;
	if (!read_history_section(lines, index, history_lines, error_message))
	{
		return false;
	}

	SudokuBoard loaded_board;

	if (!loaded_board.load_from_text(values_lines, fixed_lines, candidates_lines, history_lines, error_message))
	{
		return false;
	}

	sudoku_board = loaded_board;
	seconds_passed = loaded_seconds;

	error_message.clear();
	return true;
}

bool SudokuFileManager::read_board_section(const QStringList &lines, int &index, const QString &section_name, QStringList &section_lines, QString &error_message) const
{
	skip_empty_lines(lines, index);

	if (index >= lines.size() || lines[index] != section_name)
	{
		error_message = "Invalid " + section_name + " data";
		return false;
	}

	index++;

	section_lines.clear();

	for (int i = 0; i < board_size; i++)
	{
		if (index >= lines.size())
		{
			error_message = "Invalid " + section_name + " data";
			return false;
		}

		section_lines.push_back(lines[index]);
		index++;
	}

	return true;
}

bool SudokuFileManager::read_board_data(const QStringList &lines, int &index, QStringList &values_lines, QStringList &fixed_lines, QStringList &candidates_lines, QString &error_message) const
{
	return read_board_section(lines, index, "values", values_lines, error_message) &&
		   read_board_section(lines, index, "fixed", fixed_lines, error_message) &&
		   read_board_section(lines, index, "candidates", candidates_lines, error_message);
}

bool SudokuFileManager::read_file_lines(const QString &file_name, QStringList &lines, QString &error_message) const
{
	QFile sudoku_file(file_name);

	if (!sudoku_file.open(QIODevice::ReadOnly))
	{
		error_message = "Couldn't open the sudoku file";
		return false;
	}

	QTextStream input(&sudoku_file);

	lines.clear();

	while (!input.atEnd())
	{
		lines.push_back(input.readLine().trimmed());
	}

	return true;
}

bool SudokuFileManager::read_time_section(const QStringList &lines, int &index, int &seconds_passed, QString &error_message) const
{
	skip_empty_lines(lines, index);

	if (index >= lines.size() || lines[index] != "time")
	{
		error_message = "Invalid save file";
		return false;
	}

	index++;

	if (index >= lines.size())
	{
		error_message = "Invalid time data";
		return false;
	}

	bool valid_time = false;
	const int loaded_seconds = lines[index].toInt(&valid_time);

	if (!valid_time || loaded_seconds < 0)
	{
		error_message = "Invalid time data";
		return false;
	}

	seconds_passed = loaded_seconds;
	index++;

	return true;
}

bool SudokuFileManager::read_history_section(const QStringList &lines, int &index, QStringList &history_lines, QString &error_message) const
{
	skip_empty_lines(lines, index);

	if (index >= lines.size() || lines[index] != "history")
	{
		error_message = "Invalid history data";
		return false;
	}

	index++;

	history_lines.clear();

	while (index < lines.size() && lines[index] != "end")
	{
		if (!lines[index].isEmpty())
		{
			history_lines.push_back(lines[index]);
		}

		index++;
	}

	if (index >= lines.size() || lines[index] != "end")
	{
		error_message = "Invalid save file";
		return false;
	}

	index++;

	return true;
}
