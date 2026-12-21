#include <SFML/Network.hpp>
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Window/VideoMode.hpp>
#include <SFML/Graphics.hpp>
#include <cmath>
#include "Network.h"

#define INITIAL_BOARD_OFFSET_X 600.f
#define BOARD_LENGTH 600.f
#define CELL_LENGTH 60.f
#define INITIAL_BOARD_OFFSET_Y 150.f
#define BATTLESHIP_BOARD_OFFSET 160.f
#define BATTLESHIP_TRACKING_BOARD_OFFSET 1160.f
#define SHIP_OFFSET_NOT_AVAILABLE (-1.0f)

sf::RenderWindow window(sf::VideoMode({1920, 1080}),
    "Battleship", sf::Style::Titlebar | sf::Style::Close);
sf::Font font("AsapSharp.ttf");
sf::Color customWhite(255, 255, 255, 180);
sf::Color shipGreen(0, 255, 0, 150), shipRed(255, 0, 0, 150);
sf::Color sunkShipColor(80, 75, 0, 255);
class Ship {
public:
    int length, row, col, cellsHit;
    bool isVertical, isDragged = false, isPlaced = false, sunkReported = false;
    sf::Vector2f dragOffset;
};
class HitMark {
public:
    sf::RectangleShape xShape[2];
    HitMark() {
        xShape[0].setSize({std::sqrt(2.f * CELL_LENGTH * CELL_LENGTH), 5.f});
        xShape[0].setFillColor(sf::Color::Magenta);
        xShape[0].setRotation(sf::degrees(45));
        xShape[1].setSize({std::sqrt(2.f * CELL_LENGTH * CELL_LENGTH), 5.f});
        xShape[1].setFillColor(sf::Color::Magenta);
        xShape[1].setOrigin({std::sqrt(2.f * CELL_LENGTH * CELL_LENGTH), 0.f});
        xShape[1].setRotation(sf::degrees(315));
    }
};
class Player {
public:
    Ship ships[5] = {
        {5, 0, 0, 0, true},
        {4, 0, 0, 0, true},
        {3, 0, 0, 0, true},
        {2, 0, 0, 0, true},
        {1, 0, 0, 0, true}
    };
    sf::RectangleShape board[10][10], trackingBoard[10][10], shipShapes[5];
    bool cellAttacked[10][10] = {false}; // tracks all attacked cells (not just hits)

    std::vector<std::vector<std::pair<int, int>>> shipLocations;

    std::vector<HitMark> trackingHitMarkLocations;
    std::vector<HitMark> hitMarkLocations;
    std::vector<HitMark> gameOverHitMarkLocations;

    std::string myName, opponentName;
    int hitCount = 0;
    bool myTurn = false, awaitingResult = false;
    bool isReady = false, opponentIsReady = false;
    bool playAgain = false, opponentPlayAgain = false;
    bool readyButtonClicked = false;
};
class UI {
public:
    sf::Text connectionErrorText{font}; sf::Text ip{font};
    sf::Text playerIsReadyText{font}; sf::Text coordinatesCol{font};
    sf::Text coordinatesRow{font}; sf::Text attackFeedback{font};
    sf::Text shipSunk{font}; sf::Text gameOverText{font};
    sf::Text rematchAttemptText{font}; sf::Text ipInputText{font};


    sf::Text serverButtonText{font, "Server"};
    sf::Text clientButtonText{font, "Client"};
    sf::Text connectingPrompt{font, "Host or join a game?"};
    sf::Text ipPrompt{font, "Enter host IP, then press Enter:"};
    sf::Text waitingText{font, "Waiting for a client to connect..."};
    sf::Text instructionText{font, "INSTRUCTIONS"};
    sf::Text readyText{font, "Ready!"};
    sf::Text placeShipsText{font, "Place ships"};
    sf::Text playerLabel{font, "Player"};
    sf::Text battleText{font, "Battle!"};
    sf::Text turnFeedback{font, ""};
    sf::Text rematchText{font, "Rematch?"};
    sf::Text disconnectedText{font, "Opponent disconnected!"};
    sf::RectangleShape clientButton{{250.f, 100.f}};
    sf::RectangleShape instructionBorder{{450.f, 450.f}};
    sf::RectangleShape shipLoader{{200.f, 560.f}};
    sf::RectangleShape readyButton{{180.f, 90.f}};
    sf::RectangleShape serverButton{{250.f, 100.f}};
    sf::RectangleShape verGridLine{{1.f, 600.f}};
    sf::RectangleShape horGridLine{{600.f, 1.f}};
    sf::RectangleShape playAgainButton{{200.f, 100.f}};

    std::vector<std::string> instructions;

