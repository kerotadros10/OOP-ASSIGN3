#include "Misere_Game.h"
#include <iostream>

MisereBoard::MisereBoard() : bgf::Board<char>(3, 3, ' ') {}

bool MisereBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    if (!in_bounds(x, y)) return false;
    if (board[x][y] != ' ') return false;
    board[x][y] = move.get_symbol();
    n_moves++;
    return true;
}

bool MisereBoard::has_three(char symbol) const {
    for (int i = 0; i < 3; i++) {
        if (board[i][0] == symbol && board[i][1] == symbol && board[i][2] == symbol) return true;
        if (board[0][i] == symbol && board[1][i] == symbol && board[2][i] == symbol) return true;
    }
    if (board[0][0] == symbol && board[1][1] == symbol && board[2][2] == symbol) return true;
    if (board[0][2] == symbol && board[1][1] == symbol && board[2][0] == symbol) return true;
    return false;
}

bool MisereBoard::is_win(const bgf::Player<char>& player) const {
    (void)player;
    return false;
}

bool MisereBoard::is_lose(const bgf::Player<char>& player) const {
    return has_three(player.get_symbol());
}

bool MisereBoard::is_draw(const bgf::Player<char>& player) const {
    (void)player;
    return n_moves == 9 && !has_three('X') && !has_three('O');
}

std::vector<bgf::Move<char>> MisereBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int x = 0; x < 3; x++) {
        for (int y = 0; y < 3; y++) {
            if (board[x][y] == ' ') moves.push_back(bgf::Move<char>(x, y, symbol));
        }
    }
    return moves;
}

MisereSmartPlayer::MisereSmartPlayer(std::string name, char symbol)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {}

bool MisereSmartPlayer::would_lose(int x, int y, char symbol) const {
    const bgf::Board<char>* b = get_board_ptr();
    if (!b) return false;
    auto copy = b->get_board_matrix();
    copy[x][y] = symbol;
    for (int i = 0; i < 3; i++) {
        if (copy[i][0] == symbol && copy[i][1] == symbol && copy[i][2] == symbol) return true;
        if (copy[0][i] == symbol && copy[1][i] == symbol && copy[2][i] == symbol) return true;
    }
    if (copy[0][0] == symbol && copy[1][1] == symbol && copy[2][2] == symbol) return true;
    if (copy[0][2] == symbol && copy[1][1] == symbol && copy[2][0] == symbol) return true;
    return false;
}

std::optional<bgf::Move<char>> MisereSmartPlayer::choose_move() {
    const bgf::Board<char>* board = get_board_ptr();
    if (!board) return std::nullopt;
    std::vector<bgf::Move<char>> moves = board->get_valid_moves(get_symbol());
    if (moves.empty()) return std::nullopt;
    for (auto m : moves) {
        if (!would_lose(m.get_x(), m.get_y(), get_symbol())) return m;
    }
    return moves[0];
}

MisereUI::MisereUI() : bgf::ConsoleUI<char>(3) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2> MisereUI::setup_players() {
    std::string name1 = prompt_player_name("Player 1 (X)");
    bgf::PlayerType type1 = prompt_player_type("Player 1");
    std::string name2 = prompt_player_name("Player 2 (O)");
    bgf::PlayerType type2 = prompt_player_type("Player 2");

    std::shared_ptr<bgf::Player<char>> p1, p2;
    if (type1 == bgf::PlayerType::HUMAN) p1 = std::make_shared<bgf::Player<char>>(name1, 'X', bgf::PlayerType::HUMAN);
    else if (type1 == bgf::PlayerType::RANDOM) p1 = std::make_shared<bgf::RandomPlayer<char>>(name1, 'X');
    else p1 = std::make_shared<MisereSmartPlayer>(name1, 'X');

    if (type2 == bgf::PlayerType::HUMAN) p2 = std::make_shared<bgf::Player<char>>(name2, 'O', bgf::PlayerType::HUMAN);
    else if (type2 == bgf::PlayerType::RANDOM) p2 = std::make_shared<bgf::RandomPlayer<char>>(name2, 'O');
    else p2 = std::make_shared<MisereSmartPlayer>(name2, 'O');

    return {p1, p2};
}
std::optional<bgf::Move<char>> MisereUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    while (true) {
        std::cout << player.get_name() << " (" << player.get_symbol()
                  << "), enter row and column (0-2): ";
        if (!(std::cin >> x >> y)) {
            if (std::cin.eof()) return std::nullopt;
            std::cin.clear();
            std::cin.ignore(10000, '\n');
            std::cout << "Invalid input, try again.\n";
            continue;
        }
        if (x < 0 || x > 2 || y < 0 || y > 2) {
            std::cout << "Out of range, try again.\n";
            continue;
        }
        return bgf::Move<char>(x, y, player.get_symbol());
    }
}
