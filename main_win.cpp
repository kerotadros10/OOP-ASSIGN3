#define NOMINMAX
#include <windows.h>
#include <memory>
#include <string>
#include <vector>
#include <unordered_set>
#include <fstream>
#include <cctype>
#include <cmath>

#include "BoardGame_Framework.h"
#include "SUS_Game.h"
#include "FourInARow_Game.h"
#include "FiveByFive_Game.h"
#include "WordTTT_Game.h"
#include "Misere_Game.h"
#include "Diamond_Game.h"
#include "FourByFour_Game.h"
#include "Pyramid_Game.h"
#include "Numerical_Game.h"
#include "Obstacles_Game.h"
#include "Memory_Tic_Tac_Toe.h"
#include "XO_Game.h"

enum GameId {
    GAME_NONE = 0,
    GAME_SUS = 1,
    GAME_FOUR_ROW = 2,
    GAME_5X5 = 3,
    GAME_WORD = 4,
    GAME_MISERE = 5,
    GAME_DIAMOND = 6,
    GAME_4X4 = 7,
    GAME_PYRAMID = 8,
    GAME_NUMERICAL = 9,
    GAME_OBSTACLES = 10,
    GAME_MEMORY = 11,
    GAME_XO = 12
};

enum ScreenState {
    SCREEN_MENU = 0,
    SCREEN_SETUP = 1,
    SCREEN_GAME = 2
};

ScreenState g_screen = SCREEN_MENU;
int g_currentGame = GAME_NONE;
int g_opponentType = 2; // 0 = Human, 1 = Random, 2 = Smart AI
std::string g_p1Name = "Player 1";
std::string g_p2Name = "Smart AI";

std::unique_ptr<bgf::GameEngine<char>> g_charEngine;
std::unique_ptr<bgf::GameEngine<int>> g_intEngine;
std::shared_ptr<const std::unordered_set<std::string>> g_dict;

HWND g_menuBtns[12];
HWND g_menuTitle;

HWND g_setupTitle;
HWND g_p1Label;
HWND g_p1Input;
HWND g_oppTypeLabel;
HWND g_typeHumanBtn;
HWND g_typeRandomBtn;
HWND g_typeAIBtn;
HWND g_p2Label;
HWND g_p2Input;
HWND g_startPlayBtn;

HWND g_backBtn;
HWND g_restartBtn;
HWND g_statusLabel;
HWND g_helperLabel;
HWND g_cellBtns[6][7];
HWND g_extraBtns[26];

HFONT g_titleFont;
HFONT g_btnFont;
HFONT g_cellFont;
HBRUSH g_bgBrush;
HBRUSH g_btnBrush;
HBRUSH g_activeBrush;

char g_selectedChar = 'S';
int g_selectedNum = 1;
int g_selFromR = -1;
int g_selFromC = -1;

const char* g_gameNames[12] = {
    "1. SUS Game", "2. Four-in-a-Row", "3. 5x5 Tic-Tac-Toe",
    "4. Word Tic-Tac-Toe", "5. Misere Tic-Tac-Toe", "6. Diamond Tic-Tac-Toe",
    "7. 4x4 Tic-Tac-Toe", "8. Pyramid Tic-Tac-Toe", "9. Numerical Tic-Tac-Toe",
    "10. Obstacles Tic-Tac-Toe", "11. Memory Tic-Tac-Toe", "12. Classic XO (3x3)"
};

std::shared_ptr<const std::unordered_set<std::string>> LoadDict(const std::string& path) {
    auto dict = std::make_shared<std::unordered_set<std::string>>();
    std::ifstream fin(path);
    std::string w;
    if (fin.is_open()) {
        while (fin >> w) {
            if (w.size() == 3) {
                for (char& c : w) c = (char)std::toupper((unsigned char)c);
                dict->insert(w);
            }
        }
    }
    if (dict->empty()) {
        *dict = {
            "CAT", "DOG", "BAT", "RAT", "SUN", "RUN", "FUN", "PEN", "HEN", "TEN",
            "MAN", "CAN", "FAN", "PAN", "VAN", "CAR", "BAR", "FAR", "JAR", "WAR",
            "BOX", "FOX", "TOP", "POT", "HOT", "LOT", "NOT", "DOT", "GOT", "BOY",
            "TOY", "JOY", "DAY", "SAY", "WAY", "MAY", "PAY", "LAY", "BED", "RED",
            "FED", "LED", "BIG", "PIG", "DIG", "FIG", "WIG", "WIN", "PIN", "TIN",
            "SIT", "HIT", "BIT", "FIT", "KIT", "CUP", "PUP", "BUS", "NUT", "CUT",
            "HUT", "BUT", "OUT", "OUR", "ONE", "TWO", "SIX", "ICE", "AGE", "APE",
            "ART", "ARM", "AIR", "ANT", "ACT", "ADD", "ALL", "AND", "ANY", "ASK",
            "BAD", "BAG", "BEE", "BUG", "CAP", "COW", "CRY", "DRY", "EAR", "EAT",
            "EGG", "END", "EYE", "FLY", "GET", "GOD", "GUN", "HAT", "HER", "HIM",
            "HIS", "HOW", "INK", "KEY", "KID", "LAW", "LEG", "LET", "LID", "LIE",
            "LIP", "LOW", "MAD", "MAP", "MIX", "MUD", "NET", "NEW", "NOW", "OIL",
            "OLD", "OWL", "OWN", "PET", "PIE", "PUT", "RAW", "ROW", "SAD", "SEA",
            "SEE", "SET", "SHE", "SHY", "SKY", "SON", "TEA", "THE", "TIE", "TOE",
            "TRY", "USE", "WET", "WHO", "WHY", "YES", "YET", "YOU", "ZOO"
        };
    }
    return dict;
}