    UI() {
        ipInputText.setPosition({700.f, 400.f});
        serverButtonText.setPosition({770.f, 430.f});
        clientButton.setPosition({1000.f, 400.f});
        clientButtonText.setPosition({1070.f, 430.f});
        connectingPrompt.setPosition({800.f, 300.f});
        ipPrompt.setPosition({700.f, 300.f});
        ip.setPosition({750.f, 500.f});
        waitingText.setPosition({700.f, 400.f});
        instructionText.setPosition({170.f, 280.f});
        instructionBorder.setPosition({50.f, 250.f});

        clientButton.setFillColor(sf::Color::Blue);
        connectionErrorText.setFillColor(sf::Color::Red);
        instructionBorder.setFillColor(sf::Color::Red);

        instructions = {
            "- Drag ships onto your board",
            "- Right-click a ship to rotate it",
            "- Ships cannot overlap",
            "- Ships cannot be hanging",
            "- Click ready when all ships",
            " are placed"
        };

        shipLoader.setPosition({1600.f, 160.f}); readyText.setPosition({1650.f, 775.f});
        playerIsReadyText.setPosition({150.f, 200.f}); readyButton.setPosition({1610.f, 750.f});
        readyButton.setFillColor(customWhite); serverButton.setPosition({700.f, 400.f});
        placeShipsText.setPosition({820.f, 800.f}); playerLabel.setPosition({850.f, 30.f});
        battleText.setPosition({910.f, 30.f}); attackFeedback.setPosition({900.f, 400.f});
        turnFeedback.setPosition({900.f, 350.f}); shipSunk.setPosition({900.f, 300.f});
        playAgainButton.setPosition({800.f, 840.f}); rematchText.setPosition({830.f, 870.f});
        disconnectedText.setPosition({730.f, 100.f}); gameOverText.setPosition({730.f, 35.f});
        serverButton.setFillColor(sf::Color::Blue); verGridLine.setFillColor(sf::Color::Black);
        horGridLine.setFillColor(sf::Color::Black); playAgainButton.setFillColor(sf::Color::Red);
    }

};
class GameState {
public:

    // PLACING_SHIPS related
    bool showReadyButtonColour = false;
    bool showReadyButtonHoverColour = false;

    // GAME_OVER related
    bool showRematchButtonColour = false;

};

enum Screen {
    CONNECTING, WAITING_FOR_CLIENT,
    PLACING_SHIPS, GAMEPLAY_LOOP,
    GAME_OVER, DISCONNECTED
};
enum MessageType {
    ATTACK, HIT_RESULT,
    SUNK_SHIP, GAME_END
};
std::vector<std::vector<std::pair<int, int>>> storeShipLocations(Ship ships[], int size) {
    std::vector<std::vector<std::pair<int, int>>> shipLocations(size);
    for (int i = 0; i < size; i++) {
        shipLocations[i].push_back({ships[i].row, ships[i].col});
        }
    for (int i = 0; i < size; i++) {
        for (int j = 0; j < ships[i].length - 1; j++) {
            if (ships[i].isVertical) {
                shipLocations[i].push_back({ships[i].row + (j+1), ships[i].col});
            }
            else if (!ships[i].isVertical) {
                shipLocations[i].push_back({ships[i].row, ships[i].col + (j+1)});
            }
        }
    }
    return shipLocations;
    }
void drawBoard(float boardOffset, sf::RectangleShape board[][10], const int rows, UI *ui) {
    char coordinateRow = 'A', coordinateCol = '0';
    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < 10; j++) {

            // print coordinates only in the first iteration
            if (i == 0) {
                ui->coordinatesRow.setString(coordinateRow);
                ui->coordinatesRow.setPosition({boardOffset - 40.f + i * CELL_LENGTH, 165.f + j * CELL_LENGTH});
                ui->coordinatesCol.setString(coordinateCol);
                ui->coordinatesCol.setPosition({boardOffset + 20.f + j * CELL_LENGTH, 105.f + i * CELL_LENGTH});
                window.draw(ui->coordinatesCol); window.draw(ui->coordinatesRow);
                coordinateCol += 1; coordinateRow += 1;
            }
            board[i][j].setPosition({boardOffset + j * CELL_LENGTH, INITIAL_BOARD_OFFSET_Y + i * CELL_LENGTH});
            window.draw(board[i][j]);
        }
    }
    for (int i = 0; i <= 10; i++) {
        ui->verGridLine.setPosition({boardOffset + i * CELL_LENGTH, INITIAL_BOARD_OFFSET_Y});
        ui->horGridLine.setPosition({boardOffset, INITIAL_BOARD_OFFSET_Y + i * CELL_LENGTH});
        window.draw(ui->horGridLine); window.draw(ui->verGridLine);
    }
}
void storeMarker(Player &player, int row, int col, bool isTrackingBoard) {
    HitMark xTrackingBoard, xGameOverBoard;
    if (isTrackingBoard) {
        xTrackingBoard.xShape[0].setPosition(player.trackingBoard[row][col].getPosition());
        xTrackingBoard.xShape[1].setPosition(player.trackingBoard[row][col].getPosition() + sf::Vector2f{CELL_LENGTH, 0.f});
        player.trackingHitMarkLocations.push_back(xTrackingBoard);
    }
    else {
        xTrackingBoard.xShape[0].setPosition(player.board[row][col].getPosition());
        xTrackingBoard.xShape[1].setPosition(player.board[row][col].getPosition() + sf::Vector2f{CELL_LENGTH, 0.f});

        xGameOverBoard.xShape[0].setPosition(player.board[row][col].getPosition() + sf::Vector2f(440.f, 0.f));
        xGameOverBoard.xShape[1].setPosition(player.board[row][col].getPosition() + sf::Vector2f(500.f, 0.f));
        player.hitMarkLocations.push_back(xTrackingBoard); player.gameOverHitMarkLocations.push_back(xGameOverBoard);
    }
}
void drawMarkers(std::vector<HitMark>& markerLocations) {
    if (markerLocations.empty()) return;
        for (const HitMark &X : markerLocations) {
            window.draw(X.xShape[0]);
            window.draw(X.xShape[1]);
        }
    }
