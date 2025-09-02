/* Brandon Gallagher
*  IT-312 Software Development
*  Southern New Hampshire University
*  08/14/2025
* 
*  This program creates and runs an LCR game (Left, Center, Right) and the goal of this game is to 
*  be the last player with any chips in hand. This project took some time to work out and cracking how
*  to get random numbers generated in the best way and reading files in with fstream stumped me the hardest. 
*  I had some issues with validating user input and remembering to catch errors if there were unexpected entries.
*  The game should be working correctly though and its so nice to finally see it output correctly!
*/

#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <array>
#include <random>
#include <algorithm>
#include <cctype>
#include <sstream>

// Utility: trim and split for string manipulation
static inline std::string trim(const std::string& s) 
{
    size_t start = 0, end = s.size();
    while (start < end && std::isspace(static_cast<unsigned char>(s[start]))) ++start;
    while (end > start && std::isspace(static_cast<unsigned char>(s[end - 1]))) --end;
    return s.substr(start, end - start);
}

// This vector will take the users names separated by commas and store them in the vector
// trimmed down for easy access
static std::vector<std::string> splitCSV(const std::string& line) 
{
    std::vector<std::string> out;
    std::stringstream ss(line);
    std::string item;
    while (std::getline(ss, item, ',')) 
    {
        out.push_back(trim(item));
    }
    return out;
}

// This block will read the text file for the LCR game rules but if for any reason
// The file cant be found or accessed I entered simplified game rules so its still playable
static std::string readWholeFile(const std::string& path) 
{
    std::ifstream in(path);
    if (!in) 
    {
        return "Rules file not found. Proceeding with default LCR rules.\n"
               "1 = Left, 2 = Right, 3 = Center, 4 - 6 = Keep. Start with 3 chips.\n";
    }
    std::ostringstream buffer;
    buffer << in.rdbuf();
    return buffer.str();
}

// Player class 
class Player 
{
public:
    explicit Player(std::string name, int chips = 3)
        : name_(std::move(name)), chips_(chips) 
    {
    }

    const std::string& name() const { return name_; }
    int chips() const { return chips_; }
    void addChip() { ++chips_; }
    bool removeChipIfPossible() { if (chips_ > 0) { --chips_; return true; } return false; }
    bool hasChips() const { return chips_ > 0; }

private:
    std::string name_;
    int chips_;
};

//LCR Game class 
class LCRGame 
{
public:
    LCRGame(const std::vector<std::string>& names, int startingChips = 3)
        : center_(0) 
    {
        players_.reserve(names.size());
        for (const auto& n : names) 
        {
            players_.emplace_back(n, startingChips);
        }
        // For my random number generator I decided to use the Mersenne Twister for its speed and
        // range of numbers. This line seeds it for variability
        std::random_device rd;
        rng_.seed(rd());
        die_ = std::uniform_int_distribution<int>(1, 6);
    }

    // This block is the main game loop and loops unitl only one player has chips
    void play() {
        std::cout << "\n--- Game Start ---\n";
        size_t turn = 0;
        while (countPlayersWithChips() > 1) 
        {
            takeTurn(turn);
            turn = (turn + 1) % players_.size();
        }
        size_t w = winnerIndex();
        std::cout << "\n*** Winner: " << players_[w].name()
            << " with " << players_[w].chips() << " chip(s)! ***\n";
        std::cout << "Center pot: " << center_ << " chip(s).\n";
    }

private:
    // Private members:
    std::vector<Player> players_; // My vector of players
    int center_;                  // The number of chips in the center
    std::mt19937 rng_;            // The Mersenne Twister, my random number generator
    std::uniform_int_distribution<int> die_; // The distribution of die faces

    size_t nextIndex(size_t i) const { return (i + 1) % players_.size(); }
    size_t prevIndex(size_t i) const { return (i + players_.size() - 1) % players_.size(); }

    int countPlayersWithChips() const 
    {
        int c = 0;
        for (const auto& p : players_) if (p.chips() > 0) ++c;
        return c;
    }

