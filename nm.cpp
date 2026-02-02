#include <ncurses.h>
#include <vector>
#include <string>
#include <random>
#include <time.h>

/*
todo 
 consider data structure
 <Map< Pair<int row, int col>, bool> >
*/

//difficulty100:  10x10
//difficulty400:  20x20
//difficulty2500: 50x50

enum { NS_PER_SECOND = 1000000000 };
enum Difficulty { difficulty100, difficulty400, difficulty2500 };

class Tile {
public:
    Tile();
    Tile(int row, int col, bool containsMine, std::string displayStr);

    bool containsMine;
    bool isFlagged;
    int row;
    int col;
    std::string displayStr;

    std::string getDisplayStr();
    void setDisplayStr(std::string displayStr);

    void becomeSwept(int minesInNeighborhood);
};

Tile::Tile() {
    this->row = -1;
    this->col = -1;
    this->containsMine = false;
    this->displayStr = "#";
    this->isFlagged = false;
}
Tile::Tile(int row, int col, bool containsMine, std::string displayStr) {
    this->isFlagged = false;
    this->row = row;
    this->col = col;
    this->containsMine = containsMine;
    this->displayStr = displayStr;
}

std::string Tile::getDisplayStr() {
    if (this->isFlagged) {
        return "F";
    }
    return this->displayStr;
}

void Tile::becomeSwept(int minesInNeighborhood) {
    if (this->isFlagged) {
        return;
    }

    if (this->containsMine) {
        this->displayStr = "!";
    }
    else {
        this->displayStr = " "; 
        switch(minesInNeighborhood) {
            case 0:
                this->displayStr = " "; 
            break;
            case 1:
                this->displayStr = "1"; 
            break;
            case 2:
                this->displayStr = "2"; 
            break;
            case 3:
                this->displayStr = "3"; 
            break;
            case 4:
                this->displayStr = "4"; 
            break;
            case 5:
                this->displayStr = "5"; 
            break;
            case 6:
                this->displayStr = "6"; 
            break;
            case 7:
                this->displayStr = "7"; 
            break;
            case 8:
                this->displayStr = "8"; 
            break;
            default:
                this->displayStr = "&"; 
            break;
        }
    }
}


class Game {
public:
    Game();
    ~Game();
    bool isOver;
    bool done;
    Difficulty difficulty;
    int boardRows;
    int boardCols;
    int curRow;
    int curCol;
    int tilesRemaining;
    int currentSeconds;
    int numberOfMines;

    void selectDifficulty();
    void setBoardRowsCols();
    int minesFromDifficulty();
    void createBoard();
    void destroyBoard();
    void restartBoard();
    bool fieldIsRevealed();

    void decrementCurCol();
    void incrementCurRow();
    void decrementCurRow();
    void incrementCurCol();
    int minesInNeighborhood(Tile*);
    void flagCurTile();
    void sweepCurTile();
    void placeMines();
    void drawBoard();
    Tile* getTile(int row, int col);
    Tile* randomUnminedTile();
    void displayEndOptions();
    void alertDeath();
    void alertWin();
    void displayTime();
    void displayTilesRemaining();
    void subtractTimes(struct timespec subtrahend, struct timespec minuend, struct timespec* difference);

    struct timespec startTime, currentTime, timeDelta;
    std::vector<Tile*> tiles;
    WINDOW* fieldWindow;
    WINDOW* msgWindow;
    WINDOW* tilesRemWindow;
};

Game::Game(){
    difficulty = difficulty100;
}

void Game::selectDifficulty() {
    wclear(this->msgWindow);
    wclear(this->tilesRemWindow);
    wrefresh(this->msgWindow);
    wrefresh(this->tilesRemWindow);

    mvwprintw(msgWindow, 0, 0, "Select Board Size");
    mvwprintw(msgWindow, 1, 0, "a: 10x10");
    mvwprintw(msgWindow, 2, 0, "b: 20x20");
    mvwprintw(msgWindow, 3, 0, "c: 50x50.");
    mvwprintw(msgWindow, 4, 0, "q: exit.");
    wrefresh(this->msgWindow);

    bool ack = false;
    while (!ack) {
        int ch = getch();
        switch(ch) {
            case KEY_F(6):
                this->done = true;
                ack = true;
            break;

            case 'q':
                this->done = true;
                ack = true;
            break;

            case 'a':
                this->difficulty = difficulty100;
                ack = true;
            break;

            case 'b':
                this->difficulty = difficulty400;
                ack = true;
            break;

            case 'c':
                this->difficulty = difficulty2500;
                ack = true;
            break;

            default:
            break;
        }
    }
    wclear(this->msgWindow);
    wrefresh(this->msgWindow);
}