void initializePlayerData(Player& player) {
    for (int i = 0; i < 5; i++) {
        player.shipShapes[i].setSize({CELL_LENGTH, player.ships[i].length * CELL_LENGTH});
    }
    player.shipShapes[0].setPosition({1620.f, 180.f}); player.shipShapes[1].setPosition({1720.f, 180.f});
    player.shipShapes[2].setPosition({1720.f, 440.f}); player.shipShapes[3].setPosition({1620.f, 500.f});
    player.shipShapes[4].setPosition({1620.f, 640.f});

    for (int i = 0; i < 10; i++) {
        for (int j = 0; j < 10; j++) {
            player.board[i][j].setSize({CELL_LENGTH, CELL_LENGTH});
            player.board[i][j].setPosition({INITIAL_BOARD_OFFSET_X + j * CELL_LENGTH, INITIAL_BOARD_OFFSET_Y + i * CELL_LENGTH});
            player.board[i][j].setFillColor(sf::Color::Blue);
            player.board[i][j].setOutlineColor(sf::Color::Black);
            player.board[i][j].setOutlineThickness(0.f);

            player.trackingBoard[i][j].setSize({CELL_LENGTH, CELL_LENGTH});
            player.trackingBoard[i][j].setPosition({1120.f + j * CELL_LENGTH, INITIAL_BOARD_OFFSET_Y + i * CELL_LENGTH});
            player.trackingBoard[i][j].setFillColor(sf::Color::Blue);
            player.trackingBoard[i][j].setOutlineColor(sf::Color::Black);
            player.trackingBoard[i][j].setOutlineThickness(0.f);
        }
    }
}
bool isOverlapping(std::vector<std::vector<std::pair<int, int>>>& locations,
    Ship ships[], int size) {
    for (int g = 0; g < size; g++) {
        int shipIndex = g;
        for (int h = 0; h < size; h++){
            if (h == shipIndex) continue;
            for (int i = 0; i < ships[g].length; i++) {
                for (int j = 0; j < ships[h].length; j++) {
                    if (locations[g][i] == locations[h][j]) {
                        return true;
                    }
                }
            }
        }
    }
    return false;
}
bool isHanging(std::vector<std::vector<std::pair<int, int>>>& locations,
    Ship ships[], int size) {
    for (int i = 0; i < size; i++) {
        for (int j = 0; j < ships[i].length; j++) {
            if (locations[i][j].first > 9 || locations[i][j].first < 0
                || locations[i][j].second > 9 || locations[i][j].second < 0) {
                return true;
            }
        }
    }
    return false;
}
void rotateShip(Player &player, int i) {
    player.ships[i].isVertical = !player.ships[i].isVertical;
    if (!player.ships[i].isVertical) {
        player.shipShapes[i].setSize({player.ships[i].length * CELL_LENGTH, CELL_LENGTH});
    }
    else {
        player.shipShapes[i].setSize({CELL_LENGTH, player.ships[i].length * CELL_LENGTH});
    }
}
bool handleShipPlacement(Player& player) {
    if (player.isReady) return false; // locking the ships in place when the player clicks ready
    auto mousePosition = sf::Vector2f(sf::Mouse::getPosition(window));
    static bool wasLeftDown = false, wasRightDown = false;
    bool leftDown = sf::Mouse::isButtonPressed(sf::Mouse::Button::Left),
    rightDown = sf::Mouse::isButtonPressed(sf::Mouse::Button::Right);
            bool leftPressedNow = leftDown && !wasLeftDown, rightPressedNow = rightDown && !wasRightDown;
            bool releasedNow = !leftDown && wasLeftDown;
            if (rightPressedNow) {
                for (int i = 0; i < 5; i++) {
                    if (player.shipShapes[i].getGlobalBounds().contains(mousePosition)) {
                        rotateShip(player, i);
                        break;
                    }
                }
            }
            if (leftPressedNow) {
                for (int i = 0; i < 5; i++) {
                    if (player.shipShapes[i].getGlobalBounds().contains(mousePosition)) {
                        player.ships[i].isDragged = true;
                        player.ships[i].dragOffset = mousePosition - player.shipShapes[i].getPosition();
                        player.ships[i].isPlaced = false;
                        break;
                    }
                }
            }
            for (int i = 0; i < 5; i++) {
                if (player.ships[i].isDragged) {
                    player.shipShapes[i].setPosition(mousePosition - player.ships[i].dragOffset);
                }
            }
            if (releasedNow) {
                for (int i = 0; i < 5; i++) {
                    if (player.ships[i].isDragged) {
                        const sf::Vector2f pos = player.shipShapes[i].getPosition();
                        const bool insideBoard = (pos.x >= INITIAL_BOARD_OFFSET_X && pos.x <= 2 * BOARD_LENGTH
                            && pos.y >= INITIAL_BOARD_OFFSET_Y && pos.y <= INITIAL_BOARD_OFFSET_Y + BOARD_LENGTH);
                        if (insideBoard) {
                            player.ships[i].col = static_cast<int>((pos.x - INITIAL_BOARD_OFFSET_X) / CELL_LENGTH);
                            player.ships[i].row = static_cast<int>((pos.y - INITIAL_BOARD_OFFSET_Y) / CELL_LENGTH);
                            player.shipShapes[i].setPosition({INITIAL_BOARD_OFFSET_X + static_cast<float>(player.ships[i].col) * CELL_LENGTH,
                                INITIAL_BOARD_OFFSET_Y + static_cast<float>(player.ships[i].row) * CELL_LENGTH});
                            player.ships[i].isPlaced = true;
                        }
                    }
                    player.ships[i].isDragged = false;
                }
            }
    wasLeftDown = leftDown;
    wasRightDown = rightDown;
            for (int i = 0; i < 5; i++) {
                if (!player.ships[i].isPlaced) {
                    return false;
                }
            }
    return true;
}