std::string BuildEndMessage(bgf::GameStatus status, const std::string& rawMsg) {
    if (status == bgf::GameStatus::DRAW) {
        return "Draw!";
    }
    std::string winnerName = g_p1Name;
    size_t pos = rawMsg.find(" wins!");
    if (pos != std::string::npos) {
        winnerName = rawMsg.substr(0, pos);
    }
    return "Congratulations " + winnerName + "!";
}

void HideAllControls() {
    ShowWindow(g_menuTitle, SW_HIDE);
    for (int i = 0; i < 12; ++i) ShowWindow(g_menuBtns[i], SW_HIDE);

    ShowWindow(g_setupTitle, SW_HIDE);
    ShowWindow(g_p1Label, SW_HIDE);
    ShowWindow(g_p1Input, SW_HIDE);
    ShowWindow(g_oppTypeLabel, SW_HIDE);
    ShowWindow(g_typeHumanBtn, SW_HIDE);
    ShowWindow(g_typeRandomBtn, SW_HIDE);
    ShowWindow(g_typeAIBtn, SW_HIDE);
    ShowWindow(g_p2Label, SW_HIDE);
    ShowWindow(g_p2Input, SW_HIDE);
    ShowWindow(g_startPlayBtn, SW_HIDE);

    ShowWindow(g_backBtn, SW_HIDE);
    ShowWindow(g_restartBtn, SW_HIDE);
    ShowWindow(g_statusLabel, SW_HIDE);
    ShowWindow(g_helperLabel, SW_HIDE);
    for (int r = 0; r < 6; ++r)
        for (int c = 0; c < 7; ++c)
            ShowWindow(g_cellBtns[r][c], SW_HIDE);
    for (int i = 0; i < 26; ++i)
        ShowWindow(g_extraBtns[i], SW_HIDE);
}

void ShowMainMenu() {
    g_screen = SCREEN_MENU;
    g_currentGame = GAME_NONE;
    g_charEngine.reset();
    g_intEngine.reset();
    HideAllControls();
    ShowWindow(g_menuTitle, SW_SHOW);
    for (int i = 0; i < 12; ++i) ShowWindow(g_menuBtns[i], SW_SHOW);
}

void RefreshSetupControls() {
    bool hasSmartAI = (g_currentGame != GAME_NUMERICAL && g_currentGame != GAME_OBSTACLES && g_currentGame != GAME_MEMORY);
    EnableWindow(g_typeAIBtn, hasSmartAI);
    if (!hasSmartAI && g_opponentType == 2) g_opponentType = 1;

    SetWindowTextA(g_typeHumanBtn, g_opponentType == 0 ? "[ Human ]" : "Human");
    SetWindowTextA(g_typeRandomBtn, g_opponentType == 1 ? "[ Random ]" : "Random");
    SetWindowTextA(g_typeAIBtn, g_opponentType == 2 ? "[ Smart AI ]" : "Smart AI");

    if (g_opponentType == 0) {
        ShowWindow(g_p2Label, SW_SHOW);
        ShowWindow(g_p2Input, SW_SHOW);
    } else {
        ShowWindow(g_p2Label, SW_HIDE);
        ShowWindow(g_p2Input, SW_HIDE);
    }
}