void Game::setBoardRowsCols() {
    switch(this->difficulty) {
        case difficulty100:
            this->boardRows = 10;
            this->boardCols = 10;
        break;
        case difficulty400:
            this->boardRows = 20;
            this->boardCols = 20;
        break;
        case difficulty2500:
            this->boardRows = 50;
            this->boardCols = 50;
        break;
        default:
            this->boardRows = 10;
            this->boardCols = 10;
        break;
    }
}

int Game::minesFromDifficulty() {
    int mines = 0;

    switch(this->difficulty) {
        case difficulty100:
            mines = 10;
        break;
        case difficulty400:
            mines = 20;
        break;
        case difficulty2500:
            mines = 50;
        break;
        default:
            mines = 10;
        break;
    }

    return mines;
}

void Game::createBoard() {
    this->isOver = false;
    this->done = false;
    this->setBoardRowsCols();
    this->curRow = 0;
    this->curCol = 0;
    this->numberOfMines = this->minesFromDifficulty();

    this->tilesRemaining = (this->boardRows * this->boardCols) - this->numberOfMines;

    for (int i = 0; i < this->boardRows; i++) {
        for (int j = 0 ; j < this->boardCols; j++) {
            this->tiles.push_back(new Tile(i, j, false, "#"));
        }
    }
    this->placeMines();
}

void Game::destroyBoard() {
    for (std::vector<Tile*>::iterator it = this->tiles.end(); it >= this->tiles.begin(); it--) {
        delete((*it));
    }
    this->tiles.clear();
}

Game::~Game(){
}

Tile* Game::randomUnminedTile() {
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> rows(0, boardRows-1);
    std::uniform_int_distribution<> cols(0, boardCols-1);

    bool seekingMinelessSpace = true;

    Tile* tile = (Tile*) NULL;

    while (seekingMinelessSpace) {
        int row = rows(gen);
        int col = cols(gen);

        tile = this->getTile(row,col);
        seekingMinelessSpace = tile->containsMine;
    }

    return tile;
}

void Game::restartBoard() {
    wclear(this->fieldWindow);
    wclear(this->msgWindow);
    wclear(this->tilesRemWindow);
    wrefresh(this->fieldWindow);
    wrefresh(this->msgWindow);
    wrefresh(this->tilesRemWindow);
    this->destroyBoard();
    this->createBoard();
    this->displayTilesRemaining();
    this->drawBoard();
    wmove(this->fieldWindow, this->curRow, this->curCol);
    this->currentSeconds = 0;
    clock_gettime(CLOCK_REALTIME, &startTime);
    clock_gettime(CLOCK_REALTIME, &currentTime);
}

void Game::displayEndOptions() {
    mvwprintw(msgWindow, 2, 0, "r: restart");
    mvwprintw(msgWindow, 3, 0, "t: select different field");
    mvwprintw(msgWindow, 4, 0, "q: quit.");
    wrefresh(this->msgWindow);

    bool ack = false;
    while (!ack) {
        int ch = getch();
        switch(ch) {
            case KEY_F(6):
                this->done = true;
                ack = true;
            break;

            case 'q':
                this->done = true;
                ack = true;
            break;

            case 'r':
                this->restartBoard();
                ack = true;
            break;

            case 't':
                this->selectDifficulty();
                this->restartBoard();
                ack = true;
            break;

            default:
            break;
        }
    }
}

void Game::alertDeath() {
    mvwprintw(msgWindow, 0, 0, "You died.");
    displayEndOptions();
}

