#ifndef SUDOKU_CONSTANTS_H
#define SUDOKU_CONSTANTS_H

namespace SudokuConstants
{
	constexpr int board_size = 9;
	constexpr int block_size = 3;
	constexpr int cells_count = board_size * board_size;

	constexpr int empty_value = 0;
	constexpr int min_value = 1;
	constexpr int max_value = board_size;
}	 // namespace SudokuConstants

#endif	  // SUDOKU_CONSTANTS_H
