# Sudoku Solver in C 

Fully playable Sudoku Project that includes a dark mode and has an auto-solver built-in for when you get stuck. 

## What's in it?
* **Standard Gameplay:** Click a cell and type a number (1-9). Hit `0` or `Backspace` to clear it.
* **Auto-Solver:** Press `S` and the game will solve the rest of the board using recursive backtracking.
* **Hints:** Press `H` to reveal the correct number for the cell you currently have selected.
* **Under the Hood/The USP:** Uses bitmasks to efficiently keep track of which numbers are used in each row, column, and 3x3 box.
* **Quality of Life:** Press `F` for fullscreen and `D` to toggle Dark Mode. Press `N` to load a new puzzle.

## How to run this locally
You'll need a C compiler (like GCC) and [Raylib](https://www.raylib.com/) installed on your machine. 

Make sure `puzzle.txt` (which holds the starting boards) and your `resources/error.wav` file are in the same folder as the source code. 

To compile it from your terminal, run something like this (note: your flags might vary slightly depending on if you are on Windows, Mac, or Linux):

```bash
gcc "Sudoku final.c" -o sudoku -lraylib -lGL -lm -lpthread -ldl -lrt -lX11