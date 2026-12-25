#include <SFML/Network.hpp>
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Window/VideoMode.hpp>
#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <iostream>
#include <cmath>
#include "Network.h"

#define INITIAL_BOARD_OFFSET_X 600.f
#define BOARD_LENGTH 600.f
#define CELL_LENGTH 60.f
#define INITIAL_BOARD_OFFSET_Y 150.f
#define BATTLESHIP_BOARD_OFFSET 160.f
#define BATTLESHIP_TRACKING_BOARD_OFFSET 1160.f
#define SHIP_OFFSET_NOT_AVAILABLE (-1.0f)
#define DEFAULT_INT_DEFINITION 10

#define SIZE1_INITIAL_POSITION {1620.f, 640.f}
#define SIZE2_INITIAL_POSITION {1620.f, 500.f}
#define SIZE3_INITIAL_POSITION {1720.f, 440.f}
#define SIZE4_INITIAL_POSITION {1720.f, 180.f}
#define SIZE5_INITIAL_POSITION {1620.f, 180.f}

#define SIZE1_SCALING_FACTOR {1.7f, 1.33333f}
#define SIZE2_SCALING_FACTOR {2.9f, 1.2f}
#define SIZE3_SCALING_FACTOR {1.7f, 1.26761f}
#define SIZE4_SCALING_FACTOR {2.55f, 1.875f}
#define SIZE5_SCALING_FACTOR {1.05263f, 1.5873f}

sf::RenderWindow window(sf::VideoMode({1920, 1080}),
    "Battleship", sf::Style::Titlebar | sf::Style::Close);

class UI {
public:

    // fonts, audio, sprites, etc
    class Assets {
    public:
        // game font
        static inline sf::Font font{"AsapSharp.ttf"};

        // textures and sprites
        static inline sf::Texture waterTexture{"water.png"};
        static inline sf::Texture shipTexture1{"size1.png"};
        static inline sf::Texture shipTexture2{"size2.png"};
        static inline sf::Texture shipTexture3{"size3.png"};
        static inline sf::Texture shipTexture4{"size4.png"};
        static inline sf::Texture shipTexture5{"size5.png"};

        static inline sf::Sprite water{waterTexture};
        static inline sf::Sprite spriteSize1{shipTexture1};
        static inline sf::Sprite spriteSize2{shipTexture2};
        static inline sf::Sprite spriteSize3{shipTexture3};
        static inline sf::Sprite spriteSize4{shipTexture4};
        static inline sf::Sprite spriteSize5{shipTexture5};

        // audio files
        static inline sf::SoundBuffer buttonClick{"button_click.ogg"};
        static inline sf::SoundBuffer attackMiss{"attack_miss.ogg"};
        static inline sf::SoundBuffer attackHit{"attack_hit.ogg"};
        static inline sf::SoundBuffer shipSunk{"ship_sunk.ogg"};

        // sound objects
        static inline sf::Sound clickSound{Assets::buttonClick};
        static inline sf::Sound attackMissSound{Assets::attackMiss};
        static inline sf::Sound attackHitSound{Assets::attackHit};
        static inline sf::Sound shipSunkSound{Assets::shipSunk};
    };

    // hit markers (an X)
    class HitMark {
    public:
        sf::RectangleShape xShape[2];
        HitMark() {
            xShape[0].setSize({std::sqrt(2.f * CELL_LENGTH * CELL_LENGTH), 5.f});
            xShape[0].setFillColor(sf::Color::Red);
            xShape[0].setRotation(sf::degrees(45));
            xShape[1].setSize({std::sqrt(2.f * CELL_LENGTH * CELL_LENGTH), 5.f});
            xShape[1].setFillColor(sf::Color::Red);
            xShape[1].setOrigin({std::sqrt(2.f * CELL_LENGTH * CELL_LENGTH), 0.f});
            xShape[1].setRotation(sf::degrees(315));
        }
    };

    // custom colours
    class Colors {
    public:
        static constexpr sf::Color customWhite{255, 255, 255, 180};
        static constexpr sf::Color shipGreen{0, 255, 0, 150};
        static constexpr sf::Color shipRed{255, 0, 0, 150};
        static constexpr sf::Color sunkShipColor{80, 75, 0, 255};
    };

    sf::Text connectionErrorText{Assets::font}; sf::Text ip{Assets::font};
    sf::Text playerIsReadyText{Assets::font}; sf::Text coordinatesCol{Assets::font};
    sf::Text coordinatesRow{Assets::font}; sf::Text attackFeedback{Assets::font};
    sf::Text shipSunk{Assets::font}; sf::Text gameOverText{Assets::font};
    sf::Text rematchAttemptText{Assets::font}; sf::Text ipInputText{Assets::font};