void ShowSetupScreen(int gameId) {
    g_screen = SCREEN_SETUP;
    g_currentGame = gameId;
    HideAllControls();

    std::string title = std::string("Setup: ") + g_gameNames[gameId - 1];
    SetWindowTextA(g_setupTitle, title.c_str());

    ShowWindow(g_backBtn, SW_SHOW);
    ShowWindow(g_setupTitle, SW_SHOW);
    ShowWindow(g_p1Label, SW_SHOW);
    ShowWindow(g_p1Input, SW_SHOW);
    ShowWindow(g_oppTypeLabel, SW_SHOW);
    ShowWindow(g_typeHumanBtn, SW_SHOW);
    ShowWindow(g_typeRandomBtn, SW_SHOW);
    ShowWindow(g_typeAIBtn, SW_SHOW);
    ShowWindow(g_startPlayBtn, SW_SHOW);

    RefreshSetupControls();
}

void UpdateGameScreen(HWND hwnd) {
    if (g_screen != SCREEN_GAME || g_currentGame == GAME_NONE) return;

    if (g_currentGame == GAME_NUMERICAL && g_intEngine) {
        const auto mat = g_intEngine->get_board().get_display_matrix();
        bool over = (g_intEngine->get_status() != bgf::GameStatus::IN_PROGRESS);
        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                std::string txt = (mat[r][c] == 0) ? " " : std::to_string(mat[r][c]);
                SetWindowTextA(g_cellBtns[r][c], txt.c_str());
                EnableWindow(g_cellBtns[r][c], !over);
            }
        }
        int sym = g_intEngine->get_current_player().get_symbol();
        const auto* nb = dynamic_cast<const NumericalBoard*>(&g_intEngine->get_board());
        for (int n = 1; n <= 9; ++n) {
            bool validTurn = (sym == 1 && n % 2 == 1) || (sym == 2 && n % 2 == 0);
            bool used = nb ? nb->is_number_used(n) : false;
            EnableWindow(g_extraBtns[n - 1], !over && validTurn && !used);
            if (!over && validTurn && !used && ((sym == 1 && g_selectedNum % 2 == 0) || (sym == 2 && g_selectedNum % 2 == 1) || (nb && nb->is_number_used(g_selectedNum)))) {
                g_selectedNum = n;
            }
        }
        std::string helper = "Selected Number: " + std::to_string(g_selectedNum);
        SetWindowTextA(g_helperLabel, helper.c_str());

        if (over) {
            std::string msg = BuildEndMessage(g_intEngine->get_status(), g_intEngine->get_status_message());
            SetWindowTextA(g_statusLabel, msg.c_str());
            MessageBoxA(hwnd, msg.c_str(), "Game Over", MB_OK);
        } else {
            std::string turn = "Turn: " + g_intEngine->get_current_player().get_name() + (sym == 1 ? " (Odd)" : " (Even)");
            SetWindowTextA(g_statusLabel, turn.c_str());
        }
        return;
    }

    if (!g_charEngine) return;
    const auto mat = g_charEngine->get_board().get_display_matrix();
    int rows = (int)mat.size();
    int cols = (int)mat[0].size();
    bool over = (g_charEngine->get_status() != bgf::GameStatus::IN_PROGRESS);

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            if (g_currentGame == GAME_PYRAMID && !PyramidBoard::is_pyramid_cell(r, c)) continue;
            if (g_currentGame == GAME_DIAMOND && (std::abs(r - 2) + std::abs(c - 2) > 2)) continue;
            char lbl[2] = { mat[r][c], '\0' };
            SetWindowTextA(g_cellBtns[r][c], lbl);
            EnableWindow(g_cellBtns[r][c], !over);
        }
    }

    if (g_currentGame == GAME_SUS) {
        const auto* sb = dynamic_cast<const SUSBoard*>(&g_charEngine->get_board());
        char fixed = sb ? sb->get_current_letter() : '\0';
        std::string info = fixed ? std::string("Your letter: ") + fixed : std::string("Choose your letter: ") + g_selectedChar;
        EnableWindow(g_extraBtns[0], !over && !fixed);
        EnableWindow(g_extraBtns[1], !over && !fixed);
        if (sb) info += " | " + g_p1Name + ": " + std::to_string(sb->get_p1_score()) + " - " + g_p2Name + ": " + std::to_string(sb->get_p2_score());
        SetWindowTextA(g_helperLabel, info.c_str());
    } else if (g_currentGame == GAME_WORD) {
        std::string info = std::string("Selected Letter: ") + g_selectedChar;
        SetWindowTextA(g_helperLabel, info.c_str());
    } else if (g_currentGame == GAME_4X4) {
        std::string info = (g_selFromR == -1) ? "Step 1: Click your token to move" : ("Selected (" + std::to_string(g_selFromR) + "," + std::to_string(g_selFromC) + ") -> Click destination");
        SetWindowTextA(g_helperLabel, info.c_str());
    } else if (g_currentGame == GAME_5X5) {
        const auto* fb = dynamic_cast<const FiveByFiveBoard*>(&g_charEngine->get_board());
        if (fb) {
            std::string info = g_p1Name + " (X): " + std::to_string(fb->get_score('X')) + " | " + g_p2Name + " (O): " + std::to_string(fb->get_score('O'));
            SetWindowTextA(g_helperLabel, info.c_str());
        }
    }

    if (over) {
        std::string msg = BuildEndMessage(g_charEngine->get_status(), g_charEngine->get_status_message());
        SetWindowTextA(g_statusLabel, msg.c_str());
        MessageBoxA(hwnd, msg.c_str(), "Game Over", MB_OK);
    } else {
        std::string turn = "Turn: " + g_charEngine->get_current_player().get_name();
        SetWindowTextA(g_statusLabel, turn.c_str());
    }
}

