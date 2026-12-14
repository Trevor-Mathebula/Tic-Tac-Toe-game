// ============================================================================
//  ARCADE - one program: login system + Snake + Car Game + Tic Tac Toe
//
//  Flow: welcome/loading screen -> main menu -> create accounts / log in
//        (players.csv) -> game menu -> Snake | Car Game | Tic Tac Toe
//
//  Windows console program (uses <windows.h> and <conio.h>).
//  Build:  g++ -std=c++17 arcade_games.cpp -o arcade.exe
//  (or in Visual Studio: new C++ Console project, paste this file in)
// ============================================================================

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#include <windows.h>
#include <conio.h>

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iostream>
#include <limits>
#include <random>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

using namespace std;

const int roundMax = 10;
const string DB_FILE = "players.csv"; // columns: Name;Surname;Age;Gender;Password

//<--------------------------- console helpers --------------------------->//
// (Snake and Car Game each had their own copy; now there is only one.)

HANDLE console = GetStdHandle(STD_OUTPUT_HANDLE);

void gotoxy(int x, int y)
{
    COORD pos;
    pos.X = static_cast<SHORT>(x);
    pos.Y = static_cast<SHORT>(y);
    SetConsoleCursorPosition(console, pos);
}

// visible = false hides the blinking cursor (used inside the games)
void setcursor(bool visible, DWORD size = 20)
{
    if (size == 0) size = 20;
    CONSOLE_CURSOR_INFO info;
    info.bVisible = visible;
    info.dwSize = size;
    SetConsoleCursorInfo(console, &info);
}

void clearScreen() { system("cls"); }

// throw away any keys that are waiting in the keyboard buffer
void flushKeys()
{
    while (_kbhit()) _getch();
}

void pressAnyKey(const string& msg = "\nPress any key to continue...")
{
    cout << msg << flush;
    flushKeys();
    _getch();
}

//<------------------- string helpers (used by the login) ---------------->//

// Remove leading/trailing spaces, tabs and '\r' (Windows line endings)
string trim(const string& s)
{
    size_t start = s.find_first_not_of(" \t\r\n");
    if (start == string::npos) return "";
    size_t end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}

// Trim and convert to lower case so comparisons ignore case
string normalise(const string& s)
{
    string result = trim(s);
    transform(result.begin(), result.end(), result.begin(),
              [](unsigned char c) { return static_cast<char>(tolower(c)); });
    return result;
}

bool tryParseInt(const string& text, int& value)
{
    string t = trim(text);
    if (t.empty()) return false;
    size_t pos = 0;
    try
    {
        value = stoi(t, &pos);
    }
    catch (...)
    {
        return false;
    }
    return pos == t.size();
}

//<---------------------- safe keyboard input helpers -------------------->//
// FIX: the original used "cin >> number", which goes into an endless loop /
// breaks every later read when the user types letters. These read whole
// lines and re-ask until the answer is valid.

int readInt(const string& prompt, int lo, int hi)
{
    string line;
    int value = 0;
    while (true)
    {
        cout << prompt << flush;
        if (!getline(cin, line)) exit(0); // input closed
        if (tryParseInt(line, value) && value >= lo && value <= hi) return value;
        cout << "  Please enter a whole number from " << lo << " to " << hi << ".\n";
    }
}

// Non-empty text without ';' (a ';' would corrupt the CSV file)
string readText(const string& prompt)
{
    string line;
    while (true)
    {
        cout << prompt << flush;
        if (!getline(cin, line)) exit(0);
        line = trim(line);
        if (line.empty())
        {
            cout << "  This cannot be empty.\n";
            continue;
        }
        if (line.find(';') != string::npos)
        {
            cout << "  The character ';' is not allowed.\n";
            continue;
        }
        return line;
    }
}

// Returns 'M' or 'F'
char readGender(const string& prompt)
{
    while (true)
    {
        string g = normalise(readText(prompt));
        if (g == "m" || g == "male") return 'M';
        if (g == "f" || g == "female") return 'F';
        cout << "  Please enter m or f.\n";
    }
}

//<------------------------- class Person -------------------------------->//
class Person
{
protected:
    string name;
    string surname;
    int age;
    char gender;

public:
    Person();
    void setPerson(string, string, int, char);
    string getName();
    string getSurname();
    int getAge();
    string getGender();
};