bool playersReady(Player& player) {

    // both players ready case
    if (player.isReady && player.opponentIsReady)
        return true;
    return false;
}

void handleDisconnection(sf::Socket::Status status, Screen& screen) {
        if (status == sf::Socket::Status::Disconnected)
            screen = Screen::DISCONNECTED;
}
std::pair<int, int> attack(Player& player) {
    int rowHit = -1, colHit = -1;
    const auto mousePosition = sf::Vector2f(sf::Mouse::getPosition(window));
    static bool wasLeftDown = false;
    const bool leftDown = sf::Mouse::isButtonPressed(sf::Mouse::Button::Left);
    const bool leftPressedNow = leftDown && !wasLeftDown;
                for (int i = 0; i<10; i++) {
                    for (int j = 0; j<10; j++) {
                            if (player.trackingBoard[i][j].getGlobalBounds().contains(mousePosition)
                                && !player.cellAttacked[i][j]) {
                                player.trackingBoard[i][j].setFillColor(sf::Color::Yellow);
                                if(leftPressedNow) {
                                    rowHit = i;
                                    colHit = j;
                                }
                            }
                            else if (!player.trackingBoard[i][j].getGlobalBounds().contains(mousePosition)
                                && player.trackingBoard[i][j].getFillColor() == sf::Color::Yellow) {
                                player.trackingBoard[i][j].setFillColor(sf::Color::Blue);
                                }
                    }
                }
    wasLeftDown = leftDown;
    return {rowHit, colHit};
}

// checks if a hit has been made, then updates the cell color accordingly
bool isHitFound(Player& player, int rowHit, int colHit) {
    bool isHit = false;
    for (int i = 0; i < 5 && !isHit; i++) {
        for (int j = 0; j<player.ships[i].length && !isHit; j++) {
            if (player.shipLocations[i][j].first == rowHit && player.shipLocations[i][j].second == colHit) {
                player.board[rowHit][colHit].setFillColor(sf::Color::White);
                isHit = true;
                player.ships[i].cellsHit++;
            }
        }
    }
    if (!isHit) {
        player.board[rowHit][colHit].setFillColor(customWhite);
    }
    return isHit;
}

void handleOpponentAttack(Player& player, sf::TcpSocket& socket, UI *ui, int rowHit, int colHit) {
    std::string attackCoordinate;
    sf::Packet hitFeedback;
    const bool hitResult = isHitFound(player, rowHit, colHit);
    ui->attackFeedback.setPosition({825.f, 400.f});
    ui->shipSunk.setString("");
    if (hitResult) {
        attackCoordinate = std::string("Opponent Attack: \n Hit! ") +
            static_cast<char>(rowHit + 65) + ":" + std::to_string(colHit);
        storeMarker(player, rowHit, colHit, false);
        ui->attackFeedback.setString(attackCoordinate);
    }
    else if (!hitResult) {
        attackCoordinate = std::string("Opponent Attack: \n Miss! ") +
            static_cast<char>(rowHit + 65) + ":" + std::to_string(colHit);
        ui->attackFeedback.setString(attackCoordinate);
        player.myTurn = true;
    }
    hitFeedback << MessageType::HIT_RESULT << hitResult << rowHit << colHit;
    socket.send(hitFeedback);
}

// player wins on 15 hits (5 + 4 + 3 + 2 + 1)
bool playerWins(const Player& player) {
    return player.hitCount == 15;
}

void handleHitFeedback(Screen *currentScreen, sf::TcpSocket *socket,
    Player& player, UI *ui, const bool hitFound, const int row, const int col){
    std::string attackCoordinate;
    player.cellAttacked[row][col] = true;
    player.awaitingResult = false;
    ui->attackFeedback.setPosition({880.f, 400.f});
    ui->shipSunk.setString("");

    if (hitFound) {
        attackCoordinate = std::string("Hit! ") + static_cast<char>(row + 65)
        + ":" + std::to_string(col);
        player.hitCount++;
        player.trackingBoard[row][col].setFillColor(sf::Color::Red);
        storeMarker(player, row, col, true);

        // win detector
        if (playerWins(player)) {
            ui->gameOverText.setString("Game Over! " + player.myName + " won!");
            *currentScreen = Screen::GAME_OVER;
            sf::Packet winDetected;
            winDetected << MessageType::GAME_END;
            socket->send(winDetected);
        }

    }
    else if (!hitFound) {
        player.myTurn = false;
        attackCoordinate = std::string("Miss! ") + static_cast<char>(row + 65)
        + ":" + std::to_string(col);
        player.trackingBoard[row][col].setFillColor(customWhite);
    }
    ui->attackFeedback.setString(attackCoordinate);
}
std::optional<std::vector<std::pair<int, int>>> handleSunkShip(Player& player) {
   for (int i = 0; i < 5; i++) {
           if (player.ships[i].cellsHit == player.ships[i].length) {
               if (!player.ships[i].sunkReported) {
                   player.ships[i].sunkReported = true;
                   return player.shipLocations[i];
               }
           }
   }
    return std::nullopt;
}

