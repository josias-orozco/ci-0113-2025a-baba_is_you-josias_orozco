#ifndef GAME_HPP
#define GAME_HPP

#include <raylib.h>
#include <map>
#include <set>
#include <vector>
#include <string>
#include <fstream>
#include <sstream>
#include <utility>
#include <iostream>

using Entity = int;

struct Position {
  int row;
  int col;
};

struct Direction {
  int dRow = 0;
  int dCol = 0;
};

struct PlayerData {
  Position pos;
  Direction dir;
};

struct Renderable {
  int spriteId;
};

struct PlayerTag {};

struct TileData {
  Texture2D texture;
  int rows;
  int cols;
  int width;
  int height;
};

class Game {
 private:
  std::string title = "";
  int screenW = 0;
  int screenH = 0;
  int cellW = 0;
  int cellH = 0;
  int fps = 0;

  bool keyWasPressed = false;

  TileData tiles;
  std::map<char, int> tileIDs;
  Entity nextEntity = 0;

  std::map<Entity, Position> positions;
  std::map<Entity, PlayerData> playersData;
  std::map<Entity, Renderable> renders;
  std::set<Entity> controllables;

  std::vector<std::vector<char>> map;
  std::vector<std::pair<std::string, std::string>> rules;

 public:
  void init();
  void run();
  void destroy();

 private:
  inline Entity createEntity() { return this->nextEntity++; }

  void loadLevel(const std::string& filename);
  void loadTextures();

  void handleInput();
  void update();
  void updatePlayerDir(Entity e, int dRow, int dCol);
  void updatePlayerPos(Entity e);

  void draw();
  void drawMap();
  void drawControllables();
  void drawTile(int spriteId, int row, int col);

  void saveGameState() {} // sin implementar
  void undoGameState() {} // sin implementar

  void applyRules();
};

#endif  // GAME_HPP