Person::Person()
{
    name = "";
    surname = "";
    age = 0;
    gender = ' ';
}

void Person::setPerson(string nm, string sn, int ag, char gen)
{
    name = (nm.length() > 0) ? nm : "XXX";
    surname = (sn.length() > 0) ? sn : "XXX";
    age = (ag > 0) ? ag : 1;
    gender = (toupper(gen) == 'M' || toupper(gen) == 'F') ? static_cast<char>(toupper(gen)) : 'M';
}

string Person::getName() { return name; }
string Person::getSurname() { return surname; }
int Person::getAge() { return age; }
string Person::getGender() { return (gender == 'M') ? "Male" : "Female"; }

//<------------------------- class Player -------------------------------->//
class Player : public Person
{
private:
    string userName;
    int score[roundMax];
    int gamesPlayed;
    int numOpponents;
    int rank;
    int totalScore;
    void calcTotal();

public:
    Player();
    void setPlayer(string, string, int, char, string, int[], int, int, int);
    string getUserName();
    int getScore(int);
    int getGamesPlayed();
    int getNumOpponents();
    int getRank();
    int getTotal();
    string findBest();
};

Player::Player()
{
    userName = " ";
    for (int i = 0; i < roundMax; i++)
    {
        score[i] = 0;
    }
    gamesPlayed = 0;
    numOpponents = 0;
    rank = 0;
    totalScore = 0;
}

void Player::setPlayer(string nm, string sn, int ag, char gen, string un,
                       int sc[], int gp, int no, int rk)
{
    setPerson(nm, sn, ag, gen);
    userName = (un.length() > 0) ? un : "XXXX";
    for (int i = 0; i < roundMax; i++)
    {
        score[i] = sc[i];
    }
    gamesPlayed = gp;
    numOpponents = no;
    rank = rk;
    calcTotal();
}

string Player::getUserName() { return userName; }
int Player::getScore(int ind) { return (ind >= 0 && ind < roundMax) ? score[ind] : 0; }
int Player::getGamesPlayed() { return gamesPlayed; }
int Player::getNumOpponents() { return numOpponents; }
int Player::getRank() { return rank; }
int Player::getTotal() { return totalScore; }

void Player::calcTotal()
{
    int sum = 0;
    for (int i = 0; i < roundMax; i++)
    {
        sum += score[i];
    }
    totalScore = sum;
}

string Player::findBest()
{
    return (rank == 1) ? userName : "";
}

//<------------------------- player database ----------------------------->//

// One row of players.csv (kept separate from the Player class above)
struct PlayerRecord
{
    string name;
    string surname;
    string age;
    string gender;
    string password;
};

// Read every player from the CSV. Returns false if the file can't be opened.
bool loadPlayers(const string& csvPath, vector<PlayerRecord>& players)
{
    ifstream file(csvPath);
    if (!file.is_open()) return false;

    string line;
    getline(file, line); // skip the header row

    while (getline(file, line))
    {
        if (trim(line).empty()) continue; // skip blank lines

        stringstream ss(line);
        PlayerRecord p;
        getline(ss, p.name, ';');
        getline(ss, p.surname, ';');
        getline(ss, p.age, ';');
        getline(ss, p.gender, ';');
        getline(ss, p.password); // rest of the line

        p.name = trim(p.name);
        p.surname = trim(p.surname);
        p.age = trim(p.age);
        p.gender = trim(p.gender);
        p.password = trim(p.password);
        players.push_back(p);
    }
    return true;
}

// Same name + surname + age + gender = same person (login could not tell them apart)
bool isDuplicate(const vector<PlayerRecord>& players, const string& name,
                 const string& surname, int age, char gender)
{
    for (const PlayerRecord& p : players)
    {
        int storedAge = 0;
        if (normalise(p.name) == normalise(name) &&
            normalise(p.surname) == normalise(surname) &&
            tryParseInt(p.age, storedAge) && storedAge == age &&
            !p.gender.empty() && toupper(static_cast<unsigned char>(p.gender[0])) == gender)
        {
            return true;
        }
    }
    return false;
}