/* reveals the sunk ship to the opponent in the form:
* message [shipSize] [row 1 col 1] ... [row shipSize col shipSize]
*/
void revealSunkShip(sf::TcpSocket &socket, Player &player, sf::Packet sunkShipPacket,
    std::optional<std::vector<std::pair<int, int>>> sunkShip) {
    for (const auto& location : *sunkShip) {
        sunkShipPacket << location.first << location.second;
    }
    socket.send(sunkShipPacket);
}

void resetData(Player& player, UI *ui, GameState &s, char connectionType) {
    initializePlayerData(player);

    s.showReadyButtonColour = false;
    s.showReadyButtonHoverColour = false;
    s.showRematchButtonColour = false;

    for (int i = 0; i < 10; i++) {
        for (int j = 0; j<10; j++) {
            player.board[i][j].setFillColor(sf::Color::Blue);
            player.trackingBoard[i][j].setFillColor(sf::Color::Blue);
            player.cellAttacked[i][j] = false;
        }
    }
    for (int i = 0; i < 5; i++) {
        player.shipShapes[i].setSize({CELL_LENGTH, player.ships[i].length * CELL_LENGTH});
        player.shipShapes[i].setFillColor(shipGreen);
        player.ships[i].cellsHit = 0;
        player.ships[i].sunkReported = false; player.ships[i].isPlaced = false;
        player.ships[i].isDragged = false; player.ships[i].isVertical = true;
        player.ships[i].row = 0, player.ships[i].col = 0;
    }
    connectionType == 's'? player.myTurn = true: player.myTurn = false;
    player.hitCount = 0;
    player.isReady = false; player.playAgain = false; player.readyButtonClicked = false;
    player.opponentPlayAgain = false; player.opponentIsReady = false; player.awaitingResult = false;
    player.shipLocations.clear(); player.trackingHitMarkLocations.clear();
    player.hitMarkLocations.clear(); player.gameOverHitMarkLocations.clear();
    ui->readyButton.setFillColor(customWhite); ui->placeShipsText.setString("Place Ships");
    ui->attackFeedback.setString(""); ui->turnFeedback.setString("");
    ui->shipSunk.setString(""); ui->rematchAttemptText.setString("");
    ui->placeShipsText.setPosition({820.f, 800.f}); ui->playerLabel.setPosition({850.f, 30.f});
    ui->shipSunk.setPosition({900.f, 300.f});
}

void buildShipPlacementUI(Player& player, UI *ui) {
    ui->playerLabel.setString(player.myName);
    window.draw(ui->playerLabel);
    window.draw(ui->placeShipsText);
    window.draw(ui->shipLoader);
    window.draw(ui->instructionBorder);
    window.draw(ui->instructionText);
    window.draw(ui->readyButton);
    window.draw(ui->readyText);

    for (int i = 0; i < ui->instructions.size()-1; i++) {
        sf::Text line(font, ui->instructions[i]);
        line.setPosition({70.f, 360.f + static_cast<float>(i) * 60.f});
        window.draw(line);
    }
    sf::Text line(font, ui->instructions[5]);
    line.setPosition({170.f, 630.f});
    window.draw(line);
}

void drawShips(Player &player, const float shipOffset) {
    if (shipOffset == SHIP_OFFSET_NOT_AVAILABLE) {
        for (int i = 0; i < 5; i++) {
            window.draw(player.shipShapes[i]);
        }
        return;
    }
    for (int i = 0; i < 5; i++) {
        player.shipShapes[i].setPosition({(INITIAL_BOARD_OFFSET_X + static_cast<float>(player.ships[i].col) *
            CELL_LENGTH) - shipOffset,
            INITIAL_BOARD_OFFSET_Y + static_cast<float>(player.ships[i].row) * CELL_LENGTH});
        window.draw(player.shipShapes[i]);
    }
}

void modifyShipColour(const sf::Vector2f &mousePosition, Player &player) {
    for (int i = 0; i < 5; i++) {
        player.shipShapes[i].setFillColor(player.shipShapes[i].getGlobalBounds()
            .contains(mousePosition) ?
            sf::Color(shipRed) :
            sf::Color(shipGreen));
    }
}

void buildGameplayUI(Player& player, UI *ui) {
    ui->playerLabel.setPosition({900.f, 800.f});
    window.draw(ui->battleText);
    window.draw(ui->playerLabel);
    window.draw(ui->attackFeedback);
    window.draw(ui->turnFeedback);
    window.draw(ui->shipSunk);
    drawMarkers(player.trackingHitMarkLocations); drawMarkers(player.hitMarkLocations);
}

