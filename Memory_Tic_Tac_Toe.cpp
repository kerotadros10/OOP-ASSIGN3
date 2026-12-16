#include "Memory_Tic_Tac_Toe.h"
#include <iostream>
#include <limits>

MemoryBoard::MemoryBoard()
    : bgf::Board<char>(3, 3, BLANK) {
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            hidden_board[r][c] = BLANK;
            revealed[r][c] = false;
            board[r][c] = BLANK;
        }
    }
}

bool MemoryBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || hidden_board[x][y] != BLANK) {
        return false;
    }

    hidden_board[x][y] = sym;
    board[x][y] = HIDDEN_MARK;
    revealed[x][y] = false;
    ++n_moves;
    return true;
}

bool MemoryBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || hidden_board[x][y] == BLANK) {
        return false;
    }

    hidden_board[x][y] = BLANK;
    board[x][y] = BLANK;
    revealed[x][y] = false;
    --n_moves;
    return true;
}

bool MemoryBoard::has_three_in_row(char sym) const {
    for (int i = 0; i < 3; ++i) {
        if (hidden_board[i][0] == sym && hidden_board[i][1] == sym && hidden_board[i][2] == sym) {
            return true;
        }
        if (hidden_board[0][i] == sym && hidden_board[1][i] == sym && hidden_board[2][i] == sym) {
            return true;
        }
    }

    if (hidden_board[0][0] == sym && hidden_board[1][1] == sym && hidden_board[2][2] == sym) {
        return true;
    }
    if (hidden_board[0][2] == sym && hidden_board[1][1] == sym && hidden_board[2][0] == sym) {
        return true;
    }

    return false;
}

bool MemoryBoard::is_win(const bgf::Player<char>& player) const {
    return has_three_in_row(player.get_symbol());
}

bool MemoryBoard::is_lose(const bgf::Player<char>& player) const {
    char opp = (player.get_symbol() == 'X') ? 'O' : 'X';
    return has_three_in_row(opp);
}

bool MemoryBoard::is_draw(const bgf::Player<char>& player) const {
    return !is_win(player) && !is_lose(player) && n_moves >= 9;
}

std::unique_ptr<bgf::Board<char>> MemoryBoard::clone() const {
    return std::make_unique<MemoryBoard>(*this);
}

std::vector<bgf::Move<char>> MemoryBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve(9 - n_moves);

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (hidden_board[r][c] == BLANK) {
                moves.emplace_back(r, c, symbol);
            }
        }
    }

    return moves;
}

char MemoryBoard::get_hidden_cell(int x, int y) const {
    if (!in_bounds(x, y)) {
        return BLANK;
    }
    return hidden_board[x][y];
}

bool MemoryBoard::is_cell_occupied(int x, int y) const {
    if (!in_bounds(x, y)) {
        return false;
    }
    return hidden_board[x][y] != BLANK;
}

MemoryConsoleUI::MemoryConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> MemoryConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        if (type == bgf::PlayerType::RANDOM) {
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        }
        return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
    };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

std::optional<bgf::Move<char>> MemoryConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
              << "), enter x and y (0 to 2): ";

    while (!(std::cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 2: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}
