// Copyright 2025 Josías Orozco <josias.orozco@ucr.ac.cr>
// Esteban Higuera <esteban.higuera@ucr.ac.cr> CC-BY-4.0

/**
 * @file Game.hpp
 * @brief Archivo con los componentes del juego y la clase Game.
 * @authors Josías Orozco, Esteban Higuera
 * @version 1.0
 */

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

/**
 * @typedef Entity
 * @brief Representa el identificador único de una entidad en el sistema ECS.
 * 
 * Este identificador se utiliza para acceder o asociar componentes a una
 * entidad dentro del sistema.
 */
using Entity = int;

/**
 * @struct Position
 * @brief Componente que representa la posición 2D de una entidad.
 */
struct Position {
  int row;
  int col;
};

/**
 * @struct Direction
 * @brief Componente que representa el cambio de movimiento que quiere realizar
 * una entidad controlable.
 */
struct Direction {
  int dRow = 0;
  int dCol = 0;
};

/**
 * @struct Tag
 * @brief Componente que representa el tag (id textual) de una entidad.
 */
struct Tag {
  std::string tag;
};

/**
 * @struct Attributes
 * @brief Componente que representa los atributos de una entidad.
 */
struct Attributes {
  bool isInert = true;
  bool isYou = false;
  bool isWin = false;
  bool isStop = false;
  bool isPush = false;
  bool isHot = false;
  bool isMelt = false;
  bool isSink = false;
  bool isDefeat = false;
};

/**
 * @struct PlayerData
 * @brief Componente que almacena la posición y la dirección de una entidad
 * controlable.
 */
struct PlayerData {
  Position pos;
  Direction dir;
};

/**
 * @struct Renderable
 * @brief Componente que almacena el sprite ID de una entidad a dibujar.
 */
struct Renderable {
  int spriteId;
};

/**
 * @struct TileData
 * @brief Componente que contiene información sobre tiles y texturas
 * asociadas.
 */
struct TileData {
  Texture2D texture;
  int rows;
  int cols;
  int width;
  int height;
};

/**
 * @struct GameState
 * @brief Componente que almacena los datos de cada entidad (y sus componentes)
 * en cada momento.
 */
struct GameState {
  std::map<Entity, Position> positions;
  std::map<Entity, Tag> tags;
  std::map<Entity, Attributes> attributes;
  std::map<Entity, PlayerData> playersData;
  std::map<Entity, Renderable> renders;
  std::set<Entity> controllables;
  std::map<std::string, std::vector<std::string>> rules;
  std::vector<std::vector<std::string>> map;
};

/**
 * @class Game
 * @brief Clase principal del juego. Gestiona la lógica, entrada, renderizado y
 * estados.
 * 
 * Esta clase controla la lógica de juego, entrada del usuario, renderizado, 
 * gráfico, reglas de comportamiento y almacenamiento de estados anteriores. 
 * Utiliza una arquitectura tipo ECS (Entity-Component-System) para manejar 
 * entidades y sus componentes asociados.
 */
class Game {
 private:
  /** @name Path del nivel actual */
  ///@{
  std::string currentLevelPath; ///< Path
  ///@}

  /** @name Configuración de pantalla */
  ///@{
  std::string title = "";  ///< Título de la ventana.
  int screenW = 0;  ///< Ancho de la ventana.
  int screenH = 0;  ///< Alto de la ventana.
  int cellW = 0;  ///< Ancho de una celda del mapa.
  int cellH = 0;  ///< Alto de una celda del mapa.
  int fps = 0;  ///< Fotogramas por segundo.
  ///@}

  /** @name Entrada del jugador */
  ///@{
  bool keyWasPressed = false;  ///< Indica si una tecla fue presionada.
  ///@}

  /** @name Verificadores de nivel finalizado y salida del menu */
  ///@{
  bool gameWon = false; ///< Indica si el nivel fue finalizado.
  bool exitToMenu = false;  ///< Indica si el usuario selecciono salir al menu.
  ///@}

  /** @name Datos de sprites y tiles */
  ///@{
  TileData tiles;  ///< Información de la textura de los tiles.
  std::map<std::string, int> tileIDs;  ///< Mapa de IDs de sprites.
  ///@}

  /** @name Manejo de entidades */
  ///@{
  Entity nextEntity = 0;  ///< ID asignado a la proxima entidad creada.
  ///@}

  /** @name Componentes */
  ///@{
  std::map<Entity, Position> positions;  ///< Posiciones de las entidades.
  std::map<Entity, Tag> tags;  ///< Tags de las entidades.
  std::map<Entity, Attributes> attributes;  ///< Atributos de las entidades.
  std::map<Entity, PlayerData> playersData;  ///< Datos de los controlables.
  std::map<Entity, Renderable> renders;  ///< Información de renderizado.
  std::set<Entity> controllables;  ///< Entidades controlables.
  ///@}
  
  /** @name Mapa */
  std::vector<std::vector<std::string>> map;  ///< Representación del mapa.
  
  /** @name Reglas */
  std::map<std::string, std::vector<std::string>> rules; ///< Reglas del juego.

  /** @name Estado del juego */
  std::vector<GameState> history;  ///< Historial de estados previos.

  /** @name Guarda el orden de renderizado */
  std::vector<Entity> renderOrder;  ///< Entidades reorganizadas para la renderizacion.

 public:
  // Métodos principales.
  void init(const std::string& filename);
  void run();
  void destroy();

  inline bool getExitToMenu() { return this->exitToMenu; }
  inline void setExitToMenu() { this->exitToMenu = false; }

 private:
  /**
   * @brief Crea una nueva entidad única dentro del juego.
   * @return ID de la nueva entidad creada.
   */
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
  void checkSpecialEffects();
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
  void sortEntities();
  void handleWinInput();
  void drawWinScreen();
};

#endif  // GAME_HPP