bool checkRematch(Player& player, UI* ui) {
    // both players ready case
    if (player.playAgain && player.opponentPlayAgain) {
        return true;
    }

    // player not ready but opponent ready case
    if (!player.playAgain && player.opponentPlayAgain) {

        // sets string to notify player
        ui->rematchAttemptText.setString(player.opponentName + " wants to play again, rematch?");
        ui->rematchAttemptText.setPosition({660.f, 780.f});
    }

    // player ready but opponent not ready case
    else if (player.playAgain && !player.opponentPlayAgain) {

        // sets string to notify player
        ui->rematchAttemptText.setString("Rematch offer sent, waiting for " + player.opponentName + " ...");
        ui->rematchAttemptText.setPosition({640.f, 780.f});
    }
    return false;
}

void updatePlacingShipsScreen(Player &player, UI *ui, sf::TcpSocket &socket, Screen &currentScreen, GameState &state) {
    auto mousePosition = sf::Vector2f(sf::Mouse::getPosition(window));

                // ship placement and location storing logic
                if (handleShipPlacement(player)) {

                    // store ship locations whenever all ships are inside the board
                    player.shipLocations = storeShipLocations(player.ships, 5);

                    /* validation checks to make sure ships are not:
                     * overlapping (multiple ships occupy the same coordinate)
                     * hanging (part of a ship is inside the board while another isn't)
                     */

                    if (!isOverlapping(player.shipLocations, player.ships, 5) &&
                        !isHanging(player.shipLocations, player.ships, 5)) {
                        state.showReadyButtonColour = true;
                        if (ui->readyButton.getGlobalBounds().contains(mousePosition)) {
                            state.showReadyButtonHoverColour = true;
                            if (sf::Mouse::isButtonPressed(sf::Mouse::Button::Left)) {
                                if (!player.readyButtonClicked && !player.isReady) {
                                    player.readyButtonClicked = true;
                                    player.isReady = true;
                                    sf::Packet ready;
                                    ready << player.isReady;
                                    socket.send(ready);
                                }
                            }
                        }
                        else {
                            state.showReadyButtonHoverColour = false;
                        }
                    }
                    else {
                        state.showReadyButtonHoverColour = false;
                        state.showReadyButtonColour = false;
                    }
                }
                else {
                    state.showReadyButtonHoverColour = false;
                    state.showReadyButtonColour = false;
                }

                // updatePlacingShipsScreen
                sf::Packet received;
                sf::Socket::Status status = socket.receive(received);
                handleDisconnection(status, currentScreen);
                if (currentScreen == Screen::DISCONNECTED)
                    return;

                // confirms opponent is ready
                if (status == sf::Socket::Status::Done)
                    received >> player.opponentIsReady;

                const bool playersAreReady = playersReady(player);
                if (playersAreReady)
                    currentScreen = Screen::GAMEPLAY_LOOP;
}

void renderPlacingShipsScreen(Player &player, UI *ui, const GameState &state) {
    const auto mousePosition = sf::Vector2f(sf::Mouse::getPosition(window));

    buildShipPlacementUI(player, ui);
    drawBoard(INITIAL_BOARD_OFFSET_X, player.board, 10, ui);
    modifyShipColour(mousePosition, player);
    drawShips(player, SHIP_OFFSET_NOT_AVAILABLE);

    if (state.showReadyButtonHoverColour || player.readyButtonClicked)
        ui->readyButton.setFillColor(sf::Color::Green);
    else if (state.showReadyButtonColour)
        ui->readyButton.setFillColor(sf::Color::Blue);
    else
        ui->readyButton.setFillColor(customWhite);
        // player ready but opponent not ready case
        if (player.isReady && !player.opponentIsReady) {
            ui->placeShipsText.setString("Ready! Waiting for " + player.opponentName + " ...");
            ui->placeShipsText.setPosition({715.f, 800.f});
            window.draw(ui->placeShipsText);
        }
        // player not ready but opponent ready case
        if (!player.isReady && player.opponentIsReady) {
            ui->playerIsReadyText.setString(player.opponentName +" is ready!");
            window.draw(ui->playerIsReadyText);
        }
}
void updateGameOverScreen(Player &player, UI *ui, GameState &s, sf::TcpSocket &socket,
    Screen &currentScreen, const char &connectionType) {
    auto mousePosition = sf::Vector2f(sf::Mouse::getPosition(window));
    if (ui->playAgainButton.getGlobalBounds().contains(mousePosition)) {
        s.showRematchButtonColour = true;
        if (sf::Mouse::isButtonPressed(sf::Mouse::Button::Left) && !player.playAgain) {
            sf::Packet playAgainPacket;
            player.playAgain = true;
            playAgainPacket << player.playAgain;
            socket.send(playAgainPacket);
        }
    }
    else if (!ui->playAgainButton.getGlobalBounds().contains(mousePosition)
        && !player.playAgain) s.showRematchButtonColour = false;
    sf::Packet ready;
    sf::Socket::Status status = socket.receive(ready);
    if (status == sf::Socket::Status::Done)
        ready >> player.opponentPlayAgain;

    // disconnected case

    handleDisconnection(status, currentScreen);
    if (currentScreen == Screen::DISCONNECTED) return;

    // rematch handler
    bool rematchAttempt = checkRematch(player, ui);
    if (rematchAttempt) {
        resetData(player, ui, s, connectionType);
        currentScreen = Screen::PLACING_SHIPS;
    }
}
void renderGameOverScreen(Player &player, UI *ui, GameState &s) {

    if (s.showRematchButtonColour)
        ui->playAgainButton.setFillColor(sf::Color::Magenta);
    else if (!s.showRematchButtonColour)
        ui->playAgainButton.setFillColor(sf::Color::Red);

    window.draw(ui->gameOverText); window.draw(ui->playAgainButton);
    window.draw(ui->rematchText); window.draw(ui->rematchAttemptText);
    drawBoard(INITIAL_BOARD_OFFSET_X, player.board, 10, ui);
    drawShips(player, 0.f);
    drawMarkers(player.gameOverHitMarkLocations);
}