// Ask for new players' details and add them to the CSV (existing players are kept)
void createAccounts(const string& fname)
{
    vector<PlayerRecord> known;
    loadPlayers(fname, known); // fine if the file doesn't exist yet

    // write the header only when the file is new or empty
    bool needHeader;
    {
        ifstream check(fname);
        needHeader = !check.good() || check.peek() == EOF;
    }

    ofstream outfile(fname, ios::app);
    if (!outfile)
    {
        cout << fname << " could not be opened, database crashed" << endl;
        return;
    }
    if (needHeader)
    {
        outfile << "Name;Surname;Age;Gender;Password" << endl;
    }

    cout << "----------------------------------------------------------" << endl;
    cout << "                       GAME INFO" << endl;
    cout << "----------------------------------------------------------" << endl << endl;
    int numPlayers = readInt("Please enter the number of players (1-10): ", 1, 10);

    cout << endl;
    cout << "----------------------------------------------------------" << endl;
    cout << "                     PERSONAL INFO" << endl;
    cout << "----------------------------------------------------------" << endl << endl;

    for (int i = 0; i < numPlayers; i++)
    {
        cout << "--- Player " << (i + 1) << " of " << numPlayers << " ---" << endl;
        string name = readText("Please enter your name: ");
        string surname = readText("Please enter your surname: ");
        int age = readInt("Please enter your age: ", 1, 120);
        char gender = readGender("Please enter your gender m/f: ");
        string password = readText("Please create your own password: ");
        cout << endl;

        if (isDuplicate(known, name, surname, age, gender))
        {
            cout << "An account with these details already exists - not created.\n\n";
            continue;
        }

        outfile << name << ";" << surname << ";" << age << ";"
                << gender << ";" << password << endl;

        PlayerRecord rec;
        rec.name = name;
        rec.surname = surname;
        rec.age = to_string(age);
        rec.gender = string(1, gender);
        rec.password = password;
        known.push_back(rec);
    }
}

//<------------------------------- login --------------------------------->//
/*
Asks for name, surname, age and gender, finds the matching player in the
CSV, then asks for the password.
- name, surname, age and gender are NOT case sensitive
- password IS case sensitive
Returns true on success; the matched player is copied into loggedIn.
*/
bool authenticatePlayer(const string& csvPath, PlayerRecord& loggedIn, int maxAttempts = 3)
{
    vector<PlayerRecord> players;
    if (!loadPlayers(csvPath, players))
    {
        cout << "Could not find '" << csvPath << "'. Create an account first.\n";
        return false;
    }

    // 1. Collect the details
    string name = readText("Enter your name: ");
    string surname = readText("Enter your surname: ");
    int age = readInt("Enter your age: ", 1, 120);
    char gender = readGender("Enter your gender (m/f): ");

    // 2. Find the player (details are case-insensitive)
    const PlayerRecord* found = nullptr;
    for (const PlayerRecord& p : players)
    {
        int storedAge = 0;
        if (normalise(p.name) == normalise(name) &&
            normalise(p.surname) == normalise(surname) &&
            tryParseInt(p.age, storedAge) && storedAge == age &&
            !p.gender.empty() && toupper(static_cast<unsigned char>(p.gender[0])) == gender)
        {
            found = &p;
            break;
        }
    }

    if (found == nullptr)
    {
        cout << "Player not recognised.\n";
        return false;
    }

    // 3. Ask for the password (case sensitive, exact match)
    for (int attempt = 1; attempt <= maxAttempts; attempt++)
    {
        string password = readText("Enter your password: ");

        if (password == found->password)
        {
            cout << "Welcome back, " << found->name << " " << found->surname << "!\n";
            loggedIn = *found;
            return true;
        }

        int remaining = maxAttempts - attempt;
        if (remaining > 0)
            cout << "Wrong password. " << remaining << " attempt(s) left.\n";
    }

    cout << "Too many wrong attempts. Access denied.\n";
    return false;
}

