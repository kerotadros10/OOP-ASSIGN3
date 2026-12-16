#include <iostream>
#include <fstream>
#include <memory>
#include <string>
#include <unordered_set>
#include <limits>
#include <cctype>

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

using namespace std;

template <typename T>
void start_game(shared_ptr<bgf::Board<T>> board, shared_ptr<bgf::UI<T>> ui) {
    auto players = ui->setup_players();
    bgf::GameEngine<T> game(board, players, ui);
    game.run();
}

shared_ptr<const unordered_set<string>> load_dict(const string& path) {
    auto dict = make_shared<unordered_set<string>>();
    ifstream fin(path);
    string w;

    if (fin.is_open()) {
        while (fin >> w) {
            if (w.size() == 3) {
                for (char& c : w) {
                    c = static_cast<char>(toupper(static_cast<unsigned char>(c)));
                }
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

int main() {
    auto dict = load_dict("dic.txt");
    int choice = -1;

    while (true) {
        cout << "\n--- Board Games Menu ---\n"
             << "1. SUS Game\n"
             << "2. Four-in-a-Row\n"
             << "3. 5x5 Tic-Tac-Toe\n"
             << "4. Word Tic-Tac-Toe\n"
             << "5. Misere Tic-Tac-Toe\n"
             << "6. Diamond Tic-Tac-Toe\n"
             << "7. 4x4 Tic-Tac-Toe\n"
             << "8. Pyramid Tic-Tac-Toe\n"
             << "9. Numerical Tic-Tac-Toe\n"
             << "10. Obstacles Tic-Tac-Toe\n"
             << "11. Memory Tic-Tac-Toe\n"
             << "12. Classic XO (3x3)\n"
             << "0. Exit\n"
             << "Enter choice: ";

        if (!(cin >> choice)) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Invalid input, try again.\n";
            continue;
        }

        if (choice == 0) {
            break;
        }

        switch (choice) {
            case 1:
                start_game<char>(make_shared<SUSBoard>(), make_shared<SUSConsoleUI>());
                break;
            case 2:
                start_game<char>(make_shared<FourInARowBoard>(), make_shared<FourInARowConsoleUI>());
                break;
            case 3:
                start_game<char>(make_shared<FiveByFiveBoard>(), make_shared<FiveByFiveConsoleUI>());
                break;
            case 4:
                start_game<char>(make_shared<WordBoard>(dict), make_shared<WordConsoleUI>(dict));
                break;
            case 5:
                start_game<char>(make_shared<MisereBoard>(), make_shared<MisereUI>());
                break;
            case 6:
                 start_game<char>(make_shared<DiamondBoard>(), make_shared<DiamondUI>());
                break;
            case 7:
                start_game<char>(make_shared<FourByFourBoard>(), make_shared<FourByFourConsoleUI>());
                break;
            case 8:
                start_game<char>(make_shared<PyramidBoard>(), make_shared<PyramidConsoleUI>());
                break;
            case 9:
                start_game<int>(make_shared<NumericalBoard>(), make_shared<NumericalUI>());
                break;
            case 10:
                start_game<char>(make_shared<ObstaclesBoard>(), make_shared<ObstaclesConsoleUI>());
                break;
            case 11:
                start_game<char>(make_shared<MemoryBoard>(), make_shared<MemoryConsoleUI>());
                break;
            case 12:
                start_game<char>(make_shared<XOBoard>(), make_shared<XOConsoleUI>());
                break;
            default:
                cout << "Invalid choice, please enter 0-12.\n";
                break;
        }
    }

    return 0;
}