void Game::alertWin() {
    mvwprintw(msgWindow, 0, 0, "%s", "You win!!.");
    mvwprintw(msgWindow, 1, 0, "%d seconds", this->currentSeconds);
    displayEndOptions();
}

void Game::subtractTimes(struct timespec subtrahend, struct timespec minuend, struct timespec* difference) {
    difference->tv_nsec = minuend.tv_nsec - subtrahend.tv_nsec;
    difference->tv_sec  = minuend.tv_sec  - subtrahend.tv_sec;
    if (difference->tv_sec > 0 && difference->tv_nsec < 0) {
        difference->tv_nsec += NS_PER_SECOND;
        difference->tv_nsec--;
    } else if (difference->tv_nsec < 0 && difference->tv_nsec > 0) {
        difference->tv_nsec -= NS_PER_SECOND;
        difference->tv_sec++;
    }
}

void Game::displayTime() {
    clock_gettime(CLOCK_REALTIME, &currentTime);
    this->currentSeconds = timeDelta.tv_sec;
    this->subtractTimes(startTime, currentTime, &timeDelta);

    if (this->currentSeconds < timeDelta.tv_sec) {
        mvwprintw(this->msgWindow, 0, 0, "%li", timeDelta.tv_sec );
        wrefresh(this->msgWindow);
        wmove(this->fieldWindow, this->curRow, this->curCol);
        wrefresh(this->fieldWindow);
    }
}

void Game::displayTilesRemaining() {
    wclear(this->tilesRemWindow);
    mvwprintw(this->tilesRemWindow, 0, 0, "%s", "Tiles Remaining:");
    mvwprintw(this->tilesRemWindow, 1, 0, "%i", this->tilesRemaining);
    wrefresh(this->tilesRemWindow);
    wmove(this->fieldWindow, this->curRow, this->curCol);
    wrefresh(this->fieldWindow);
}

void Game::placeMines() {
    int minesRemaining = this->numberOfMines; //TODO from-config

    while (minesRemaining > 0) {
        Tile* t = randomUnminedTile();
        t->containsMine = true;
        t->displayStr = "!";
        minesRemaining--;
    }
}

void Game::drawBoard() {
    for (int i = 0; i < tiles.size(); i++) {
        Tile* t = this->tiles.at(i);
        mvwprintw(this->fieldWindow, t->row, t->col, "%s", t->getDisplayStr().c_str());
    }
    wmove(this->fieldWindow, this->curRow, this->curCol);
    wrefresh(this->fieldWindow);
}

bool Game::fieldIsRevealed() {
    return this->tilesRemaining < 1;
}

void Game::decrementCurCol() {
    if (this->curCol > 0) {
        this->curCol--;
    }
}

void Game::incrementCurRow() {
    if (this->curRow < (this->boardRows-1)) {
        this->curRow++;
    }
}

void Game::decrementCurRow() { 
    if (this->curRow > 0) {
        this->curRow--;
    }
}

void Game::incrementCurCol() { 
    if (this->curCol < (this->boardCols-1)) {
        this->curCol++;
    }
}

Tile* Game::getTile(int row, int col) {
    std::vector<Tile*>::iterator it;
    for (it = this->tiles.begin(); it < this->tiles.end(); it++) {
        Tile* cur = *it;
        if (cur->row == row && cur->col == col) {
            return cur;
        }
    }

    return (Tile*) NULL;
}

int Game::minesInNeighborhood(Tile* probedTile) {
    int numMines = 0;
    std::vector<Tile*>::iterator it;
    for (it = this->tiles.begin(); it < this->tiles.end(); it++) {
        Tile* cur = *it;
        bool isNorthwest = (cur->row == (probedTile->row-1) && cur->col == (probedTile->col-1)) && cur->containsMine;
        bool isNorth     = (cur->row == (probedTile->row-1) && cur->col == (probedTile->col  )) && cur->containsMine;
        bool isNortheast = (cur->row == (probedTile->row-1) && cur->col == (probedTile->col+1)) && cur->containsMine;
        bool isWest      = (cur->row == (probedTile->row  ) && cur->col == (probedTile->col-1)) && cur->containsMine;
        bool isEast      = (cur->row == (probedTile->row  ) && cur->col == (probedTile->col+1)) && cur->containsMine;
        bool isSouthwest = (cur->row == (probedTile->row+1) && cur->col == (probedTile->col-1)) && cur->containsMine;
        bool isSouth     = (cur->row == (probedTile->row+1) && cur->col == (probedTile->col  )) && cur->containsMine;
        bool isSoutheast = (cur->row == (probedTile->row+1) && cur->col == (probedTile->col+1)) && cur->containsMine;

        bool inNeighborhood = (isNorthwest || isNorth || isNortheast || isWest || isEast || isSouthwest || isSouth || isSoutheast);

        if (inNeighborhood) {
            numMines++;
        }
    }

    return numMines;
}

