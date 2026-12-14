#include "Diamond_Game.h"
#include <iostream>

DiamondBoard::DiamondBoard() : bgf::Board<char>(5, 5, '#') {
    for (int x = 0; x < 5; x++) {
        for (int y = 0; y < 5; y++) {
            if (is_valid_cell(x, y)) board[x][y] = ' ';
        }
    }
}

bool DiamondBoard::is_valid_cell(int x, int y) const {
    int dx = x - 2; if (dx < 0) dx = -dx;
    int dy = y - 2; if (dy < 0) dy = -dy;
    return dx + dy <= 2;
}

bool DiamondBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    if (!in_bounds(x, y)) return false;
    if (!is_valid_cell(x, y)) return false;
    if (board[x][y] != ' ') return false;
    board[x][y] = move.get_symbol();
    n_moves++;
    return true;
}

bool DiamondBoard::has_line(char symbol, int len, int dir) const {
    int dx = 0, dy = 0;
    if (dir == 0) { dx = 0; dy = 1; }
    if (dir == 1) { dx = 1; dy = 0; }
    if (dir == 2) { dx = 1; dy = 1; }
    if (dir == 3) { dx = 1; dy = -1; }
    for (int x = 0; x < 5; x++) {
        for (int y = 0; y < 5; y++) {
            bool ok = true;
            for (int k = 0; k < len; k++) {
                int nx = x + dx * k;
                int ny = y + dy * k;
                if (!in_bounds(nx, ny) || !is_valid_cell(nx, ny) || board[nx][ny] != symbol) { ok = false; break; }
            }
            if (ok) return true;
        }
    }
    return false;
}

bool DiamondBoard::would_win(int x, int y, char symbol) const {
    // جرب الحركة دي على نسخة من البورد، وشوف هتكسب ولا لأ
    auto copy = board;
    copy[x][y] = symbol;
    // هنشوف لو فيه خط 3 وخط 4 في اتجاهين مختلفين على النسخة دي
    for (int d1 = 0; d1 < 4; d1++) {
        for (int d2 = 0; d2 < 4; d2++) {
            if (d1 == d2) continue;
            bool has3 = false, has4 = false;
            // دور على خط 3 في اتجاه d1
            for (int sx = 0; sx < 5 && !has3; sx++) {
                for (int sy = 0; sy < 5; sy++) {
                    int dx = 0, dy = 0;
                    if (d1 == 0) { dx = 0; dy = 1; } if (d1 == 1) { dx = 1; dy = 0; }
                    if (d1 == 2) { dx = 1; dy = 1; } if (d1 == 3) { dx = 1; dy = -1; }
                    bool ok = true;
                    for (int k = 0; k < 3; k++) { int nx = sx + dx * k, ny = sy + dy * k; if (!in_bounds(nx, ny) || !is_valid_cell(nx, ny) || copy[nx][ny] != symbol) { ok = false; break; } }
                    if (ok) has3 = true;
                }
            }
            // دور على خط 4 في اتجاه d2
            for (int sx = 0; sx < 5 && !has4; sx++) {
                for (int sy = 0; sy < 5; sy++) {
                    int dx = 0, dy = 0;
                    if (d2 == 0) { dx = 0; dy = 1; } if (d2 == 1) { dx = 1; dy = 0; }
                    if (d2 == 2) { dx = 1; dy = 1; } if (d2 == 3) { dx = 1; dy = -1; }
                    bool ok = true;
                    for (int k = 0; k < 4; k++) { int nx = sx + dx * k, ny = sy + dy * k; if (!in_bounds(nx, ny) || !is_valid_cell(nx, ny) || copy[nx][ny] != symbol) { ok = false; break; } }
                    if (ok) has4 = true;
                }
            }
            if (has3 && has4) return true;
        }
    }
    return false;
}

bool DiamondBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();
    for (int d1 = 0; d1 < 4; d1++) {
        for (int d2 = 0; d2 < 4; d2++) {
            if (d1 == d2) continue;
            if (has_line(s, 3, d1) && has_line(s, 4, d2)) return true;
        }
    }
    return false;
}

bool DiamondBoard::is_lose(const bgf::Player<char>& player) const {
    (void)player;
    return false;
}

bool DiamondBoard::is_draw(const bgf::Player<char>& player) const {
    (void)player;
    return n_moves == 13;
}

std::vector<bgf::Move<char>> DiamondBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int x = 0; x < 5; x++) {
        for (int y = 0; y < 5; y++) {
            if (is_valid_cell(x, y) && board[x][y] == ' ') moves.push_back(bgf::Move<char>(x, y, symbol));
        }
    }
    return moves;
}

DiamondSmartPlayer::DiamondSmartPlayer(std::string name, char symbol)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {}

std::optional<bgf::Move<char>> DiamondSmartPlayer::choose_move() {
    const DiamondBoard* b = dynamic_cast<const DiamondBoard*>(get_board_ptr());
    if (!b) return std::nullopt;
    std::vector<bgf::Move<char>> moves = b->get_valid_moves(get_symbol());
    if (moves.empty()) return std::nullopt;
    char me = get_symbol();
    char opp = (me == 'X' ? 'O' : 'X');
    for (auto m : moves) if (b->would_win(m.get_x(), m.get_y(), me)) return m;
    for (auto m : moves) if (b->would_win(m.get_x(), m.get_y(), opp)) return m;
    for (auto m : moves) if (m.get_x() == 2 && m.get_y() == 2) return m;
    return moves[0];
}

DiamondUI::DiamondUI() : bgf::ConsoleUI<char>(3) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2> DiamondUI::setup_players() {
    std::string name1 = prompt_player_name("Player 1 (X)");
    bgf::PlayerType type1 = prompt_player_type("Player 1");
    std::string name2 = prompt_player_name("Player 2 (O)");
    bgf::PlayerType type2 = prompt_player_type("Player 2");

    std::shared_ptr<bgf::Player<char>> p1, p2;
    if (type1 == bgf::PlayerType::HUMAN) p1 = std::make_shared<bgf::Player<char>>(name1, 'X', bgf::PlayerType::HUMAN);
    else if (type1 == bgf::PlayerType::RANDOM) p1 = std::make_shared<bgf::RandomPlayer<char>>(name1, 'X');
    else p1 = std::make_shared<DiamondSmartPlayer>(name1, 'X');

    if (type2 == bgf::PlayerType::HUMAN) p2 = std::make_shared<bgf::Player<char>>(name2, 'O', bgf::PlayerType::HUMAN);
    else if (type2 == bgf::PlayerType::RANDOM) p2 = std::make_shared<bgf::RandomPlayer<char>>(name2, 'O');
    else p2 = std::make_shared<DiamondSmartPlayer>(name2, 'O');

    return { p1, p2 };
}

std::optional<bgf::Move<char>> DiamondUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << player.get_name() << " (" << player.get_symbol() << ") turn.\n";
    std::cout << "Row (0-4): ";
    if (!(std::cin >> x)) { std::cin.clear(); std::cin.ignore(10000, '\n'); return std::nullopt; }
    std::cout << "Column (0-4): ";
    if (!(std::cin >> y)) { std::cin.clear(); std::cin.ignore(10000, '\n'); return std::nullopt; }
    return bgf::Move<char>(x, y, player.get_symbol());
}