//<------------------------- welcome / loading screen -------------------->//
// Loading bar moves in random bursts and takes 10 seconds in total.
void showWelcomeScreen()
{
    const int steps = 50;      // bar width / number of random steps
    const int totalMs = 10000; // total loading time: 10 seconds

    // random pause per step, scaled so the pauses add up to about 10 s
    mt19937 rng(random_device{}());
    uniform_real_distribution<double> dist(0.1, 1.0);
    vector<double> weights(steps);
    double sum = 0;
    for (double& w : weights)
    {
        w = dist(rng);
        sum += w;
    }

    setcursor(false);
    clearScreen();
    cout << "\n";
    cout << "   =====================================\n";
    cout << "   |                                   |\n";
    cout << "   |       WELCOME TO THE ARCADE       |\n";
    cout << "   |                                   |\n";
    cout << "   |   Snake  -  Car Game  -  Tic Tac  |\n";
    cout << "   |                                   |\n";
    cout << "   |           X | O | X               |\n";
    cout << "   |          ---+---+---              |\n";
    cout << "   |           O | X | O               |\n";
    cout << "   |          ---+---+---              |\n";
    cout << "   |           X | O | X               |\n";
    cout << "   |                                   |\n";
    cout << "   =====================================\n\n";
    cout << "   Loading...\n\n";

    for (int i = 0; i < steps; i++)
    {
        int pause = static_cast<int>(weights[i] / sum * totalMs);
        this_thread::sleep_for(chrono::milliseconds(pause));

        int filled = i + 1;
        cout << "\r   [";
        for (int j = 0; j < steps; j++)
            cout << (j < filled ? '#' : ' ');
        cout << "] " << filled * 100 / steps << "%" << flush;
    }

    setcursor(true);
    clearScreen();
}

// ============================================================================
//                                   SNAKE
// ============================================================================
namespace SnakeGame
{
// FIX: the original used a 120x30 playing field, which does not fit a default
// 80x25 console (writing the bottom-right cell scrolls the window).
const int FIELD_W = 78;
const int FIELD_H = 22;

class Point
{
private:
    int x;
    int y;

public:
    Point() { x = y = 10; }
    Point(int px, int py) : x(px), y(py) {}
    void SetPoint(int px, int py) { x = px; y = py; }
    int GetX() const { return x; }
    int GetY() const { return y; }
    void MoveUp() { y--; if (y < 0) y = FIELD_H - 1; }
    void MoveDown() { y++; if (y >= FIELD_H) y = 0; }
    void MoveLeft() { x--; if (x < 0) x = FIELD_W - 1; }
    void MoveRight() { x++; if (x >= FIELD_W) x = 0; }
    void Draw(char ch = 'O') const { gotoxy(x, y); cout << ch; }
    void Erase() const { gotoxy(x, y); cout << ' '; }
    bool IsEqual(const Point& p) const { return p.x == x && p.y == y; }
};

class Snake
{
private:
    // FIX: the original used a fixed array of 100 pointers: growing past 100
    // cells wrote outside the array, and restarting leaked memory. A vector
    // has neither problem. body[0] is the head.
    vector<Point> body;
    char dir;     // direction the player asked for
    char lastDir; // direction the snake actually moved last tick
    Point fruit;
    int score;

    bool OnSnake(const Point& p) const
    {
        for (const Point& c : body)
            if (c.IsEqual(p)) return true;
        return false;
    }

    void PlaceFruit()
    {
        if (static_cast<int>(body.size()) >= FIELD_W * FIELD_H) return; // board full
        do
        {
            fruit.SetPoint(rand() % FIELD_W, rand() % FIELD_H);
        } while (OnSnake(fruit));
    }

    void DrawFruit() const
    {
        SetConsoleTextAttribute(console, 12); // red
        fruit.Draw('#');
        SetConsoleTextAttribute(console, 7);
    }

    void DrawStatus() const
    {
        gotoxy(0, FIELD_H + 1);
        cout << "Score: " << score << "     (W/A/S/D = move, E or Esc = quit)   " << flush;
    }

public:
    Snake()
    {
        body.push_back(Point(20, 10));
        // FIX: dir/blink were never initialised in the original (random behaviour)
        dir = lastDir = 'd';
        score = 0;
        PlaceFruit();
    }

    int GetScore() const { return score; }