void LaunchConfiguredGame(HWND hwnd) {
    char buf1[128] = {0};
    GetWindowTextA(g_p1Input, buf1, 127);
    g_p1Name = (strlen(buf1) > 0) ? std::string(buf1) : "Player 1";

    if (g_opponentType == 0) {
        char buf2[128] = {0};
        GetWindowTextA(g_p2Input, buf2, 127);
        g_p2Name = (strlen(buf2) > 0) ? std::string(buf2) : "Player 2";
    } else if (g_opponentType == 1) {
        g_p2Name = "Random Computer";
    } else {
        g_p2Name = "Smart AI";
    }

    g_screen = SCREEN_GAME;
    g_selFromR = -1;
    g_selFromC = -1;
    g_charEngine.reset();
    g_intEngine.reset();

    HideAllControls();
    ShowWindow(g_backBtn, SW_SHOW);
    ShowWindow(g_restartBtn, SW_SHOW);
    ShowWindow(g_statusLabel, SW_SHOW);

    int gameId = g_currentGame;
    int rows = 3, cols = 3;
    if (gameId == GAME_FOUR_ROW) { rows = 6; cols = 7; }
    else if (gameId == GAME_5X5 || gameId == GAME_DIAMOND) { rows = 5; cols = 5; }
    else if (gameId == GAME_4X4) { rows = 4; cols = 4; }
    else if (gameId == GAME_PYRAMID) { rows = 3; cols = 5; }
    else if (gameId == GAME_OBSTACLES) { rows = 6; cols = 6; }

    int cellSize = std::min(480 / cols, 420 / rows);
    if (cellSize > 110) cellSize = 110;
    int startX = (640 - cols * cellSize) / 2;
    int startY = 115;

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            if (gameId == GAME_PYRAMID && !PyramidBoard::is_pyramid_cell(r, c)) continue;
            if (gameId == GAME_DIAMOND && (std::abs(r - 2) + std::abs(c - 2) > 2)) continue;
            MoveWindow(g_cellBtns[r][c], startX + c * cellSize, startY + r * cellSize, cellSize - 4, cellSize - 4, TRUE);
            ShowWindow(g_cellBtns[r][c], SW_SHOW);
        }
    }

    if (gameId == GAME_SUS) {
        g_selectedChar = 'S';
        ShowWindow(g_helperLabel, SW_SHOW);
        SetWindowTextA(g_extraBtns[0], "S");
        SetWindowTextA(g_extraBtns[1], "U");
        MoveWindow(g_extraBtns[0], 240, 560, 70, 40, TRUE);
        MoveWindow(g_extraBtns[1], 330, 560, 70, 40, TRUE);
        ShowWindow(g_extraBtns[0], SW_SHOW);
        ShowWindow(g_extraBtns[1], SW_SHOW);
        EnableWindow(g_extraBtns[0], TRUE);
        EnableWindow(g_extraBtns[1], TRUE);
    } else if (gameId == GAME_NUMERICAL) {
        g_selectedNum = 1;
        ShowWindow(g_helperLabel, SW_SHOW);
        for (int i = 0; i < 9; ++i) {
            std::string s = std::to_string(i + 1);
            SetWindowTextA(g_extraBtns[i], s.c_str());
            MoveWindow(g_extraBtns[i], 105 + i * 48, 560, 44, 40, TRUE);
            ShowWindow(g_extraBtns[i], SW_SHOW);
        }
    } else if (gameId == GAME_WORD) {
        g_selectedChar = 'A';
        ShowWindow(g_helperLabel, SW_SHOW);
        for (int i = 0; i < 26; ++i) {
            char ch[2] = { (char)('A' + i), '\0' };
            SetWindowTextA(g_extraBtns[i], ch);
            int row = i / 13;
            int col = i % 13;
            MoveWindow(g_extraBtns[i], 60 + col * 40, 550 + row * 38, 36, 34, TRUE);
            ShowWindow(g_extraBtns[i], SW_SHOW);
            EnableWindow(g_extraBtns[i], TRUE);
        }
    } else if (gameId == GAME_4X4 || gameId == GAME_5X5) {
        ShowWindow(g_helperLabel, SW_SHOW);
    }

    auto makeCharP2 = [&](char sym, auto smartFactory) -> std::shared_ptr<bgf::Player<char>> {
        if (g_opponentType == 0) return std::make_shared<bgf::Player<char>>(g_p2Name, sym, bgf::PlayerType::HUMAN);
        if (g_opponentType == 1) return std::make_shared<bgf::RandomPlayer<char>>(g_p2Name, sym);
        return smartFactory();
    };

    if (gameId == GAME_NUMERICAL) {
        auto b = std::make_shared<NumericalBoard>();
        auto p1 = std::make_shared<bgf::Player<int>>(g_p1Name, 1, bgf::PlayerType::HUMAN);
        std::shared_ptr<bgf::Player<int>> p2 = (g_opponentType == 0)
            ? std::make_shared<bgf::Player<int>>(g_p2Name, 2, bgf::PlayerType::HUMAN)
            : std::static_pointer_cast<bgf::Player<int>>(std::make_shared<bgf::RandomPlayer<int>>(g_p2Name, 2));
        g_intEngine = std::make_unique<bgf::GameEngine<int>>(b, std::array{ p1, p2 }, nullptr);
    } else if (gameId == GAME_SUS) {
        auto b = std::make_shared<SUSBoard>();
        std::shared_ptr<bgf::Player<char>> p1 = std::make_shared<SUSPlayer>(g_p1Name, 'S', bgf::PlayerType::HUMAN, 0);
        std::shared_ptr<bgf::Player<char>> p2;
        if (g_opponentType == 0) p2 = std::make_shared<SUSPlayer>(g_p2Name, 'U', bgf::PlayerType::HUMAN, 1);
        else if (g_opponentType == 1) p2 = std::make_shared<SUSRandomPlayer>(g_p2Name, 'U', 1);
        else p2 = std::make_shared<SUSSmartAI>(g_p2Name, 'U', 1);
        g_charEngine = std::make_unique<bgf::GameEngine<char>>(b, std::array{ p1, p2 }, nullptr);
    } else if (gameId == GAME_FOUR_ROW) {
        auto b = std::make_shared<FourInARowBoard>();
        auto p1 = std::make_shared<bgf::Player<char>>(g_p1Name, 'X', bgf::PlayerType::HUMAN);
        auto p2 = makeCharP2('O', [&]() { return std::make_shared<FourInARowSmartAI>(g_p2Name, 'O'); });
        g_charEngine = std::make_unique<bgf::GameEngine<char>>(b, std::array{ p1, p2 }, nullptr);
    } else if (gameId == GAME_5X5) {
        auto b = std::make_shared<FiveByFiveBoard>();
        auto p1 = std::make_shared<bgf::Player<char>>(g_p1Name, 'X', bgf::PlayerType::HUMAN);
        auto p2 = makeCharP2('O', [&]() { return std::make_shared<FiveByFiveSmartPlayer>(g_p2Name, 'O'); });
        g_charEngine = std::make_unique<bgf::GameEngine<char>>(b, std::array{ p1, p2 }, nullptr);
    } else if (gameId == GAME_WORD) {
        auto b = std::make_shared<WordBoard>(g_dict);
        auto p1 = std::make_shared<bgf::Player<char>>(g_p1Name, '1', bgf::PlayerType::HUMAN);
        auto p2 = makeCharP2('2', [&]() { return std::make_shared<WordSmartPlayer>(g_p2Name, '2'); });
        g_charEngine = std::make_unique<bgf::GameEngine<char>>(b, std::array{ p1, p2 }, nullptr);
    } else if (gameId == GAME_MISERE) {
        auto b = std::make_shared<MisereBoard>();
        auto p1 = std::make_shared<bgf::Player<char>>(g_p1Name, 'X', bgf::PlayerType::HUMAN);
        auto p2 = makeCharP2('O', [&]() { return std::make_shared<MisereSmartPlayer>(g_p2Name, 'O'); });
        g_charEngine = std::make_unique<bgf::GameEngine<char>>(b, std::array{ p1, p2 }, nullptr);
    } else if (gameId == GAME_DIAMOND) {
        auto b = std::make_shared<DiamondBoard>();
        auto p1 = std::make_shared<bgf::Player<char>>(g_p1Name, 'X', bgf::PlayerType::HUMAN);
        auto p2 = makeCharP2('O', [&]() { return std::make_shared<DiamondSmartPlayer>(g_p2Name, 'O'); });
        g_charEngine = std::make_unique<bgf::GameEngine<char>>(b, std::array{ p1, p2 }, nullptr);
    } else if (gameId == GAME_4X4) {
        auto b = std::make_shared<FourByFourBoard>();
        auto p1 = std::make_shared<bgf::Player<char>>(g_p1Name, 'X', bgf::PlayerType::HUMAN);
        auto p2 = makeCharP2('O', [&]() { return std::make_shared<FourByFourMinimaxPlayer>(g_p2Name, 'O'); });
        g_charEngine = std::make_unique<bgf::GameEngine<char>>(b, std::array{ p1, p2 }, nullptr);
    } else if (gameId == GAME_PYRAMID) {
        auto b = std::make_shared<PyramidBoard>();
        auto p1 = std::make_shared<bgf::Player<char>>(g_p1Name, 'X', bgf::PlayerType::HUMAN);
        auto p2 = makeCharP2('O', [&]() { return std::make_shared<PyramidMinimaxPlayer>(g_p2Name, 'O'); });
        g_charEngine = std::make_unique<bgf::GameEngine<char>>(b, std::array{ p1, p2 }, nullptr);
    } else if (gameId == GAME_OBSTACLES) {
        auto b = std::make_shared<ObstaclesBoard>();
        auto p1 = std::make_shared<bgf::Player<char>>(g_p1Name, 'X', bgf::PlayerType::HUMAN);
        std::shared_ptr<bgf::Player<char>> p2 = (g_opponentType == 0)
            ? std::make_shared<bgf::Player<char>>(g_p2Name, 'O', bgf::PlayerType::HUMAN)
            : std::static_pointer_cast<bgf::Player<char>>(std::make_shared<bgf::RandomPlayer<char>>(g_p2Name, 'O'));
        g_charEngine = std::make_unique<bgf::GameEngine<char>>(b, std::array{ p1, p2 }, nullptr);
    } else if (gameId == GAME_MEMORY) {
        auto b = std::make_shared<MemoryBoard>();
        auto p1 = std::make_shared<bgf::Player<char>>(g_p1Name, 'X', bgf::PlayerType::HUMAN);
        std::shared_ptr<bgf::Player<char>> p2 = (g_opponentType == 0)
            ? std::make_shared<bgf::Player<char>>(g_p2Name, 'O', bgf::PlayerType::HUMAN)
            : std::static_pointer_cast<bgf::Player<char>>(std::make_shared<bgf::RandomPlayer<char>>(g_p2Name, 'O'));
        g_charEngine = std::make_unique<bgf::GameEngine<char>>(b, std::array{ p1, p2 }, nullptr);
    } else if (gameId == GAME_XO) {
        auto b = std::make_shared<XOBoard>();
        auto p1 = std::make_shared<bgf::Player<char>>(g_p1Name, 'X', bgf::PlayerType::HUMAN);
        auto p2 = makeCharP2('O', [&]() { return std::make_shared<XOMinimaxPlayer>(g_p2Name, 'O'); });
        g_charEngine = std::make_unique<bgf::GameEngine<char>>(b, std::array{ p1, p2 }, nullptr);
    }

    UpdateGameScreen(hwnd);
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_CREATE) {
        g_dict = LoadDict("dic.txt");
        g_bgBrush = CreateSolidBrush(RGB(15, 36, 72));
        g_btnBrush = CreateSolidBrush(RGB(33, 89, 173));
        g_activeBrush = CreateSolidBrush(RGB(14, 140, 217));

        g_titleFont = CreateFontA(28, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");
        g_btnFont = CreateFontA(18, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");
        g_cellFont = CreateFontA(26, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

        g_menuTitle = CreateWindowA("STATIC", "FCAI Board Games Menu", WS_VISIBLE | WS_CHILD | SS_CENTER,
            40, 20, 560, 40, hwnd, nullptr, nullptr, nullptr);
        SendMessageA(g_menuTitle, WM_SETFONT, (WPARAM)g_titleFont, TRUE);

        for (int i = 0; i < 12; ++i) {
            int row = i / 2;
            int col = i % 2;
            g_menuBtns[i] = CreateWindowA("BUTTON", g_gameNames[i], WS_VISIBLE | WS_CHILD,
                55 + col * 275, 80 + row * 78, 250, 60,
                hwnd, (HMENU)(INT_PTR)(10 + i), nullptr, nullptr);
            SendMessageA(g_menuBtns[i], WM_SETFONT, (WPARAM)g_btnFont, TRUE);
        }

        g_setupTitle = CreateWindowA("STATIC", "Game Setup", WS_CHILD | SS_CENTER,
            60, 80, 520, 40, hwnd, nullptr, nullptr, nullptr);
        g_p1Label = CreateWindowA("STATIC", "Player 1 Name:", WS_CHILD,
            120, 145, 400, 26, hwnd, nullptr, nullptr, nullptr);
        g_p1Input = CreateWindowA("EDIT", "Player 1", WS_CHILD | WS_BORDER | ES_AUTOHSCROLL,
            120, 175, 400, 34, hwnd, nullptr, nullptr, nullptr);

        g_oppTypeLabel = CreateWindowA("STATIC", "Choose Opponent:", WS_CHILD,
            120, 230, 400, 26, hwnd, nullptr, nullptr, nullptr);
        g_typeHumanBtn = CreateWindowA("BUTTON", "Human", WS_CHILD,
            120, 265, 125, 44, hwnd, (HMENU)30, nullptr, nullptr);
        g_typeRandomBtn = CreateWindowA("BUTTON", "Random", WS_CHILD,
            257, 265, 125, 44, hwnd, (HMENU)31, nullptr, nullptr);
        g_typeAIBtn = CreateWindowA("BUTTON", "Smart AI", WS_CHILD,
            395, 265, 125, 44, hwnd, (HMENU)32, nullptr, nullptr);

        g_p2Label = CreateWindowA("STATIC", "Player 2 Name:", WS_CHILD,
            120, 330, 400, 26, hwnd, nullptr, nullptr, nullptr);
        g_p2Input = CreateWindowA("EDIT", "Player 2", WS_CHILD | WS_BORDER | ES_AUTOHSCROLL,
            120, 360, 400, 34, hwnd, nullptr, nullptr, nullptr);

        g_startPlayBtn = CreateWindowA("BUTTON", "Start Game", WS_CHILD,
            200, 430, 240, 52, hwnd, (HMENU)33, nullptr, nullptr);

        SendMessageA(g_setupTitle, WM_SETFONT, (WPARAM)g_titleFont, TRUE);
        SendMessageA(g_p1Label, WM_SETFONT, (WPARAM)g_btnFont, TRUE);
        SendMessageA(g_p1Input, WM_SETFONT, (WPARAM)g_btnFont, TRUE);
        SendMessageA(g_oppTypeLabel, WM_SETFONT, (WPARAM)g_btnFont, TRUE);
        SendMessageA(g_typeHumanBtn, WM_SETFONT, (WPARAM)g_btnFont, TRUE);
        SendMessageA(g_typeRandomBtn, WM_SETFONT, (WPARAM)g_btnFont, TRUE);
        SendMessageA(g_typeAIBtn, WM_SETFONT, (WPARAM)g_btnFont, TRUE);
        SendMessageA(g_p2Label, WM_SETFONT, (WPARAM)g_btnFont, TRUE);
        SendMessageA(g_p2Input, WM_SETFONT, (WPARAM)g_btnFont, TRUE);
        SendMessageA(g_startPlayBtn, WM_SETFONT, (WPARAM)g_btnFont, TRUE);

        g_backBtn = CreateWindowA("BUTTON", "< Menu", WS_CHILD,
            20, 15, 110, 38, hwnd, (HMENU)1, nullptr, nullptr);
        g_restartBtn = CreateWindowA("BUTTON", "Restart", WS_CHILD,
            505, 15, 115, 38, hwnd, (HMENU)2, nullptr, nullptr);
        SendMessageA(g_backBtn, WM_SETFONT, (WPARAM)g_btnFont, TRUE);
        SendMessageA(g_restartBtn, WM_SETFONT, (WPARAM)g_btnFont, TRUE);

        g_statusLabel = CreateWindowA("STATIC", "", WS_CHILD | SS_CENTER,
            20, 65, 600, 30, hwnd, nullptr, nullptr, nullptr);
        SendMessageA(g_statusLabel, WM_SETFONT, (WPARAM)g_btnFont, TRUE);

        g_helperLabel = CreateWindowA("STATIC", "", WS_CHILD | SS_CENTER,
            20, 520, 600, 26, hwnd, nullptr, nullptr, nullptr);
        SendMessageA(g_helperLabel, WM_SETFONT, (WPARAM)g_btnFont, TRUE);

        for (int r = 0; r < 6; ++r) {
            for (int c = 0; c < 7; ++c) {
                int id = 100 + r * 7 + c;
                g_cellBtns[r][c] = CreateWindowA("BUTTON", " ", WS_CHILD,
                    0, 0, 50, 50, hwnd, (HMENU)(INT_PTR)id, nullptr, nullptr);
                SendMessageA(g_cellBtns[r][c], WM_SETFONT, (WPARAM)g_cellFont, TRUE);
            }
        }

        for (int i = 0; i < 26; ++i) {
            int id = 200 + i;
            g_extraBtns[i] = CreateWindowA("BUTTON", "", WS_CHILD,
                0, 0, 40, 35, hwnd, (HMENU)(INT_PTR)id, nullptr, nullptr);
            SendMessageA(g_extraBtns[i], WM_SETFONT, (WPARAM)g_btnFont, TRUE);
        }

        ShowMainMenu();
        return 0;
    }

    if (msg == WM_CTLCOLORSTATIC) {
        HDC hdc = (HDC)wParam;
        SetTextColor(hdc, RGB(225, 240, 255));
        SetBkColor(hdc, RGB(15, 36, 72));
        return (INT_PTR)g_bgBrush;
    }

    if (msg == WM_COMMAND) {
        int id = LOWORD(wParam);

        if (id == 1) {
            ShowMainMenu();
            return 0;
        }
        if (id == 2 && g_currentGame != GAME_NONE) {
            LaunchConfiguredGame(hwnd);
            return 0;
        }
        if (id >= 10 && id <= 21) {
            ShowSetupScreen(id - 9);
            return 0;
        }
        if (id == 30 || id == 31 || id == 32) {
            g_opponentType = id - 30;
            RefreshSetupControls();
            return 0;
        }
        if (id == 33 && g_currentGame != GAME_NONE) {
            LaunchConfiguredGame(hwnd);
            return 0;
        }
        if (id >= 200 && id <= 225) {
            int idx = id - 200;
            if (g_currentGame == GAME_SUS) g_selectedChar = (idx == 0) ? 'S' : 'U';
            else if (g_currentGame == GAME_NUMERICAL) g_selectedNum = idx + 1;
            else if (g_currentGame == GAME_WORD) g_selectedChar = (char)('A' + idx);
            UpdateGameScreen(hwnd);
            return 0;
        }
        if (id >= 100 && id < 142 && g_screen == SCREEN_GAME && g_currentGame != GAME_NONE) {
            int r = (id - 100) / 7;
            int c = (id - 100) % 7;

            if (g_currentGame == GAME_NUMERICAL && g_intEngine) {
                if (g_intEngine->submit_move(bgf::Move<int>(r, c, g_selectedNum))) {
                    g_intEngine->step_ai();
                    UpdateGameScreen(hwnd);
                }
                return 0;
            }

            if (!g_charEngine) return 0;
            char sym = g_charEngine->get_current_player().get_symbol();

            if (g_currentGame == GAME_4X4) {
                char cell = g_charEngine->get_board().get_cell(r, c);
                if (cell == sym) {
                    g_selFromR = r;
                    g_selFromC = c;
                    UpdateGameScreen(hwnd);
                } else if (g_selFromR != -1) {
                    if (g_charEngine->submit_move(bgf::Move<char>(r, c, sym, g_selFromR, g_selFromC))) {
                        g_selFromR = -1;
                        g_selFromC = -1;
                        g_charEngine->step_ai();
                    }
                    UpdateGameScreen(hwnd);
                }
                return 0;
            }

            char moveSym = sym;
            if (g_currentGame == GAME_SUS || g_currentGame == GAME_WORD) {
                moveSym = g_selectedChar;
            }
            if (const auto* sb = dynamic_cast<const SUSBoard*>(&g_charEngine->get_board())) {
                if (sb->get_current_letter()) moveSym = sb->get_current_letter();
            }

            if (g_charEngine->submit_move(bgf::Move<char>(r, c, moveSym))) {
                g_charEngine->step_ai();
                UpdateGameScreen(hwnd);
            }
            return 0;
        }
    }

    if (msg == WM_DESTROY) {
        DeleteObject(g_bgBrush);
        DeleteObject(g_btnBrush);
        DeleteObject(g_activeBrush);
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    WNDCLASSA wc = {};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = "FCAIBoardGamesWindow";
    wc.hbrBackground = CreateSolidBrush(RGB(15, 36, 72));
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    RegisterClassA(&wc);

    HWND hwnd = CreateWindowA("FCAIBoardGamesWindow", "FCAI Board Games Menu",
        WS_OVERLAPPEDWINDOW & ~WS_THICKFRAME & ~WS_MAXIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 655, 680,
        nullptr, nullptr, hInstance, nullptr);

    ShowWindow(hwnd, nCmdShow);

    MSG msg;
    while (GetMessageA(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    return 0;
}