    size_t winnerIndex() const 
    {
        for (size_t i = 0; i < players_.size(); ++i) 
        {
            if (players_[i].chips() > 0) return i;
        }
        return 0; 
    }

    std::array<int, 3> rollDiceFor(const Player& p) 
    {
        std::array<int, 3> rolls{ 0, 0, 0 };
        int diceToRoll = std::min(3, p.chips());
        for (int i = 0; i < diceToRoll; ++i) 
        {
            rolls[i] = die_(rng_);
        }
        return rolls;
    }

    // This is my block for each player turn.
    // If a player has 0 chips they skip.
    // Otherwise the dice are rolled and results printed after each roll to see
    // the chip change.
    void takeTurn(size_t i) {
        Player& current = players_[i];

        if (!current.hasChips()) 
        {
            std::cout << players_[i].name() << " has 0 chips and skips their turn.\n";
            return;
        }

        auto rolls = rollDiceFor(current);
        int diceCount = std::min(3, current.chips()); // Recompute in case chips changed 
        std::cout << "\n" << current.name() << "'s turn (" << current.chips() << " chip"
            << (current.chips() == 1 ? "" : "s") << "): rolling " << diceCount << " dice...\n";

        // We must decide transfers using original chips count. We’ll process up to 3 nonzero rolls.
        for (int r : rolls) 
        {
            if (r == 0) break; // Fewer than 3 dice
            switch (r) 
            {
            case 1: 
            { // Left
                bool removed = current.removeChipIfPossible();
                if (removed) 
                {
                    size_t leftIdx = prevIndex(i);
                    players_[leftIdx].addChip();
                    std::cout << "Rolled 1 -> LEFT: " << current.name()
                        << " gives 1 chip to " << players_[leftIdx].name() << "\n";
                }
                break;
            }
            case 2: 
            { // Right
                bool removed = current.removeChipIfPossible();
                if (removed) 
                {
                    size_t rightIdx = nextIndex(i);
                    players_[rightIdx].addChip();
                    std::cout << "Rolled 2 -> RIGHT: " << current.name()
                        << " gives 1 chip to " << players_[rightIdx].name() << "\n";
                }
                break;
            }
            case 3: 
            { // Center
                bool removed = current.removeChipIfPossible();
                if (removed) 
                {
                    ++center_;
                    std::cout << "Rolled 3 -> CENTER: " << current.name()
                        << " puts 1 chip in the center (now " << center_ << ")\n";
                }
                break;
            }
            default: // 4 – 6 keep
                std::cout << "Rolled " << r << " -> KEEP (*).\n";
                break;
            }
        }

        // Show table after turn
        std::cout << "Status:";
        for (const auto& p : players_) 
        {
            std::cout << " [" << p.name() << ": " << p.chips() << "]";
        }
        std::cout << " | Center: " << center_ << "\n";
    }
};

int main() 
{
    // 1) Show rules from file
    std::string rules = readWholeFile("LCR Rules.txt");
    std::cout << "--- LCR Rules ---\n" << rules << "\n";

    // 2) Read number of players 
    int playerCount = 0;
    while (true) 
    {
        std::cout << "Enter number of players (3 or more): ";
        if (std::cin >> playerCount && playerCount >= 3) break;
        std::cout << "Please enter a valid integer >= 3.\n";
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n'); // Flush newline

    // 3) Optional names for the players to enter
    std::cout << "Enter " << playerCount
        << " player names separated by commas (or press Enter to auto-generate):\n> ";
    std::string nameLine;
    std::getline(std::cin, nameLine);
    auto names = splitCSV(nameLine);

    if (static_cast<int>(names.size()) != playerCount) 
    {
        names.clear();
        for (int i = 1; i <= playerCount; ++i)
        {
            names.push_back("Player " + std::to_string(i));
        }
        std::cout << "Using default names: ";
        for (int i = 0; i < playerCount; ++i)
        {
            std::cout << names[i] << (i + 1 == playerCount ? "\n" : ", ");
        }
    }

    // 4) Create and run the game
    LCRGame game(names, /*startingChips=*/3);
    game.play();

    return 0;
}
