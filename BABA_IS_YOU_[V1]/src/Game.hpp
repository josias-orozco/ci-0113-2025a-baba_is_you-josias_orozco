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
  std::string tag;
};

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

struct PlayerData {
  Position pos;
  Direction dir;
};

struct Renderable {
  int spriteId;
};

struct TileData {
  Texture2D texture;
  int rows;
  int cols;
  int width;
  int height;
};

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
  // SCREEN
  std::string title = "";
  int screenW = 0;
  int screenH = 0;
  int cellW = 0;
  int cellH = 0;
  int fps = 0;

  // INPUT
  bool keyWasPressed = false;

  // SPRITE's data
  TileData tiles;
  std::map<std::string, int> tileIDs;

  // ENTITY
  Entity nextEntity = 0;

  // COMPONENTS
  std::map<Entity, Position> positions;
  std::map<Entity, Tag> tags;
  std::map<Entity, Attributes> attributes;
  std::map<Entity, PlayerData> playersData;
  std::map<Entity, Renderable> renders;
  std::set<Entity> controllables;

  // MAP
  std::vector<std::vector<std::string>> map;

  // RULES
  std::map<std::string, std::string> rules;

  // GameState
  std::vector<GameState> history;


  // Mapeo de palabras a tags (si lo necesitas, puedes cambiar char por std::string)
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

  // Cargar nivel
  void loadLevel(const std::string& filename);
  void loadTextures();

  // Input
  void handleInput();

  // Movimiento y lógica
  void update();  // actualiza la lógica del juego según input
  void updatePlayerDir(Entity e, int dRow, int dCol);  // cambia dirección
  void updatePlayerPos(Entity e);  // mueve jugador a la nueva posición
  bool canMoveChain(int row, int col, int dRow, int dCol);  // chequea si puede mover cadena (push)
  void moveChain(int row, int col, int dRow, int dCol, std::set<Entity>& moved);    // mueve recursivamente cadena de objetos
  void rebuildMapFromPositions();  // reconstruye el mapa 2D de strings según posiciones y tags

  bool isObject(int row, int col) const;  // si hay objeto en la celda (distinto de EMPTY)
  bool isText(int row, int col) const;    // si el objeto es un texto (tag termina en _t)
  bool willMoveText(int row, int col, int dRow, int dCol) const;

  // Drawing
  void draw();
  void drawMap();
  void drawControllables();
  void drawTile(int spriteId, int row, int col);

  // Gestor de estados previos.
  void saveGameState();  // puedes dejar sin implementar o implementar después
  void undoGameState();

  // Reglas
  void applyRules();
  void wordHandler(int row, int col);
  void isHandler(const std::vector<std::pair<int, int>>& coords,
    const std::string& effect);

  // Efectos
  void isWin(const std::string& receiver);
  void isStop(const std::string& receiver);
  void isPush(const std::string& receiver);
  void isHot(const std::string& receiver);
  void isSink(const std::string& receiver);
  void isDefeat(const std::string& receiver);

  // Utility
  bool isWord(const std::string& identifier) const;
  bool hasWord(int row, int col) const;
  std::vector<Entity> idFromPos(int row, int col) const;
  std::vector<std::string> tagFromPos(int row, int col) const;
  void printContainers() const;
  std::string wordToProperty(const std::string& word);
  bool inBoundaries(int row, int col);
  std::string extractWord(int row, int col) const;
};

#endif  // GAME_HPP