void updateWaitingScreen(Screen &s, sf::TcpSocket &socket, sf::TcpListener &listener) {
    sf::Socket::Status status = tryAccept(listener, socket);
    if (status == sf::Socket::Status::Done) s = Screen::PLACING_SHIPS;
}
void renderWaitingScreen(UI *ui) {
    window.draw(ui->waitingText);
    window.draw(ui->ip);
}

void updateConnectingScreen(Player &player, UI *ui, sf::TcpListener &listener,
    char &connectionType, Screen &s, bool &awaitingIpInput) {
    auto mousePosition = sf::Vector2f(sf::Mouse::getPosition(window));
    static bool wasClicked = false;
    bool isClickedNow = sf::Mouse::isButtonPressed(sf::Mouse::Button::Left);
    bool clickedThisFrame = isClickedNow && !wasClicked;
    if (awaitingIpInput) return;
    if (clickedThisFrame && ui->serverButton.getGlobalBounds().contains(mousePosition)) {
        connectionType = 's'; player.myName = "Player 1"; player.opponentName = "Player 2"; player.myTurn = true;
        startHosting(listener);
        s = Screen::WAITING_FOR_CLIENT;
    }
    else if (clickedThisFrame && ui->clientButton.getGlobalBounds().contains(mousePosition)) {
        connectionType = 'c'; player.myName = "Player 2"; player.opponentName = "Player 1"; player.myTurn = false;
        awaitingIpInput = true;
    }
    wasClicked = isClickedNow;
}

void renderConnectingScreen(UI *ui, bool &awaitingIpInput, std::string hostIpInput) {
    // render
    auto mousePosition = sf::Vector2f(sf::Mouse::getPosition(window));
    if (!awaitingIpInput) {
        window.draw(ui->connectingPrompt);
        ui->serverButton.setFillColor(ui->serverButton.getGlobalBounds().contains(mousePosition) ?
            sf::Color::Green : sf::Color::Blue);
        ui->clientButton.setFillColor(ui->clientButton.getGlobalBounds().contains(mousePosition) ?
            sf::Color::Green : sf::Color::Blue);
        window.draw(ui->serverButton); window.draw(ui->serverButtonText);
        window.draw(ui->clientButton); window.draw(ui->clientButtonText);
    }

    else if (awaitingIpInput) {
        ui->ipInputText.setString(hostIpInput);
        window.draw(ui->ipPrompt);
        window.draw(ui->ipInputText);
        window.draw(ui->connectionErrorText);
    }
}

void handleKeyboardInput(const std::optional <sf::Event> &event,
    UI *ui, Screen &currentScreen, sf::TcpSocket &socket, bool &awaitingIpInput,
    std::string &hostIpInput) {

        if (const auto* textEvent = event->getIf<sf::Event::TextEntered>()) {
            if (textEvent->unicode == 8) {
                if (!hostIpInput.empty())
                    hostIpInput.pop_back();
            }
            else if (textEvent->unicode == 13) {
                auto ip = sf::IpAddress::resolve(hostIpInput);
                if (!ip.has_value()) {
                    ui->connectionErrorText.setPosition({710.f, 470.f});
                    ui->connectionErrorText.setString("Invalid IP address, try again.");
                    hostIpInput.clear();
                } else {
                    awaitingIpInput = false;
                    ui->connectionErrorText.setString("");
                    if (connectToHost(socket, ip.value()) == sf::Socket::Status::Done) {
                        currentScreen = Screen::PLACING_SHIPS;
                    } else {
                        ui->connectionErrorText.setPosition({610.f, 470.f});
                        ui->connectionErrorText.setString("Connection failed, check the IP and try again.");
                        hostIpInput.clear();
                        awaitingIpInput = true;
                    }
                }
            }
            else if ((textEvent->unicode >= '0' && textEvent->unicode <= '9') || textEvent->unicode == '.') {
                hostIpInput += static_cast<char>(textEvent->unicode);
            }
        }
}