    sf::Text serverButtonText{Assets::font, "Server"};
    sf::Text clientButtonText{Assets::font, "Client"};
    sf::Text connectingPrompt{Assets::font, "Host or join a game?"};
    sf::Text ipPrompt{Assets::font, "Enter host IP, then press Enter:"};
    sf::Text waitingText{Assets::font, "Waiting for a client to connect..."};
    sf::Text instructionText{Assets::font, "INSTRUCTIONS"};
    sf::Text readyText{Assets::font, "Ready!"};
    sf::Text placeShipsText{Assets::font, "Place ships"};
    sf::Text playerLabel{Assets::font, "Player"};
    sf::Text battleText{Assets::font, "Battle!"};
    sf::Text turnFeedback{Assets::font, ""};
    sf::Text rematchText{Assets::font, "Rematch?"};
    sf::Text disconnectedText{Assets::font, "Opponent disconnected!"};
    sf::RectangleShape clientButton{{250.f, 100.f}};
    sf::RectangleShape instructionBorder{{450.f, 450.f}};
    sf::RectangleShape shipLoader{{200.f, 560.f}};
    sf::RectangleShape readyButton{{180.f, 90.f}};
    sf::RectangleShape serverButton{{250.f, 100.f}};
    sf::RectangleShape verGridLine{{1.f, 600.f}};
    sf::RectangleShape horGridLine{{600.f, 1.f}};
    sf::RectangleShape playAgainButton{{200.f, 100.f}};

    std::vector<std::string> instructions;

    UI(){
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
        readyButton.setFillColor(Colors::customWhite); serverButton.setPosition({700.f, 400.f});
        placeShipsText.setPosition({820.f, 800.f}); playerLabel.setPosition({850.f, 30.f});
        battleText.setPosition({910.f, 30.f}); attackFeedback.setPosition({900.f, 400.f});
        turnFeedback.setPosition({900.f, 350.f}); shipSunk.setPosition({900.f, 300.f});
        playAgainButton.setPosition({800.f, 840.f}); rematchText.setPosition({830.f, 870.f});
        disconnectedText.setPosition({730.f, 100.f}); gameOverText.setPosition({730.f, 35.f});
        serverButton.setFillColor(sf::Color::Blue); verGridLine.setFillColor(sf::Color::Black);
        horGridLine.setFillColor(sf::Color::Black); playAgainButton.setFillColor(sf::Color::Red);
    }

};
class Ship {
public:
    int length, row, col, cellsHit;
    bool sunkReported;
    sf::Sprite shipModel;
    bool isVertical, isDragged = false, isPlaced = false;
    sf::Vector2f dragOffset;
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

enum CellState {
    EMPTY, MISS, HIT, SUNK
};
class Player {
public:
    Ship ships[5] = {
        {5, 0, 0, 0, false, UI::Assets::spriteSize5, true},
        {4, 0, 0, 0, false, UI::Assets::spriteSize4,  true},
        {3, 0, 0, 0, false, UI::Assets::spriteSize3, true},
        {2, 0, 0, 0, false, UI::Assets::spriteSize2, true},
        {1, 0, 0, 0, false, UI::Assets::spriteSize1, true}
    };
    std::vector<Ship> sunkShips;
    sf::RectangleShape board[10][10], trackingBoard[10][10];
    sf::RectangleShape waterBox{{BOARD_LENGTH, BOARD_LENGTH}};
    std::vector<sf::Sprite> revealedShips;
    CellState cellState[10][10] = {EMPTY};

    std::vector<std::vector<std::pair<int, int>>> shipLocations;

    std::vector<UI::HitMark> trackingHitMarkLocations;
    std::vector<UI::HitMark> hitMarkLocations;
    std::vector<UI::HitMark> gameOverHitMarkLocations;

    std::string myName, opponentName;
    int hitCount = 0;
    bool myTurn = false, awaitingResult = false;
    bool isReady = false, opponentIsReady = false;
    bool playAgain = false, opponentPlayAgain = false;
    bool gameEnding = false, readyButtonClicked = false;

