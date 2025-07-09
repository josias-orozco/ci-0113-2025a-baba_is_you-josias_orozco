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

struct Tag {
  char tag;
}

struct Attributes {
  bool isWin;
  bool isStop;
  bool isPush;
  bool isHot;
  bool isSink;
  bool isDefeat;
}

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
  std::map<Entity, Tag> tags;
  std::map<Entity, Attributes> attributes;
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

  // Cargar nivel
  void loadLevel(const std::string& filename);
  void loadTextures();

  // Input
  void handleInput();
  void update();
  void updatePlayerDir(Entity e, int dRow, int dCol);
  void updatePlayerPos(Entity e);

  // Drawing
  void draw();
  void drawMap();
  void drawControllables();
  void drawTile(int spriteId, int row, int col);

  // Gestor de estados previos.
  void saveGameState() {}  // sin implementar
  void undoGameState() {}  // sin implementar

  // Reglas
  void applyRules();
  bool wordHandler(int row, int col);
  void isHandler(std::vector<std::pair<int, int>> coords, char effect);

  // Efectos
  void isWin(char receiver);
  void isStop(char receiver);
  void isPush(char receiver);
  void isHot(char receiver);
  void isSink(char receiver);
  void isDefeat(char receiver);

  // Utility
  bool isWord(char identifier) const;
  bool hasWord(int row, int col) const;
  Entity idFromPos(int row, int col) const;
  char tagFromPos(int row, int col) const;
};

#endif  // GAME_HPP
