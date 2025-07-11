// Copyright 2025 Josías Orozco <josias.orozco@ucr.ac.cr>
// Esteban Higuera <esteban.higuera@ucr.ac.cr> CC-BY-4.0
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
#include <cctype>
#include <tuple>

using Entity = int;

// Componente de posición
struct Position {
  int row;
  int col;
};

// Componente de dirección
struct Direction {
  int dRow = 0;
  int dCol = 0;
};

// Componente de etiqueta
struct Tag {
  std::string tag;
};

// Componente de atributos
struct Attributes {
  bool isInert = true;
  bool isYou = false;
  bool isWin = false;
  bool isStop = false;
  bool isPush = false;
  bool isHot = false;
  bool isSink = false;
  bool isDefeat = false;
};

// Componente de datos de jugador
struct PlayerData {
  Position pos;
  Direction dir;
};

// Componente de renderizado
struct Renderable {
  int spriteId;
};

// Componente de datos de tile
struct TileData {
  Texture2D texture;
  int rows;
  int cols;
  int width;
  int height;
};

// Componente de estado del juego
struct GameState {
  std::map<Entity, Position> positions;
  std::map<Entity, Tag> tags;
  std::map<Entity, Attributes> attributes;
  std::map<Entity, PlayerData> playersData;
  std::map<Entity, Renderable> renders;
  std::set<Entity> controllables;
  std::map<std::string, std::string> rules;
  std::vector<std::vector<std::string>> map;
};

class Game {
 private:
  // Screen
  std::string title = "";
  int screenW = 0;
  int screenH = 0;
  int cellW = 0;
  int cellH = 0;
  int fps = 0;

  // Input
  bool keyWasPressed = false;

  // Sprite data
  TileData tiles;
  std::map<std::string, int> tileIDs;

  // Entity
  Entity nextEntity = 0;

  // Components
  std::map<Entity, Position> positions;
  std::map<Entity, Tag> tags;
  std::map<Entity, Attributes> attributes;
  std::map<Entity, PlayerData> playersData;
  std::map<Entity, Renderable> renders;
  std::set<Entity> controllables;

  // Map
  std::vector<std::vector<std::string>> map;

  // Rules
  std::map<std::string, std::string> rules;

  // GameState
  std::vector<GameState> history;

  std::map<std::string, std::string> wordToEntityTag = {
    {"BABA", "b"},
    {"ROCK", "r"},
    {"WALL", "w"},
    {"FLAG", "f"}
  };

 public:
  void init();
  void run();
  void destroy();

 private:
  inline Entity createEntity() { return this->nextEntity++; }

  // Carga de nivel
  void loadTextures();
  void loadLevel(const std::string& filename);

  // Input
  void handleInput();

  // Movimiento y lógica
  void update();
  void updatePlayerDir(Entity e, int dRow, int dCol);
  bool willMoveText(int row, int col, int dRow, int dCol) const;
  bool canMoveChain(int row, int col, int dRow, int dCol);
  void moveChain(int row, int col, int dRow, int dCol, std::set<Entity>* moved);
  void rebuildMapFromPositions();

  // Drawing
  void draw();
  void drawMap();
  void drawControllables();
  void drawTile(int spriteId, int row, int col);

  // Gestor de estados previos
  void saveGameState();
  void undoGameState();

  // Manejo de reglas
  void applyRules();
  void wordHandler(int row, int col);

  // Efectos
  void isWin(const std::string& receiver);
  void isStop(const std::string& receiver);
  void isPush(const std::string& receiver);
  void isHot(const std::string& receiver);
  void isSink(const std::string& receiver);
  void isDefeat(const std::string& receiver);

  // Utility
  bool isWord(const std::string& identifier) const;
  bool isObject(int row, int col) const;
  bool isText(int row, int col) const;
  std::vector<Entity> idFromPos(int row, int col) const;
  std::vector<std::string> tagFromPos(int row, int col) const;
  std::string wordToProperty(const std::string& word) const;
  std::string extractWord(int row, int col) const;
  bool inBoundaries(int row, int col) const;
  void printContainers() const;
};

#endif  // GAME_HPP