    sf::Clock clock;
};
std::vector<std::vector<std::pair<int, int>>> storeShipLocations(Ship ships[], const int size) {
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
void drawBoard(Player &player, float boardOffset, sf::RectangleShape board[][10], const int rows, UI &ui) {
    char coordinateRow = 'A', coordinateCol = '0';
    player.waterBox.setPosition({boardOffset, INITIAL_BOARD_OFFSET_Y});
    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < 10; j++) {

            // print coordinates only in the first iteration
            if (i == 0) {
                ui.coordinatesRow.setString(coordinateRow);
                ui.coordinatesRow.setPosition({boardOffset - 40.f + static_cast<float>(i) *
                    CELL_LENGTH, 165.f + static_cast<float>(j) * CELL_LENGTH});
                ui.coordinatesCol.setString(coordinateCol);
                ui.coordinatesCol.setPosition({boardOffset + 20.f + static_cast<float>(j) *
                    CELL_LENGTH, 105.f +
                    static_cast<float>(i) * CELL_LENGTH});
                window.draw(ui.coordinatesCol); window.draw(ui.coordinatesRow);
                coordinateCol += 1; coordinateRow += 1;
            }
            board[i][j].setPosition({boardOffset + static_cast<float>(j) * CELL_LENGTH, INITIAL_BOARD_OFFSET_Y +
                static_cast<float>(i) * CELL_LENGTH});
            window.draw(board[i][j]);
        }
    }
    window.draw(player.waterBox);
    for (int i = 0; i <= 10; i++) {
        ui.verGridLine.setPosition({boardOffset + static_cast<float>(i) * CELL_LENGTH, INITIAL_BOARD_OFFSET_Y});
        ui.horGridLine.setPosition({boardOffset, INITIAL_BOARD_OFFSET_Y + static_cast<float>(i) * CELL_LENGTH});
        window.draw(ui.horGridLine); window.draw(ui.verGridLine);
    }
}
void storeMarker(Player &player, const int row, const int col, const bool isTrackingBoard) {
    UI::HitMark xTrackingBoard, xGameOverBoard;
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
void drawMarkers(const std::vector<UI::HitMark>& markerLocations) {
    if (markerLocations.empty()) return;
        for (const UI::HitMark &X : markerLocations) {
            window.draw(X.xShape[0]);
            window.draw(X.xShape[1]);
        }
    }
void initializePlayerData(Player& player) {
    player.ships[0].shipModel.setScale(SIZE5_SCALING_FACTOR);
    player.ships[1].shipModel.setScale(SIZE4_SCALING_FACTOR);
    player.ships[2].shipModel.setScale(SIZE3_SCALING_FACTOR);
    player.ships[3].shipModel.setScale(SIZE2_SCALING_FACTOR);
    player.ships[4].shipModel.setScale(SIZE1_SCALING_FACTOR);


    player.ships[0].shipModel.setPosition(SIZE5_INITIAL_POSITION);
    player.ships[1].shipModel.setPosition(SIZE4_INITIAL_POSITION);
    player.ships[2].shipModel.setPosition(SIZE3_INITIAL_POSITION);
    player.ships[3].shipModel.setPosition(SIZE2_INITIAL_POSITION);
    player.ships[4].shipModel.setPosition(SIZE1_INITIAL_POSITION);

    player.waterBox.setTexture(&UI::Assets::waterTexture);
    for (int i = 0; i < 10; i++) {
        for (int j = 0; j < 10; j++) {
            player.board[i][j].setSize({CELL_LENGTH, CELL_LENGTH});
            player.board[i][j].setPosition({INITIAL_BOARD_OFFSET_X + static_cast<float>(j) *
                CELL_LENGTH, INITIAL_BOARD_OFFSET_Y + static_cast<float>(i) * CELL_LENGTH});
            player.board[i][j].setFillColor(sf::Color::Blue);
            player.board[i][j].setOutlineColor(sf::Color::Black);
            player.board[i][j].setOutlineThickness(0.f);

            player.trackingBoard[i][j].setSize({CELL_LENGTH, CELL_LENGTH});
            player.trackingBoard[i][j].setPosition({1120.f + static_cast<float>(j) * CELL_LENGTH,
                INITIAL_BOARD_OFFSET_Y + static_cast<float>(i) * CELL_LENGTH});
            player.trackingBoard[i][j].setFillColor(sf::Color::Blue);
            player.trackingBoard[i][j].setOutlineColor(sf::Color::Black);
            player.trackingBoard[i][j].setOutlineThickness(0.f);
        }
    }
}

bool isOverlapping(const std::vector<std::vector<std::pair<int, int>>>& locations,
    Ship ships[], const int size) {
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
bool isHanging(const std::vector<std::vector<std::pair<int, int>>>& locations,
    Ship ships[], const int size) {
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
void rotateShip(Ship &ship) {
    if (!ship.isVertical) {
        ship.shipModel.setOrigin({ship.shipModel.getLocalBounds().size.x, 0.f});   // origin changes here
        ship.shipModel.setRotation(sf::degrees(-90.f));
    }
    else {
        ship.shipModel.setOrigin({0.f, 0.f});
        ship.shipModel.setRotation(sf::degrees(0.f));
    }
}
bool handleShipPlacement(Player& player) {
    if (player.isReady) return false; // locking the ships in place when the player clicks ready
    const auto mousePosition = sf::Vector2f(sf::Mouse::getPosition(window));
    static bool wasLeftDown = false, wasRightDown = false;
    const bool leftDown = sf::Mouse::isButtonPressed(sf::Mouse::Button::Left),
    rightDown = sf::Mouse::isButtonPressed(sf::Mouse::Button::Right);
            const bool leftPressedNow = leftDown && !wasLeftDown, rightPressedNow = rightDown && !wasRightDown;
            const bool releasedNow = !leftDown && wasLeftDown;
            if (rightPressedNow) {
                for (int i = 0; i < 5; i++) {
                    if (player.ships[i].shipModel.getGlobalBounds().contains(mousePosition)) {
                        player.ships[i].isVertical = !player.ships[i].isVertical;
                        rotateShip(player.ships[i]);
                        break;
                    }
                }
            }
            if (leftPressedNow) {
                for (int i = 0; i < 5; i++) {
                    if (player.ships[i].shipModel.getGlobalBounds().contains(mousePosition)) {
                        player.ships[i].isDragged = true;
                        player.ships[i].dragOffset = mousePosition - player.ships[i].shipModel.getPosition();
                        player.ships[i].isPlaced = false;
                        break;
                    }
                }
            }
            for (int i = 0; i < 5; i++) {
                if (player.ships[i].isDragged)
                    player.ships[i].shipModel.setPosition(mousePosition - player.ships[i].dragOffset);
            }
            if (releasedNow) {
                for (int i = 0; i < 5; i++) {
                    if (player.ships[i].isDragged) {
                        const sf::Vector2f pos = player.ships[i].shipModel.getPosition();
                        const bool insideBoard = (pos.x >= INITIAL_BOARD_OFFSET_X && pos.x <= 2 * BOARD_LENGTH
                            && pos.y >= INITIAL_BOARD_OFFSET_Y && pos.y <= INITIAL_BOARD_OFFSET_Y + BOARD_LENGTH);
                        if (insideBoard) {
                            player.ships[i].col = static_cast<int>((pos.x - INITIAL_BOARD_OFFSET_X) / CELL_LENGTH);
                            player.ships[i].row = static_cast<int>((pos.y - INITIAL_BOARD_OFFSET_Y) / CELL_LENGTH);
                            player.ships[i].shipModel.setPosition({INITIAL_BOARD_OFFSET_X + static_cast<float>(player.ships[i].col) * CELL_LENGTH,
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

bool playersReady(const Player& player) {

    // both players ready case
    if (player.isReady && player.opponentIsReady)
        return true;
    return false;
}

void handleDisconnection(const sf::Socket::Status status, Screen& screen) {
        if (status == sf::Socket::Status::Disconnected ||
            status == sf::Socket::Status::Error)
            screen = Screen::DISCONNECTED;
}
std::pair<int, int> attack(Player& player) {
    int rowHit = DEFAULT_INT_DEFINITION, colHit = DEFAULT_INT_DEFINITION;
    const auto mousePosition = sf::Vector2f(sf::Mouse::getPosition(window));
    static bool wasLeftDown = false;
    const bool leftDown = sf::Mouse::isButtonPressed(sf::Mouse::Button::Left);
    const bool leftPressedNow = leftDown && !wasLeftDown;
                for (int i = 0; i<10; i++) {
                    for (int j = 0; j<10; j++) {
                            if (player.trackingBoard[i][j].getGlobalBounds().contains(mousePosition)
                                && player.cellState[i][j] == EMPTY) {
                                player.trackingBoard[i][j].setFillColor(sf::Color::Yellow);
                                if(leftPressedNow) {
                                    player.trackingBoard[i][j].setFillColor(sf::Color::Blue);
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
bool isHitFound(Player& player, const int rowHit, const int colHit) {
    bool isHit = false;
    for (int i = 0; i < 5 && !isHit; i++) {
        for (int j = 0; j<player.ships[i].length && !isHit; j++) {
            if (player.shipLocations[i][j].first == rowHit && player.shipLocations[i][j].second == colHit) {
                isHit = true;
                player.ships[i].cellsHit++;
            }
        }
    }
    if (!isHit) {
        player.board[rowHit][colHit].setFillColor(UI::Colors::customWhite);
    }
    return isHit;
}

void handleOpponentAttack(Player& player, sf::TcpSocket& socket, UI &ui,
    const int rowHit, const int colHit) {

    if (rowHit >= 10 || rowHit < 0 || colHit >= 10 || colHit < 0)
        return;

    std::string attackCoordinate;
    sf::Packet hitFeedback;
    const bool hitResult = isHitFound(player, rowHit, colHit);
    ui.attackFeedback.setPosition({825.f, 400.f});
    ui.shipSunk.setString("");

    // opponent hit block
    if (hitResult) {
        UI::Assets::shipSunkSound.stop();
        UI::Assets::attackHitSound.play();
        attackCoordinate = std::string("Opponent Attack: \n Hit! ") +
            static_cast<char>(rowHit + 65) + ":" + std::to_string(colHit);
        storeMarker(player, rowHit, colHit, false);
        ui.attackFeedback.setString(attackCoordinate);
    }

    // opponent miss block
    else if (!hitResult) {
        UI::Assets::shipSunkSound.stop();
        UI::Assets::attackHitSound.stop();
        UI::Assets::attackMissSound.play();

        attackCoordinate = std::string("Opponent Attack: \n Miss! ") +
            static_cast<char>(rowHit + 65) + ":" + std::to_string(colHit);
        ui.attackFeedback.setString(attackCoordinate);
        player.myTurn = true;
    }

    // sending the final result
    hitFeedback << MessageType::HIT_RESULT << hitResult << rowHit << colHit;
    socket.send(hitFeedback);
}

// player wins on 15 hits (5 + 4 + 3 + 2 + 1)
bool playerWins(const Player& player) {
    return player.hitCount == 15;
}

void handleHitFeedback(Player& player, UI &ui, const bool hitFound,
    const int row, const int col){

    std::string attackCoordinate;
    player.awaitingResult = false;
    ui.attackFeedback.setPosition({880.f, 400.f});
    ui.shipSunk.setString("");

    if (hitFound) {
        UI::Assets::shipSunkSound.stop();
        UI::Assets::attackHitSound.play();
        player.cellState[row][col] = HIT;
        attackCoordinate = std::string("Hit! ") + static_cast<char>(row + 65)
        + ":" + std::to_string(col);
        player.hitCount++;
        storeMarker(player, row, col, true);

        // win detector
        if (playerWins(player)) {
            player.gameEnding = true;
            player.clock.restart();
            ui.gameOverText.setString("Game Over! " + player.myName + " won!");
        }

    }
    else if (!hitFound) {
        UI::Assets::shipSunkSound.stop();
        UI::Assets::attackHitSound.stop();
        UI::Assets::attackMissSound.play();

        player.cellState[row][col] = MISS;
        player.myTurn = false;
        attackCoordinate = std::string("Miss! ") + static_cast<char>(row + 65)
        + ":" + std::to_string(col);
        player.trackingBoard[row][col].setFillColor(UI::Colors::customWhite);
    }
    ui.attackFeedback.setString(attackCoordinate);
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
* message [shipSize] [orientation] [row 1 col 1] ... [row shipSize col shipSize]
*/
void revealSunkShip(sf::TcpSocket &socket, Player &player, sf::Packet sunkShipPacket,
    const std::optional<std::vector<std::pair<int, int>>> &sunkShip) {
    for (const auto& location : *sunkShip) {
        sunkShipPacket << location.first << location.second;
    }
    socket.send(sunkShipPacket);
}

void resetData(Player& player, UI &ui, GameState &s, const char connectionType) {
    initializePlayerData(player);

    s.showReadyButtonColour = false;
    s.showReadyButtonHoverColour = false;
    s.showRematchButtonColour = false;

    // reset to zero colour modification
    for (Ship &s : player.ships)
        s.shipModel.setColor(sf::Color::White);

    for (int i = 0; i < 10; i++) {
        for (int j = 0; j<10; j++) {
            player.board[i][j].setFillColor(sf::Color::Blue);
            player.trackingBoard[i][j].setFillColor(sf::Color::Blue);
            player.cellState[i][j] = {EMPTY};
        }
    }
    for (int i = 0; i < 5; i++) {
        player.ships[i].cellsHit = 0;
        player.ships[i].sunkReported = false; player.ships[i].isPlaced = false;
        player.ships[i].isDragged = false; player.ships[i].isVertical = true;
        player.ships[i].row = 0, player.ships[i].col = 0;
    }
    connectionType == 's'? player.myTurn = true: player.myTurn = false;
    player.hitCount = 0; player.gameEnding = false;
    player.isReady = false; player.playAgain = false; player.readyButtonClicked = false;
    player.opponentPlayAgain = false; player.opponentIsReady = false; player.awaitingResult = false;
    player.shipLocations.clear(); player.trackingHitMarkLocations.clear(); player.sunkShips.clear();
    player.hitMarkLocations.clear(); player.gameOverHitMarkLocations.clear();
    ui.readyButton.setFillColor(UI::Colors::customWhite); ui.placeShipsText.setString("Place Ships");
    ui.attackFeedback.setString(""); ui.turnFeedback.setString("");
    ui.shipSunk.setString(""); ui.rematchAttemptText.setString("");
    ui.placeShipsText.setPosition({820.f, 800.f}); ui.playerLabel.setPosition({850.f, 30.f});
    ui.shipSunk.setPosition({900.f, 300.f});
}

void buildShipPlacementUI(const Player& player, UI &ui) {
    ui.playerLabel.setString(player.myName);
    window.draw(ui.playerLabel);
    window.draw(ui.placeShipsText);
    window.draw(ui.shipLoader);
    window.draw(ui.instructionBorder);
    window.draw(ui.instructionText);
    window.draw(ui.readyButton);
    window.draw(ui.readyText);

    for (int i = 0; i < ui.instructions.size()-1; i++) {
        sf::Text line(UI::Assets::font, ui.instructions[i]);
        line.setPosition({70.f, 360.f + static_cast<float>(i) * 60.f});
        window.draw(line);
    }
    sf::Text line(UI::Assets::font, ui.instructions[5]);
    line.setPosition({170.f, 630.f});
    window.draw(line);
}

void drawShips(Player &player, const float shipOffset) {
    if (shipOffset == SHIP_OFFSET_NOT_AVAILABLE) {
        for (Ship &s : player.ships) {
            window.draw(s.shipModel);
        }
        return;
    }
    for (int i = 0; i < 5; i++) {
        player.ships[i].shipModel.setPosition({(INITIAL_BOARD_OFFSET_X + static_cast<float>(player.ships[i].col) *
            CELL_LENGTH) - shipOffset,
            INITIAL_BOARD_OFFSET_Y + static_cast<float>(player.ships[i].row) * CELL_LENGTH});
        window.draw(player.ships[i].shipModel);
    }
}

void modifyShipColour(const sf::Vector2f &mousePosition, Player &player) {
    for (int i = 0; i < 5; i++) {
        player.ships[i].shipModel.setColor(player.ships[i].shipModel.getGlobalBounds()
            .contains(mousePosition) ?
            sf::Color(UI::Colors::shipGreen) :
            sf::Color(sf::Color::White));
    }
}

void buildGameplayUI(const Player& player, UI &ui) {
    ui.playerLabel.setPosition({900.f, 800.f});
    window.draw(ui.battleText);
    window.draw(ui.playerLabel);
    window.draw(ui.attackFeedback);
    window.draw(ui.turnFeedback);
    window.draw(ui.shipSunk);
    for (int i = 0; i < player.sunkShips.size(); i++) {
        window.draw(player.sunkShips[i].shipModel);
    }
    drawMarkers(player.trackingHitMarkLocations); drawMarkers(player.hitMarkLocations);
}

bool checkRematch(const Player& player, UI &ui) {
    // both players ready case
    if (player.playAgain && player.opponentPlayAgain)
        return true;

    // player not ready but opponent ready case
    if (!player.playAgain && player.opponentPlayAgain) {

        // sets string to notify player
        ui.rematchAttemptText.setString(player.opponentName + " wants to play again, rematch?");
        ui.rematchAttemptText.setPosition({660.f, 780.f});
    }

    // player ready but opponent not ready case
    else if (player.playAgain && !player.opponentPlayAgain) {

        // sets string to notify player
        ui.rematchAttemptText.setString("Rematch offer sent, waiting for " + player.opponentName + " ...");
        ui.rematchAttemptText.setPosition({640.f, 780.f});
    }
    return false;
}

void updatePlacingShipsScreen(Player &player, const UI &ui, sf::TcpSocket &socket,
    Screen &currentScreen, GameState &state) {

    const auto mousePosition = sf::Vector2f(sf::Mouse::getPosition(window));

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
                        if (ui.readyButton.getGlobalBounds().contains(mousePosition)) {
                            state.showReadyButtonHoverColour = true;
                            if (sf::Mouse::isButtonPressed(sf::Mouse::Button::Left)) {
                                if (!player.readyButtonClicked && !player.isReady) {
                                    UI::Assets::clickSound.play();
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
                const sf::Socket::Status status = socket.receive(received);
                handleDisconnection(status, currentScreen);
                if (currentScreen == Screen::DISCONNECTED)
                    return;

                // confirms opponent is ready
                if (status == sf::Socket::Status::Done)
                    received >> player.opponentIsReady;

                if (const bool playersAreReady = playersReady(player))
                    currentScreen = Screen::GAMEPLAY_LOOP;
}

void renderPlacingShipsScreen(Player &player, UI &ui, const GameState &state) {
    const auto mousePosition = sf::Vector2f(sf::Mouse::getPosition(window));

    buildShipPlacementUI(player, ui);
    drawBoard(player, INITIAL_BOARD_OFFSET_X, player.board, 10, ui);
    modifyShipColour(mousePosition, player);
    drawShips(player, SHIP_OFFSET_NOT_AVAILABLE);

    if (state.showReadyButtonHoverColour || player.readyButtonClicked)
        ui.readyButton.setFillColor(sf::Color::Green);
    else if (state.showReadyButtonColour)
        ui.readyButton.setFillColor(sf::Color::Blue);
    else
        ui.readyButton.setFillColor(UI::Colors::customWhite);
        // player ready but opponent not ready case
        if (player.isReady && !player.opponentIsReady) {
            ui.placeShipsText.setString("Ready! Waiting for " + player.opponentName + " ...");
            ui.placeShipsText.setPosition({715.f, 800.f});
            window.draw(ui.placeShipsText);
        }
        // player not ready but opponent ready case
        if (!player.isReady && player.opponentIsReady) {
            ui.playerIsReadyText.setString(player.opponentName +" is ready!");
            window.draw(ui.playerIsReadyText);
        }
}
void updateGameOverScreen(Player &player, UI &ui, GameState &s, sf::TcpSocket &socket,
    Screen &currentScreen, const char &connectionType) {
    auto mousePosition = sf::Vector2f(sf::Mouse::getPosition(window));
    if (ui.playAgainButton.getGlobalBounds().contains(mousePosition)) {
        s.showRematchButtonColour = true;
        if (sf::Mouse::isButtonPressed(sf::Mouse::Button::Left) && !player.playAgain) {
            UI::Assets::clickSound.play();
            sf::Packet playAgainPacket;
            player.playAgain = true;
            playAgainPacket << player.playAgain;
            socket.send(playAgainPacket);
        }
    }
    else if (!ui.playAgainButton.getGlobalBounds().contains(mousePosition)
        && !player.playAgain) s.showRematchButtonColour = false;

    sf::Packet ready;
    const sf::Socket::Status status = socket.receive(ready);
    if (status == sf::Socket::Status::Done)
        ready >> player.opponentPlayAgain;

    // disconnected case
    handleDisconnection(status, currentScreen);
    if (currentScreen == Screen::DISCONNECTED) return;

    // rematch handler
    if (checkRematch(player, ui)) {
        resetData(player, ui, s, connectionType);
        currentScreen = Screen::PLACING_SHIPS;
    }
}
void renderGameOverScreen(Player &player, UI &ui, const GameState &s) {

    if (s.showRematchButtonColour)
        ui.playAgainButton.setFillColor(sf::Color::Magenta);
    else if (!s.showRematchButtonColour)
        ui.playAgainButton.setFillColor(sf::Color::Red);

    window.draw(ui.gameOverText); window.draw(ui.playAgainButton);
    window.draw(ui.rematchText); window.draw(ui.rematchAttemptText);
    drawBoard(player, INITIAL_BOARD_OFFSET_X, player.board, 10, ui);
    drawShips(player, 0.f);
    drawMarkers(player.gameOverHitMarkLocations);
}

void updateWaitingScreen(Screen &s, sf::TcpSocket &socket, sf::TcpListener &listener) {
    if (const sf::Socket::Status status = tryAccept(listener, socket); status == sf::Socket::Status::Done)
        s = Screen::PLACING_SHIPS;
}
void renderWaitingScreen(const UI &ui) {
    window.draw(ui.waitingText);
    window.draw(ui.ip);
}

void updateConnectingScreen(Player &player, const UI &ui, sf::TcpListener &listener,
    char &connectionType, Screen &s, bool &awaitingIpInput) {

    const auto mousePosition = sf::Vector2f(sf::Mouse::getPosition(window));
    static bool wasClicked = false;
    const bool isClickedNow = sf::Mouse::isButtonPressed(sf::Mouse::Button::Left);
    const bool clickedThisFrame = isClickedNow && !wasClicked;
    if (awaitingIpInput) return;
    if (clickedThisFrame && ui.serverButton.getGlobalBounds().contains(mousePosition)) {
        UI::Assets::clickSound.play();
        connectionType = 's'; player.myName = "Player 1"; player.opponentName = "Player 2"; player.myTurn = true;
        startHosting(listener);
        s = Screen::WAITING_FOR_CLIENT;
    }
    else if (clickedThisFrame && ui.clientButton.getGlobalBounds().contains(mousePosition)) {
        UI::Assets::clickSound.play();
        connectionType = 'c'; player.myName = "Player 2"; player.opponentName = "Player 1"; player.myTurn = false;
        awaitingIpInput = true;
    }
    wasClicked = isClickedNow;
}

void renderConnectingScreen(UI &ui, const bool &awaitingIpInput, const std::string &hostIpInput) {
    // render
    const auto mousePosition = sf::Vector2f(sf::Mouse::getPosition(window));
    if (!awaitingIpInput) {
        window.draw(ui.connectingPrompt);
        ui.serverButton.setFillColor(ui.serverButton.getGlobalBounds().contains(mousePosition) ?
            sf::Color::Green : sf::Color::Blue);
        ui.clientButton.setFillColor(ui.clientButton.getGlobalBounds().contains(mousePosition) ?
            sf::Color::Green : sf::Color::Blue);
        window.draw(ui.serverButton); window.draw(ui.serverButtonText);
        window.draw(ui.clientButton); window.draw(ui.clientButtonText);
    }

    else if (awaitingIpInput) {
        ui.ipInputText.setString(hostIpInput);
        window.draw(ui.ipPrompt);
        window.draw(ui.ipInputText);
        window.draw(ui.connectionErrorText);
    }
}

void handleKeyboardInput(const std::optional <sf::Event> &event,
    UI &ui, Screen &currentScreen, sf::TcpSocket &socket, bool &awaitingIpInput,
    std::string &hostIpInput) {

        if (const auto* textEvent = event->getIf<sf::Event::TextEntered>()) {
            if (textEvent->unicode == 8) {
                if (!hostIpInput.empty())
                    hostIpInput.pop_back();
            }
            else if (textEvent->unicode == 13) {
                auto ip = sf::IpAddress::resolve(hostIpInput);
                if (!ip.has_value()) {
                    ui.connectionErrorText.setPosition({710.f, 470.f});
                    ui.connectionErrorText.setString("Invalid IP address, try again.");
                    hostIpInput.clear();
                } else {
                    awaitingIpInput = false;
                    ui.connectionErrorText.setString("");
                    if (connectToHost(socket, ip.value()) == sf::Socket::Status::Done) {
                        currentScreen = Screen::PLACING_SHIPS;
                    } else {
                        ui.connectionErrorText.setPosition({610.f, 470.f});
                        ui.connectionErrorText.setString("Connection failed, check the IP and try again.");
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

void updateGameplayLoopScreen(Player &player, UI &ui, sf::TcpSocket &socket, Screen &currentScreen) {
    sf::Packet incoming;
    const sf::Socket::Status status = socket.receive(incoming);
    handleDisconnection(status, currentScreen);

    if (status == sf::Socket::Status::Done) {
        int message;

        // packet validation
        if (!(incoming >> message))
            return;

        if (message == MessageType::ATTACK) {
            int rowHit = DEFAULT_INT_DEFINITION, colHit = DEFAULT_INT_DEFINITION;

            // packet validation
            if (!(incoming >> rowHit >> colHit))
                return;
            if (rowHit >= DEFAULT_INT_DEFINITION || rowHit < 0 || colHit >= DEFAULT_INT_DEFINITION || colHit < 0)
                return;

            handleOpponentAttack(player, socket, ui, rowHit, colHit);
            const auto sunkShip = handleSunkShip(player);

            if (sunkShip.has_value()) {
                UI::Assets::attackHitSound.stop();
                UI::Assets::shipSunkSound.play();
                message = MessageType::SUNK_SHIP;
                sf::Packet sunkShipPacket;
                ui.shipSunk.setString( player.opponentName + " sunk your \n ship!");
                ui.shipSunk.setPosition({820.f, 250.f});
                player.ships[5-sunkShip->size()].shipModel.setColor(UI::Colors::sunkShipColor);
                sunkShipPacket << message << static_cast<int>(sunkShip->size()) << player.ships[5-sunkShip->size()].isVertical;
                revealSunkShip(socket, player, sunkShipPacket, sunkShip);
            }
        }
        else if (message == MessageType::HIT_RESULT) {
            bool isHit; int rowHit, colHit;

            // validation
            if (!(incoming >> isHit >> rowHit >> colHit))
                return;
            if (rowHit >= DEFAULT_INT_DEFINITION || rowHit < 0 || colHit >= DEFAULT_INT_DEFINITION || colHit < 0)
                return;
            if (!player.awaitingResult)
                return;


            // process the authoritative resolution feedback
            handleHitFeedback(player, ui, isHit, rowHit, colHit);
        }
        else if (message == MessageType::SUNK_SHIP) {
            int count = DEFAULT_INT_DEFINITION,
            row = DEFAULT_INT_DEFINITION, col = DEFAULT_INT_DEFINITION;
            bool isSunkShipVertical;

            // packet and bad data validation
            if (!(incoming >> count >> isSunkShipVertical))
                return;

            if (count <= 0 || count > 5)
                return;

            // select the correct model based on ship size
            sf::Sprite targetSprite{UI::Assets::shipTexture1};
            switch (count) {
                case 1:
                    targetSprite.setScale(SIZE1_SCALING_FACTOR);
                    break;
                case 2:
                    targetSprite.setTexture(UI::Assets::shipTexture2, true);
                    targetSprite.setScale(SIZE2_SCALING_FACTOR);
                    break;
                case 3:
                    targetSprite.setTexture(UI::Assets::shipTexture3, true);
                    targetSprite.setScale(SIZE3_SCALING_FACTOR);
                    break;
                case 4:
                    targetSprite.setTexture(UI::Assets::shipTexture4, true);
                    targetSprite.setScale(SIZE4_SCALING_FACTOR);
                    break;
                case 5:
                    targetSprite.setTexture(UI::Assets::shipTexture5, true);
                    targetSprite.setScale(SIZE5_SCALING_FACTOR);
                    break;
            }

            Ship target{count, row, col, 5, true, targetSprite};
            ui.shipSunk.setString("Ship sunk!");
            ui.shipSunk.setPosition({880.f, 300.f});

            // marking the sunk ship on the player's tracking board with sunkShipColor
            for (int i = 0; i < count; i++) {
                if (!(incoming >> row >> col))
                    return;

                if (row >= DEFAULT_INT_DEFINITION || row < 0
                    || col >= DEFAULT_INT_DEFINITION || col < 0)
                    return;

                if (i == 0) {
                    target.row = row;
                    target.col = col;
                    target.isVertical = isSunkShipVertical;
                    target.shipModel.setPosition({BATTLESHIP_TRACKING_BOARD_OFFSET +
                            static_cast<float>(col) * CELL_LENGTH, INITIAL_BOARD_OFFSET_Y +
                                static_cast<float>(row) * CELL_LENGTH});
                    if (!target.isVertical)
                        rotateShip(target);
                }
                player.cellState[row][col] = SUNK;
            }
            target.shipModel.setColor(UI::Colors::sunkShipColor);
            player.sunkShips.push_back(target);
            UI::Assets::attackHitSound.stop();
            UI::Assets::shipSunkSound.play();
        }
        // if the game is over
        else if (message == MessageType::GAME_END) {
            ui.gameOverText.setString("Game Over! " + player.opponentName + " won!");
            currentScreen = Screen::GAME_OVER;
        }
    }
    if (currentScreen != Screen::GAMEPLAY_LOOP)
        return;

    if (player.gameEnding) {
        if (player.clock.getElapsedTime().asSeconds() > 3.f) {
            sf::Packet winDetected;
            winDetected << MessageType::GAME_END;
            if (const sf::Socket::Status sendStatus = socket.send(winDetected); sendStatus == sf::Socket::Status::Done)
                currentScreen = Screen::GAME_OVER;
            else
                handleDisconnection(sendStatus, currentScreen);
        }
        return;
    }

    if (player.myTurn) {
        ui.turnFeedback.setPosition({880.f, 350.f});
        ui.turnFeedback.setString("Your turn");
        std::pair<int, int> hitPair = attack(player);
        if (!player.awaitingResult) {
            if (hitPair.first != DEFAULT_INT_DEFINITION && hitPair.second != DEFAULT_INT_DEFINITION) {
                sf::Packet rowAndColHit;
                rowAndColHit << MessageType::ATTACK << hitPair.first << hitPair.second;
                if (socket.send(rowAndColHit) == sf::Socket::Status::Done)
                    player.awaitingResult = true;
            }
        }
    }
    else {
        ui.turnFeedback.setString(player.opponentName + "'s Turn");
        ui.turnFeedback.setPosition({850.f, 350.f});
    }
}

void renderGameplayLoopScreen(Player &player, UI &ui) {
    drawBoard(player, BATTLESHIP_BOARD_OFFSET, player.board, 10, ui);
    drawBoard(player, BATTLESHIP_TRACKING_BOARD_OFFSET, player.trackingBoard, 10, ui);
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

    if (std::optional<sf::IpAddress> myIp = sf::IpAddress::getLocalAddress(); myIp.has_value())
        gameUI.ip.setString("Hosting on: " + myIp->toString());

    initializePlayerData(me);
    sf::TcpSocket socket; sf::TcpListener listener;
        while (window.isOpen()) {
            while (const std::optional event = window.pollEvent()) {
                if (event->is<sf::Event::Closed>())
                    window.close();
                if (awaitingIpInput)
                    handleKeyboardInput(event, gameUI, currentScreen,
                        socket, awaitingIpInput, hostIpInput);
            }

            window.clear();
            switch (currentScreen) {

                case Screen::CONNECTING:
                    updateConnectingScreen(me, gameUI, listener, connectionType, currentScreen, awaitingIpInput);
                    renderConnectingScreen(gameUI, awaitingIpInput, hostIpInput);
                    break;

                case Screen::WAITING_FOR_CLIENT:
                    updateWaitingScreen(currentScreen, socket, listener);
                    renderWaitingScreen(gameUI);
                    break;

                case Screen::PLACING_SHIPS:
                    updatePlacingShipsScreen(me, gameUI, socket, currentScreen, state);
                    renderPlacingShipsScreen(me, gameUI, state);
                    break;

                case Screen::GAMEPLAY_LOOP:
                    updateGameplayLoopScreen(me, gameUI, socket, currentScreen);
                    if (currentScreen == Screen::GAMEPLAY_LOOP)
                        renderGameplayLoopScreen(me, gameUI);
                    break;

                case Screen::GAME_OVER:
                    updateGameOverScreen(me, gameUI, state, socket, currentScreen, connectionType);
                    if (currentScreen == Screen::GAME_OVER)
                        renderGameOverScreen(me, gameUI, state);
                    break;

                case Screen::DISCONNECTED:
                    window.draw(gameUI.disconnectedText);
                    break;

            }
            window.display();
        }
    return 0;
}