void Game::flagCurTile() {
    int swrow, swcol;
    getyx(this->fieldWindow, swrow, swcol);

    Tile* curTile = this->getTile(swrow, swcol);
    
    if (curTile->getDisplayStr() == "#" || curTile->getDisplayStr() == "F" || curTile->getDisplayStr() == "!") {
        curTile->isFlagged = !(curTile->isFlagged);
    }
}

void Game::sweepCurTile() {
    int swrow, swcol;
    getyx(this->fieldWindow, swrow, swcol);

    Tile* curTile = this->getTile(swrow, swcol);

    bool blowup = curTile->containsMine && !(curTile->isFlagged);
    if (blowup) {
        this->isOver = true;
        return;
    }

    if (curTile->getDisplayStr() == "#") {
        this->tilesRemaining--;
    }
    curTile->becomeSwept(this->minesInNeighborhood(curTile));
}

int main() {
    initscr();
    cbreak();
    noecho();
    curs_set(1);
    keypad(stdscr, TRUE);
    nodelay(stdscr, TRUE);

    Game* game = new Game();

    game->fieldWindow = subwin(stdscr, 50, 50, 4, 0);
    game->msgWindow   = subwin(stdscr,  5, 32, 0, 20);
    game->tilesRemWindow = subwin(stdscr, 2, 32, 0, 0);

    //wborder(game->fieldWindow, '|', '|', '-', '-', '/', '\\', '\\', '/');

    game->selectDifficulty();

    game->createBoard();
    game->drawBoard();
    game->displayTilesRemaining();

    touchwin(stdscr);
    refresh();
    wmove(game->fieldWindow, game->curRow, game->curCol);
    wrefresh(game->fieldWindow);
    clock_gettime(CLOCK_REALTIME, &(game->startTime));
    clock_gettime(CLOCK_REALTIME, &(game->currentTime));

    while (!(game->done)) {
        int ch = getch();

        switch(ch) {
            case KEY_F(6):
                game->done = true;
            break;

            case 'q':
                game->done = true;
            break;

            case 'h':
                game->decrementCurCol();
            break;
            case 'j':
                game->incrementCurRow();
            break;
            case 'k':
                game->decrementCurRow();
            break;
            case 'l':
                game->incrementCurCol();
            break;
            case 'y':
                game->decrementCurRow();
                game->decrementCurCol();
            break;
            case 'u':
                game->decrementCurRow();
                game->incrementCurCol();
            break;
            case 'n':
                game->incrementCurRow();
                game->incrementCurCol();
            break;
            case 'b':
                game->incrementCurRow();
                game->decrementCurCol();
            break;

            case ' ':
                game->sweepCurTile();
                game->displayTilesRemaining();
            break;

            case 'f':
                game->flagCurTile();
            break;

            default:
            break;
        }

        if (game->fieldIsRevealed()) {
            game->alertWin();
            if (!(game->done)) {
                game->restartBoard();
            }
        }

        if (!(game->done)) {
            game->drawBoard();
            wmove(game->fieldWindow, game->curRow, game->curCol);
            wrefresh(game->fieldWindow);
            game->displayTime();

            if (game->isOver) {
                game->alertDeath();
            }
        }

        //refresh();
    } //done

    delwin(game->msgWindow);
    delwin(game->fieldWindow);
    delwin(game->tilesRemWindow);
    game->destroyBoard();
    delete(game);

    endwin();
    return 0;
}