void updateGameplayLoopScreen(Player &player, UI *ui, sf::TcpSocket &socket, Screen &currentScreen) {
    sf::Packet incoming;
                    const sf::Socket::Status status = socket.receive(incoming);
                    handleDisconnection(status, currentScreen);

                    if (status == sf::Socket::Status::Done) {
                            int message;
                            incoming >> message;
                            if (message == MessageType::ATTACK) {
                                int rowHit, colHit;
                                incoming >> rowHit >> colHit;

                                handleOpponentAttack(player, socket, ui, rowHit, colHit);
                                const auto sunkShip = handleSunkShip(player);

                                if (sunkShip.has_value()) {
                                    message = MessageType::SUNK_SHIP;
                                    sf::Packet sunkShipPacket;
                                    ui->shipSunk.setString( player.opponentName + " sunk your \n ship!");
                                    ui->shipSunk.setPosition({820.f, 250.f});
                                    sunkShipPacket << message << static_cast<int>(sunkShip->size());
                                    for (int i = 0; i < 5; i++) {
                                        if (player.ships[i].length == player.ships[i].cellsHit) {
                                            player.shipShapes[i].setFillColor(sunkShipColor);
                                        }
                                    }

                                    revealSunkShip(socket, player, sunkShipPacket, sunkShip);
                                }
                            }
                            else if (message == MessageType::HIT_RESULT) {
                                bool isHit;
                                int rowHit, colHit;
                                incoming >> isHit >> rowHit >> colHit;
                                handleHitFeedback(&currentScreen, &socket, player, ui, isHit, rowHit, colHit);
                            }
                            else if (message == MessageType::SUNK_SHIP) {
                            int count, row, col;
                            incoming >> count;
                            ui->shipSunk.setString("Ship sunk!");
                            ui->shipSunk.setPosition({880.f, 300.f});

                            // marking the sunk ship on the player's tracking board with sunkShipColor
                            for (int i = 0; i < count; i++) {
                                incoming >> row >> col;
                                player.trackingBoard[row][col].setFillColor(sunkShipColor);
                            }
                        }
                            // if the game is over
                            else if (message == MessageType::GAME_END) {
                                ui->gameOverText.setString("Game Over! " + player.opponentName + " won!");
                                currentScreen = Screen::GAME_OVER;
                            }
                        }
                    if (currentScreen != Screen::GAMEPLAY_LOOP) return;
                    if (player.myTurn) {
                        ui->turnFeedback.setPosition({880.f, 350.f});
                        ui->turnFeedback.setString("Your turn");
                        std::pair<int, int> hitPair = attack(player);
                        if (!player.awaitingResult) {
                            if (hitPair.first != -1 && hitPair.second != -1) {
                                sf::Packet rowAndColHit;
                                rowAndColHit << MessageType::ATTACK << hitPair.first << hitPair.second;
                                socket.send(rowAndColHit);
                                player.awaitingResult = true;
                            }
                        }
                    }
                    else {
                    ui->turnFeedback.setString(player.opponentName + "'s Turn");
                    ui->turnFeedback.setPosition({850.f, 350.f});
                }
}

void renderGameplayLoopScreen(Player &player, UI *ui) {
    drawBoard(BATTLESHIP_BOARD_OFFSET, player.board, 10, ui);
    drawBoard(BATTLESHIP_TRACKING_BOARD_OFFSET, player.trackingBoard, 10, ui);
    drawShips(player, 440.f);
    buildGameplayUI(player, ui);
}

int main() {
    window.setFramerateLimit(60);
    Screen currentScreen = Screen::CONNECTING;
    char connectionType = 0;
    std::string hostIpInput;
    bool awaitingIpInput = false;
    Player me; UI gameUI; GameState state;

    std::optional<sf::IpAddress> myIp = sf::IpAddress::getLocalAddress();
    if (myIp.has_value())
        gameUI.ip.setString("Hosting on: " + myIp->toString());

    initializePlayerData(me);
    sf::TcpSocket socket; sf::TcpListener listener;
        while (window.isOpen()) {
            while (const std::optional event = window.pollEvent()) {
                if (event->is<sf::Event::Closed>())
                    window.close();
                if (awaitingIpInput)
                    handleKeyboardInput(event, &gameUI, currentScreen,
                        socket, awaitingIpInput, hostIpInput);
            }

            window.clear();
            switch (currentScreen) {

                case Screen::CONNECTING:
                    updateConnectingScreen(me, &gameUI, listener, connectionType, currentScreen, awaitingIpInput);
                    renderConnectingScreen(&gameUI, awaitingIpInput, hostIpInput);
                    break;

                case Screen::WAITING_FOR_CLIENT:
                    updateWaitingScreen(currentScreen, socket, listener);
                    renderWaitingScreen(&gameUI);
                    break;

                case Screen::PLACING_SHIPS:
                    updatePlacingShipsScreen(me, &gameUI, socket, currentScreen, state);
                    renderPlacingShipsScreen(me, &gameUI, state);
                    break;

                case Screen::GAMEPLAY_LOOP:
                    updateGameplayLoopScreen(me, &gameUI, socket, currentScreen);
                    if (currentScreen == Screen::GAMEPLAY_LOOP)
                        renderGameplayLoopScreen(me, &gameUI);
                    break;

                case Screen::GAME_OVER:
                    updateGameOverScreen(me, &gameUI, state, socket, currentScreen, connectionType);
                    if (currentScreen == Screen::GAME_OVER)
                        renderGameOverScreen(me, &gameUI, state);
                    break;

                case Screen::DISCONNECTED:
                    window.draw(gameUI.disconnectedText);
                    break;

            }
            window.display();
        }
    return 0;
}