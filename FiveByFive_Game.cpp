#include "FiveByFive_Game.h"
#include <iostream>
#include <limits>

FiveByFiveBoard::FiveByFiveBoard()
    : bgf::Board<char>(5, 5, BLANK) {
}

bool FiveByFiveBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();
    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }
    board[x][y] = sym;
    ++n_moves;

    int gained = count_lines(x, y, sym);

    if (sym == 'X') {
        x_score += gained;
    } else {
        o_score+= gained;
    }

    return true;
}

bool FiveByFiveBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) {
        return false;
    }

    char sym = board[x][y];
    int lost = count_lines(x, y,sym);
    if (sym == 'X') x_score -= lost; else o_score -= lost;


    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool FiveByFiveBoard:: is_win(const bgf::Player<char>& player) const {
    if (n_moves != 24) {
        return false;
    }
        int mine   = (player.get_symbol() == 'X') ? x_score: o_score;
        int theirs = (player.get_symbol() == 'X') ? o_score : x_score;
    return mine > theirs;
}
bool FiveByFiveBoard:: is_lose(const bgf::Player<char>& player) const {
    if (n_moves != 24) {
        return false;
    }
    int mine   = (player.get_symbol() == 'X') ? x_score: o_score;
    int theirs = (player.get_symbol() == 'X') ? o_score : x_score;
    return mine < theirs;
}

bool FiveByFiveBoard::is_draw(const bgf::Player<char>& player) const {

    if (n_moves != 24) {
        return false;
    }
    int mine   = (player.get_symbol() == 'X') ? x_score: o_score;
    int theirs = (player.get_symbol() == 'X') ? o_score : x_score;
    return mine == theirs;
}
std::unique_ptr<bgf::Board<char>> FiveByFiveBoard::clone() const {
    return std::make_unique<FiveByFiveBoard>(*this);
}

std::vector<bgf::Move<char>> FiveByFiveBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve(25 - n_moves);

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}
FiveByFiveConsoleUI::FiveByFiveConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}
std::array<std::shared_ptr<bgf::Player<char>>, 2> FiveByFiveConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
            case bgf::PlayerType::RANDOM:
                return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
            case bgf::PlayerType::AI:
                return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
            case bgf::PlayerType::HUMAN:
            default:
                return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
    };
    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}
std::optional<bgf::Move<char>> FiveByFiveConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter x and y (0 to 4): ";

    while (!(std::cin >> x >> y) || x < 0 || x > 4 || y < 0 || y > 4) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 4: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());

}
    int FiveByFiveBoard::count_lines(int x, int y, char sym) const {
        int count = 0;
    int dirs[4][2] = {{1, 0}, {0, 1}, {1, 1}, {-1, 1} };

    for (int i = 0; i < 4; i++) {
        int dx = dirs [i][0];
        int dy = dirs [i][1];

        for (int k = 0; k < 3; k++) {
            int startX = x - k * dx;
            int startY = y - k * dy;

            int endX = startX + 2 * dx;
            int endY = startY + 2 * dy;

            if (!in_bounds(startX,startY) || !in_bounds(endX, endY)) {
                continue;
            }
                if (board[startX][startY] == sym && board[startX + dx ][startY +dy] == sym && board[endX][endY] == sym) {
                    count++;
                }

            }
        }


        return count;
    }