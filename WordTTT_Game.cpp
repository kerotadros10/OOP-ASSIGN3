#include "WordTTT_Game.h"
#include <algorithm>
#include <cctype>
#include <iostream>
#include <limits>

WordBoard::WordBoard(std::shared_ptr<const std::unordered_set<std::string>> dictionary)
    : bgf::Board<char>(3, 3, BLANK), dict(dictionary) {
}

bool WordBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = static_cast<char>(std::toupper(static_cast<unsigned char>(move.get_symbol())));

    if (!in_bounds(x, y) || board[x][y] != BLANK || !std::isalpha(static_cast<unsigned char>(sym))) {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;
    return true;
}

bool WordBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool WordBoard::has_word() const {
    if (!dict) {
        return false;
    }

    auto check_line = [&](char a, char b, char c) -> bool {
        if (a == BLANK || b == BLANK || c == BLANK) {
            return false;
        }

        std::string w_upper;
        w_upper.push_back(static_cast<char>(std::toupper(static_cast<unsigned char>(a))));
        w_upper.push_back(static_cast<char>(std::toupper(static_cast<unsigned char>(b))));
        w_upper.push_back(static_cast<char>(std::toupper(static_cast<unsigned char>(c))));

        if (dict->count(w_upper) > 0) {
            return true;
        }

        std::string w_lower = w_upper;
        for (char& ch : w_lower) {
            ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
        }

        return dict->count(w_lower) > 0;
    };

    for (int i = 0; i < 3; ++i) {
        if (check_line(board[i][0], board[i][1], board[i][2])) {
            return true;
        }
        if (check_line(board[0][i], board[1][i], board[2][i])) {
            return true;
        }
    }

    if (check_line(board[0][0], board[1][1], board[2][2])) {
        return true;
    }
    if (check_line(board[0][2], board[1][1], board[2][0])) {
        return true;
    }

    return false;
}

bool WordBoard::is_win(const bgf::Player<char>& player) const {
    (void)player;
    return has_word();
}

bool WordBoard::is_draw(const bgf::Player<char>& player) const {
    return !is_win(player) && n_moves >= rows * columns;
}

std::unique_ptr<bgf::Board<char>> WordBoard::clone() const {
    auto copy = std::make_unique<WordBoard>(dict);
    copy->board = board;
    copy->n_moves = n_moves;
    return copy;
}

std::vector<bgf::Move<char>> WordBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    char sym = static_cast<char>(std::toupper(static_cast<unsigned char>(symbol)));

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (board[r][c] == BLANK) {
                if (std::isalpha(static_cast<unsigned char>(sym))) {
                    moves.emplace_back(r, c, sym);
                } else {
                    for (char ch = 'A'; ch <= 'Z'; ++ch) {
                        moves.emplace_back(r, c, ch);
                    }
                }
            }
        }
    }

    return moves;
}

WordSmartPlayer::WordSmartPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

std::optional<bgf::Move<char>> WordSmartPlayer::choose_move() {
    const bgf::Board<char>* board_ptr = get_board_ptr();
    if (!board_ptr) {
        return std::nullopt;
    }

    std::unique_ptr<bgf::Board<char>> copy = board_ptr->clone();
    WordBoard* sim = dynamic_cast<WordBoard*>(copy.get());
    if (!sim) {
        return std::nullopt;
    }

    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            if (sim->get_cell(r, c) == ' ') {
                for (char ch = 'A'; ch <= 'Z'; ++ch) {
                    bgf::Move<char> candidate(r, c, ch);
                    if (sim->update_board(candidate)) {
                        bool wins = sim->has_word();
                        sim->undo_move(candidate);
                        if (wins) {
                            return candidate;
                        }
                    }
                }
            }
        }
    }

    std::vector<std::pair<int, int>> preferred = {
        {1, 1}, {0, 0}, {0, 2}, {2, 0}, {2, 2}, {0, 1}, {1, 0}, {1, 2}, {2, 1}
    };

    for (const auto& [r, c] : preferred) {
        if (sim->get_cell(r, c) == ' ') {
            return bgf::Move<char>(r, c, 'E');
        }
    }

    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            if (sim->get_cell(r, c) == ' ') {
                return bgf::Move<char>(r, c, 'A');
            }
        }
    }

    return std::nullopt;
}

WordConsoleUI::WordConsoleUI(std::shared_ptr<const std::unordered_set<std::string>> dictionary)
    : bgf::ConsoleUI<char>(3), dict(dictionary) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> WordConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<WordSmartPlayer>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
    };

    return {
        create_player("Player 1", '1'),
        create_player("Player 2", '2')
    };
}

std::optional<bgf::Move<char>> WordConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x = -1, y = -1;
    char ch = ' ';

    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
              << "), enter x, y (0 to 2) and letter: ";

    while (!(std::cin >> x >> y >> ch) || x < 0 || x > 2 || y < 0 || y > 2 ||
           !std::isalpha(static_cast<unsigned char>(ch))) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter row (0-2), col (0-2), and a letter (A-Z): ";
    }

    ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
    return bgf::Move<char>(x, y, ch);
}