    void TurnUp()    { if (lastDir != 's') dir = 'w'; }
    void TurnDown()  { if (lastDir != 'w') dir = 's'; }
    void TurnLeft()  { if (lastDir != 'd') dir = 'a'; }
    void TurnRight() { if (lastDir != 'a') dir = 'd'; }

    // One game tick. Returns false when the snake has died.
    bool Step()
    {
        Point oldTail = body.back();

        // body follows the head
        for (size_t i = body.size() - 1; i > 0; i--)
            body[i] = body[i - 1];

        switch (dir)
        {
        case 'w': body[0].MoveUp(); break;
        case 's': body[0].MoveDown(); break;
        case 'a': body[0].MoveLeft(); break;
        case 'd': body[0].MoveRight(); break;
        }
        lastDir = dir;

        // hit itself?
        for (size_t i = 1; i < body.size(); i++)
            if (body[0].IsEqual(body[i])) return false;

        if (body[0].IsEqual(fruit))
        {
            body.push_back(oldTail); // grow: the tail stays where it was
            score++;
            PlaceFruit();
            DrawFruit();
            DrawStatus();
        }
        else
        {
            oldTail.Erase();
        }
        body[0].Draw('O');
        return true;
    }

    // Plays one round. Returns true if the snake died, false if the player quit.
    bool Run()
    {
        clearScreen();
        body[0].Draw('O');
        DrawFruit();
        DrawStatus();
        flushKeys();

        while (true)
        {
            if (_kbhit())
            {
                int ch = _getch();
                if (ch == 0 || ch == 224) // arrow/function key prefix: skip 2nd byte
                {
                    _getch();
                }
                else
                {
                    switch (tolower(ch))
                    {
                    case 'w': TurnUp(); break;
                    case 's': TurnDown(); break;
                    case 'a': TurnLeft(); break;
                    case 'd': TurnRight(); break;
                    case 'e':
                    case 27: return false; // quit
                    }
                }
            }
            if (!Step()) return true;
            Sleep(100);
        }
    }
};

void welcomeScreen()
{
    SetConsoleTextAttribute(console, 10);
    cout << R"ART(
              /^\/^\
            _|__|  O|
   \/     /~     \_/ \
    \____|__________/  \
           \_______      \
                   `\     \
                     |     |
                    /      /
                   /     /
                  /     /
                 /     /           _----_
                /     /         _-~      ~-_
               (     (       _-~    _--_    ~-_
                \     ~-____-~    _-~    ~-_    ~-_-~
                  ~-_           _-~          ~-_       _-~
                     ~--______-~                ~-___-~
)ART";
    SetConsoleTextAttribute(console, 7);
}

void play()
{
    setcursor(false);
    clearScreen();
    welcomeScreen();
    cout << "\n   Controls: W/A/S/D to steer, E or Esc to quit";
    pressAnyKey("\n\n   Press any key to start");

    while (true)
    {
        Snake snake;
        bool died = snake.Run();
        if (!died) break; // player quit

        clearScreen();
        cout << "\n   Game Over!   Your score: " << snake.GetScore() << "\n";
        cout << "\n   Press R to play again, any other key for the menu";
        flushKeys();
        int ch = _getch();
        if (ch != 'r' && ch != 'R') break;
    }

    SetConsoleTextAttribute(console, 7);
    setcursor(true);
}
} // namespace SnakeGame

// ============================================================================
//                                 CAR GAME
// ============================================================================
namespace CarGame
{
const int SCREEN_WIDTH = 90;
const int SCREEN_HEIGHT = 26;
const int WIN_WIDTH = 70;
const int CAR_ROW = 22; // top row of the player's car

int enemyY[2];
int enemyX[2];
bool enemyFlag[2];

// FIX: the original used a non-ASCII block character (not plain ASCII), which does not
// compile as a char constant and shows as garbage in many consoles.
const char car[4][5] = { " HH ",
                         "HHHH",
                         " HH ",
                         "HHHH" };

int carPos = WIN_WIDTH / 2;
int carScore = 0; // renamed from "score" so it can't clash with anything else

void drawBorder()
{
    for (int i = 0; i < SCREEN_HEIGHT; i++)
    {
        gotoxy(0, i);
        cout << string(17, '#');
        gotoxy(WIN_WIDTH - 16, i);
        cout << string(17, '#');
        gotoxy(SCREEN_WIDTH, i);
        cout << '#';
    }
}

void genEnemy(int ind)
{
    enemyX[ind] = 17 + rand() % 33;
}

// FIX: the original printed "" (nothing) on rows 0 and 2, so the enemy car
// was drawn as two lonely lines. Now all four rows are drawn.
void drawEnemy(int ind)
{
    if (!enemyFlag[ind]) return;
    gotoxy(enemyX[ind], enemyY[ind]);     cout << "****";
    gotoxy(enemyX[ind], enemyY[ind] + 1); cout << " ** ";
    gotoxy(enemyX[ind], enemyY[ind] + 2); cout << "****";
    gotoxy(enemyX[ind], enemyY[ind] + 3); cout << " ** ";
}

void eraseEnemy(int ind)
{
    if (!enemyFlag[ind]) return;
    for (int r = 0; r < 4; r++)
    {
        gotoxy(enemyX[ind], enemyY[ind] + r);
        cout << "    ";
    }
}

void resetEnemy(int ind)
{
    eraseEnemy(ind);
    enemyY[ind] = 1;
    genEnemy(ind);
}

void drawCar()
{
    for (int i = 0; i < 4; i++)
    {
        gotoxy(carPos, i + CAR_ROW);
        cout << car[i];
    }
}

void eraseCar()
{
    for (int i = 0; i < 4; i++)
    {
        gotoxy(carPos, i + CAR_ROW);
        cout << "    ";
    }
}

// FIX: the original only checked enemy 0 (the second enemy could drive straight
// through the player) and used an inexact overlap test. Both enemies are checked
// now with a proper rectangle-overlap test (cars are 4 wide, 4 tall).
bool collision()
{
    for (int k = 0; k < 2; k++)
    {
        if (!enemyFlag[k]) continue;
        bool verticalHit = (enemyY[k] + 3 >= CAR_ROW) && (enemyY[k] <= CAR_ROW + 3);
        bool horizontalHit = (enemyX[k] < carPos + 4) && (enemyX[k] + 4 > carPos);
        if (verticalHit && horizontalHit) return true;
    }
    return false;
}

void gameover()
{
    clearScreen();
    cout << endl;
    cout << "\t\t--------------------------" << endl;
    cout << "\t\t-------- Game Over -------" << endl;
    cout << "\t\t--------------------------" << endl << endl;
    cout << "\t\tYour score: " << carScore << endl << endl;
    cout << "\t\tPress any key to go back to menu.";
    flushKeys();
    _getch();
}

void updateScore()
{
    gotoxy(WIN_WIDTH + 7, 5);
    cout << "Score: " << carScore << "    ";
}

void instructions()
{
    clearScreen();
    cout << "Instructions";
    cout << "\n----------------";
    cout << "\n Avoid Cars by moving left or right. ";
    cout << "\n\n Press 'a' to move left";
    cout << "\n Press 'd' to move right";
    cout << "\n Press 'escape' to exit";
    pressAnyKey("\n\nPress any key to go back to menu");
}

void play()
{
    carPos = -1 + WIN_WIDTH / 2;
    carScore = 0;
    enemyFlag[0] = true;
    enemyFlag[1] = false;
    enemyY[0] = enemyY[1] = 1;

    clearScreen();
    drawBorder();
    updateScore();
    genEnemy(0);
    genEnemy(1);

    gotoxy(WIN_WIDTH + 7, 2); cout << "Car Game";
    gotoxy(WIN_WIDTH + 6, 4); cout << "----------";
    gotoxy(WIN_WIDTH + 6, 6); cout << "----------";
    gotoxy(WIN_WIDTH + 7, 12); cout << "Control ";
    gotoxy(WIN_WIDTH + 7, 13); cout << "-------- ";
    gotoxy(WIN_WIDTH + 2, 14); cout << " A Key - Left";
    gotoxy(WIN_WIDTH + 2, 15); cout << " D Key - Right";
    gotoxy(WIN_WIDTH + 2, 16); cout << " Esc   - Quit";

    gotoxy(18, 5); cout << "Press any key to start";
    flushKeys();
    _getch();
    gotoxy(18, 5); cout << "                      ";

    while (true)
    {
        if (_kbhit())
        {
            int ch = _getch();
            if (ch == 'a' || ch == 'A')
            {
                if (carPos > 18) carPos -= 4;
            }
            if (ch == 'd' || ch == 'D')
            {
                if (carPos < 50) carPos += 4;
            }
            if (ch == 27) break;
        }

        drawCar();
        drawEnemy(0);
        drawEnemy(1);
        if (collision())
        {
            gameover();
            return;
        }
        Sleep(50);
        eraseCar();
        eraseEnemy(0);
        eraseEnemy(1);

        // second enemy joins once the first is half-way down
        if (enemyY[0] == 10 && !enemyFlag[1]) enemyFlag[1] = true;

        if (enemyFlag[0]) enemyY[0] += 1;
        if (enemyFlag[1]) enemyY[1] += 1;

        if (enemyY[0] > SCREEN_HEIGHT - 4)
        {
            resetEnemy(0);
            carScore++;
            updateScore();
        }
        if (enemyY[1] > SCREEN_HEIGHT - 4)
        {
            resetEnemy(1);
            carScore++;
            updateScore();
        }
    }
}

// the original main() of the car game, now a function we can call from the arcade
void run()
{
    setcursor(false);
    bool running = true;
    while (running)
    {
        clearScreen();
        gotoxy(10, 5);  cout << " -------------------------- ";
        gotoxy(10, 6);  cout << " |        Car Game        | ";
        gotoxy(10, 7);  cout << " --------------------------";
        gotoxy(10, 9);  cout << "1. Start Game";
        gotoxy(10, 10); cout << "2. Instructions";
        gotoxy(10, 11); cout << "3. Back to arcade menu";
        gotoxy(10, 13); cout << "Select option: ";
        flushKeys();
        int op = _getche();

        if (op == '1') play();
        else if (op == '2') instructions();
        else if (op == '3') running = false;
    }
    setcursor(true);
}
} // namespace CarGame

// ============================================================================
//                               TIC TAC TOE
// ============================================================================
class TicTacToe
{
private:
    char board[3][3];
    char mark;
    int turn; // 1 = player 1 (O), 0 = player 2 (X)
    int won;  // 0 = running, 1 / 2 = that player won, 3 = draw
    int input;
    string player1;
    string player2;

public:
    TicTacToe(const string& p1, const string& p2) : player1(p1), player2(p2)
    {
        Reset();
    }

    int GetResult() { return won; }

    void Play()
    {
        for (int i = 0; i < 9; i++)
        {
            clearScreen();
            PrintBoard();

            Input();

            if (!AddMark())
            {
                cout << "That square is already taken - try again." << flush;
                Sleep(1000);
                i--;
                continue;
            }

            Result(i);
            if (won != 0) break;

            turn = !turn;
        }
    }

    void Result(int i)
    {
        if (Check())
        {
            clearScreen();
            PrintBoard();
            if (turn)
            {
                cout << endl << endl << "*** " << player1 << " - You Won! ***" << endl;
                won = 1;
            }
            else
            {
                cout << endl << endl << "*** " << player2 << " - You Won! ***" << endl;
                won = 2;
            }
            return;
        }
        if (i == 8)
        {
            clearScreen();
            PrintBoard();
            cout << endl << endl << "*** Match Draw ***" << endl;
            won = 3;
            return;
        }
        won = 0;
    }

    // FIX: the original accepted 0 as valid and went into an endless loop if
    // the user typed letters. Now only 1-9 is accepted.
    void Input()
    {
        string line;
        while (true)
        {
            if (!getline(cin, line)) exit(0);
            int v = 0;
            if (tryParseInt(line, v) && v >= 1 && v <= 9)
            {
                input = v;
                break;
            }
            cout << "Invalid input. Please enter a square from 1 to 9: " << flush;
        }
        mark = turn ? 'O' : 'X';
    }

    void PrintBoard()
    {
        cout << " " << board[0][0] << " | " << board[0][1] << " | " << board[0][2] << " " << endl;
        cout << "-----------" << endl;
        cout << " " << board[1][0] << " | " << board[1][1] << " | " << board[1][2] << " " << endl;
        cout << "-----------" << endl;
        cout << " " << board[2][0] << " | " << board[2][1] << " | " << board[2][2] << " " << endl;

        if (turn) cout << endl << "O - " << player1 << ": " << flush;
        else      cout << endl << "X - " << player2 << ": " << flush;
    }

    // FIX: the original had no "return" at the end, which is undefined behaviour
    int AddMark()
    {
        int row = (input - 1) / 3;
        int col = (input - 1) % 3;
        if (board[row][col] != 'O' && board[row][col] != 'X')
        {
            board[row][col] = mark;
            return 1;
        }
        return 0;
    }

    // FIX: the original returned nothing when there was no winning line
    int Check()
    {
        // rows and columns
        for (int k = 0; k < 3; k++)
        {
            if (board[k][0] == mark && board[k][1] == mark && board[k][2] == mark) return 1;
            if (board[0][k] == mark && board[1][k] == mark && board[2][k] == mark) return 1;
        }
        // diagonals
        if (board[0][0] == mark && board[1][1] == mark && board[2][2] == mark) return 1;
        if (board[0][2] == mark && board[1][1] == mark && board[2][0] == mark) return 1;
        return 0;
    }

    void Reset()
    {
        board[0][0] = '1'; board[0][1] = '2'; board[0][2] = '3';
        board[1][0] = '4'; board[1][1] = '5'; board[1][2] = '6';
        board[2][0] = '7'; board[2][1] = '8'; board[2][2] = '9';
        turn = 1;
        mark = 'O';
        won = 0;
        input = 0;
    }
};

void playTicTacToe(const string& playerName)
{
    TicTacToe t(playerName, "Player 2");
    while (true)
    {
        t.Play();
        t.Reset();

        string again;
        cout << endl << "Do you want to play again (Y/N): " << flush;
        if (!getline(cin, again)) exit(0);
        again = normalise(again);
        if (again != "y" && again != "yes") break;
    }
}

// ============================================================================
//                               MENUS / MAIN
// ============================================================================

// shown after a successful login
void gameMenu(const PlayerRecord& player)
{
    while (true)
    {
        clearScreen();
        cout << "==============================\n";
        cout << "   ARCADE  -  " << player.name << " " << player.surname << "\n";
        cout << "==============================\n\n";
        cout << "1. Snake\n";
        cout << "2. Car Game\n";
        cout << "3. Tic Tac Toe (2 players)\n";
        cout << "4. Log out\n\n";

        int choice = readInt("Choose: ", 1, 4);
        if (choice == 1) SnakeGame::play();
        else if (choice == 2) CarGame::run();
        else if (choice == 3) playTicTacToe(player.name);
        else break;
    }
}

int main()
{
    srand(static_cast<unsigned>(time(nullptr)));

    showWelcomeScreen();

    while (true)
    {
        clearScreen();
        cout << "==============================\n";
        cout << "          MAIN MENU\n";
        cout << "==============================\n\n";
        cout << "1. Create account(s)\n";
        cout << "2. Log in\n";
        cout << "3. Quit\n\n";

        int choice = readInt("Choose: ", 1, 3);
        clearScreen();

        if (choice == 1)
        {
            createAccounts(DB_FILE);
            cout << "Accounts saved. You can now log in.\n";
            pressAnyKey();
        }
        else if (choice == 2)
        {
            PlayerRecord player;
            if (authenticatePlayer(DB_FILE, player))
            {
                cout << "Login successful.\n";
                pressAnyKey();
                gameMenu(player);
            }
            else
            {
                cout << "Login failed.\n";
                pressAnyKey();
            }
        }
        else
        {
            break;
        }
    }

    cout << "Thanks for playing. Goodbye!\n";
    return 0;
}

/*
To do (from the original Main_code):
 1. store login data in the spreadsheet (players.csv) - done
 2. game recognises the player - done
 3. password checker - done
 4. search the database for a player - done
 5. allow many players to use the game - done (create several accounts at once)
 6. detect duplicate accounts - done
 7. use time in the game
 8. rank players against each other
 9. build the tic tac toe game itself - done
10. count the opponents a player has faced
11. calculate a player's win ratio
12. user friendly GUI
*/
