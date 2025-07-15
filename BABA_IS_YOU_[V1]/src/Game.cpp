// Copyright 2025 Josías Orozco <josias.orozco@ucr.ac.cr>
// Esteban Higuera <esteban.higuera@ucr.ac.cr> CC-BY-4.0
#include "Game.hpp"

#include <algorithm>

//* Métodos principales */

/**
 * @brief Carga los datos iniciales del juego.
 */
void Game::init(const std::string& filename) {
  this->title = "BABA IS YOU";
  this->screenW = 500;
  this->screenH = 500;
  this->fps = 60;

  this->currentLevelPath = filename;
  this->loadLevel(filename);
  sortEntities();
  this->loadTextures();
  this->printContainers();
}

/**
 * @brief Maneja la ejecución del juego y el dibujo de gráficos.
 */
void Game::run() {
  while (!exitToMenu) {
    if (gameWon) {
      handleWinInput();
      drawWinScreen();
      continue;
    }

    handleInput();
    update();
    draw();
  }
}

/**
 * @brief Finaliza la ejecución del juego.
 */
void Game::destroy() {
  //CloseWindow();
}


//* Carga de nivel */

/**
 * @brief Carga las texturas iniciales del juego a partir de un archivo.
 */
void Game::loadTextures() {
  Image image = LoadImage("./assets/images/Spreadsheet.png");
  tiles.texture = LoadTextureFromImage(image);
  UnloadImage(image);

  this->tiles.rows = 1;
  this->tiles.cols = 8;
  this->tiles.width = 24;
  this->tiles.height = 24;
}

/**
 * @brief Carga la información del nivel a partir de un archivo.
 */
void Game::loadLevel(const std::string& filename) {
  std::ifstream file(filename);
  if (!file.is_open()) {
    throw std::runtime_error("No se pudo abrir el archivo de nivel.");
  }

  // Leer dimensiones y tamaño de celdas
  int rows, cols;
  file >> rows >> cols >> cellW >> cellH;
  screenW = cols * cellW;
  screenH = rows * cellH;
  SetWindowSize(screenW, screenH);

  // Leer mapa base (con std::string)
  map.clear();
  map.resize(rows, std::vector<std::string>(cols));
  for (int r = 0; r < rows; ++r) {
    for (int c = 0; c < cols; ++c) {
      file >> map[r][c];
    }
  }

  // Leer cantidad de objetos extra
  int objectCount;
  file >> objectCount;

  std::vector<std::tuple<int, int, std::string>> extraEntities;
  for (int i = 0; i < objectCount; ++i) {
    int r, c;
    std::string type;
    file >> r >> c >> type;
    extraEntities.emplace_back(r, c, type);
  }

  // Leer tileIDs
  tileIDs.clear();
  std::string symbol;
  int spriteId;
  while (file >> symbol >> spriteId) {
    tileIDs[symbol] = spriteId;
  }

  file.close();

  // Crear entidades desde el mapa base
  for (int r = 0; r < rows; ++r) {
    for (int c = 0; c < cols; ++c) {
      const std::string& name = map[r][c];
      if (name == "EMPTY") continue;

      Entity e = createEntity();
      positions[e] = {r, c};
      tags[e] = Tag{name};
      int id = tileIDs.count(name) ? tileIDs[name] : 0;
      renders[e] = Renderable{id};
      map[r][c]=name;
    }
  }

  // Crear entidades adicionales
  for (const auto& [r, c, type] : extraEntities) {
    Entity e = createEntity();
    this->positions[e] = {r, c};
    this->tags[e] = Tag{type};
    int id = tileIDs.count(type) ? tileIDs[type] : 0;
    this->renders[e] = Renderable{id};
    this->map[r][c] = type;
  }

  // Limpiar reglas anteriores
  rules.clear();

  // Detectar reglas desde el mapa
  for (int r = 0; r < (int)map.size(); ++r) {
    for (int c = 0; c < (int)map[0].size(); ++c) {
      wordHandler(r, c);
    }
  }

  applyRules();
}


//* Input */

/**
 * @brief Detecta y maneja la acción asociada a una tecla.
 */
void Game::handleInput() {
  if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) {
    keyWasPressed = true;
    for (Entity e : controllables) updatePlayerDir(e, -1, 0);
  } else if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) {
    keyWasPressed = true;
    for (Entity e : controllables) updatePlayerDir(e, 1, 0);
  } else if (IsKeyPressed(KEY_LEFT)|| IsKeyPressed(KEY_A)) {
    keyWasPressed = true;
    for (Entity e : controllables) updatePlayerDir(e, 0, -1);
  } else if (IsKeyPressed(KEY_RIGHT)|| IsKeyPressed(KEY_D)) {
    keyWasPressed = true;
    for (Entity e : controllables) updatePlayerDir(e, 0, 1);
  } else if (IsKeyPressed(KEY_Z)) {
    undoGameState();
  }
}


//* Lógica de movimiento */

/**
 * @brief Actualiza el estado actual del juego aplicando efectos, detectando
 * reglas o moviendo a los controlables.
 */
void Game::update() {
  if (!keyWasPressed) return;
  saveGameState();

  bool anyTextMoved = false;
  std::set<Entity> moved;

  for (Entity e : controllables) {
    Position& pos = positions[e];
    PlayerData& pdata = playersData[e];

    int newRow = pos.row + pdata.dir.dRow;
    int newCol = pos.col + pdata.dir.dCol;

    if (!inBoundaries(newRow, newCol)) {
      continue;
    }

    // Detectar si habrá movimiento de algún texto antes de mover
    if (willMoveText(pos.row, pos.col, pdata.dir.dRow, pdata.dir.dCol)) {
      anyTextMoved = true;
    }

    if (canMoveChain(newRow, newCol, pdata.dir.dRow, pdata.dir.dCol)) {
      moveChain(pos.row, pos.col, pdata.dir.dRow, pdata.dir.dCol, &moved);

      // Después del movimiento, reconstruir mapa
      if (!moved.empty()) {
        rebuildMapFromPositions();
      }
    }

    updatePlayerDir(e, 0, 0);
  }

  
    rules.clear();
    attributes.clear();
    controllables.clear();
    playersData.clear();

    for (int r = 0; r < (int)map.size(); ++r) {
      for (int c = 0; c < (int)map[0].size(); ++c) {
        wordHandler(r, c);
      }
    }
    applyRules();
  

  checkSpecialEffects();

  keyWasPressed = false;
}

/**
 * @brief Actualiza la dirección de un controlable.
 * @param e Entidad cuya dirección se va a modificar.
 * @param dRow Cambio de dirección en las filas.
 * @param dCol Cambio de dirección en las columnas.
 */
void Game::updatePlayerDir(Entity e, int dRow, int dCol) {
  if (playersData.count(e)) {
    playersData[e].dir.dRow = dRow;
    playersData[e].dir.dCol = dCol;
  }
}

/**
 * @brief Detecta si en una cadena de movimientos se empujará una entidad
 * tipo palabra.
 * 
 * @param row Posición inicial en las filas.
 * @param col Posición inicial en las columnas.
 * @param dRow Cambio de direccion en las filas.
 * @param dCol Cambio de direccion en las columnas.
 * 
 * @return `true` si moverá una palabra, de lo contrario devuelve `false`.
 */
bool Game::willMoveText(int row, int col, int dRow, int dCol) const {
  // Empieza desde la posicion a moverse.
  int r = row + dRow;
  int c = col + dCol;

  // Analiza la cadena.
  while (r >= 0 && r < (int)map.size() && c >= 0 && c < (int)map[0].size()) {
    // Extrae las entidades de la posicion a moverse.
    std::vector<Entity> entities = this->idFromPos(r, c);
    if (entities.empty()) return false;

    bool foundText = false;
    for (Entity e : entities) {
      if (attributes.count(e) && attributes.at(e).isInert) continue;
      std::string tag = tags.at(e).tag;
      bool isTextEntity = isText(r, c);
      bool isPushable = (attributes.count(e) && attributes.at(e).isPush)
        || isTextEntity;

      if (isTextEntity) return true;
      if (attributes.count(e) && attributes.at(e).isStop) return false;
      if (!isPushable) return false;

      foundText = true;
    }

    if (!foundText) return false;
    r += dRow;
    c += dCol;
  }

  return false;
}

/**
 * @brief Detecta si puede empujar una cadena de objetos con base a sus
 * atributos en un momento dado.
 * 
 * @param row Posición inicial en las filas.
 * @param col Posición inicial en las columnas.
 * @param dRow Cambio de dirección en las filas.
 * @param dCol Cambio de dirección en las columnas.
 * 
 * @return `true` si puede realizar el movimiento, de lo contrario devuelve 
 * `false`.
 */
bool Game::canMoveChain(int row, int col, int dRow, int dCol) {
  if (!inBoundaries(row, col)) return false;

  // Extrae las entidades en la celda [row, col].
  std::vector<Entity> entities = idFromPos(row, col);
  if (entities.empty()) return true;

  // Recorre cada entidad en la celda [row, col]
  for (Entity e : entities) {
    // Si es una inerte, entonces no la procesa. No interesa para la logica.
    if (attributes.count(e) && attributes.at(e).isInert) continue;

    // Verifica si es un objeto _t (palabra).
    bool isTextEntity = isText(row, col);

    // Verifica si es un objeto con isPush = true.
    bool isPushable = (attributes.count(e) && attributes.at(e).isPush)
      || isTextEntity;

    // Verifica si es un objeto con isStop = true.
    bool isStop = attributes.count(e) && attributes.at(e).isStop;

    if (isStop) return false;

    if (isPushable) {
      int nextRow = row + dRow;
      int nextCol = col + dCol;
      return canMoveChain(nextRow, nextCol, dRow, dCol);
    }

    if (!controllables.count(e)) {
      return true;
    }
  }

  return true;
}

/**
 * @brief Mueve una cadena de objetos recursivamente.
 * 
 * @param row Posición inicial en las filas.
 * @param col Posición inicial en las columnas.
 * @param dRow Cambio de dirección en las filas.
 * @param dCol Cambio de dirección en las columnas.
 * @param moved Entidades que ya se movieron en un frame.
 */
void Game::moveChain(int row, int col, int dRow, int dCol,
  std::set<Entity>* moved) {
  // Extrae las entidades de la posición inicial.
  std::vector<Entity> entities = idFromPos(row, col);
  if (entities.empty()) return;

  // Determina cual es la siguiente posición.
  int newRow = row + dRow;
  int newCol = col + dCol;
  if (!inBoundaries(newRow, newCol)) return;

  // Verifica quienes se van a mover.
  // Se verifica a sí mismo y las entidades afectadas por el movimiento.
  for (Entity e : entities) {
    if (moved->count(e)) continue;
    if (attributes.count(e) && attributes[e].isInert) continue;

    bool isTextEntity = isText(row, col);
    bool isPushable = (attributes.count(e) && attributes[e].isPush)
      || isTextEntity;

    if (isObject(newRow, newCol)) {
      std::vector<Entity> targetEntities = idFromPos(newRow, newCol);
      for (Entity target : targetEntities) {
        if (attributes.count(target) && attributes[target].isInert) continue;

        bool isTargetText = isText(newRow, newCol);
        bool isTargetPush = (attributes.count(target)
          && attributes[target].isPush) || isTargetText;

        if (isTargetPush) {
          moveChain(newRow, newCol, dRow, dCol, moved);
        }
      }
    }

    // Maneja el caso en donde un controlable se superpone a una palabra.
    // Evita que se "trague" a la palabra y se mueva junto a ella.
    bool isControllable = controllables.count(e);
    bool shouldMove = false;

    if (isControllable) {
      shouldMove = true;
    } else if (isPushable) {
      // Revisa si NO hay entidades controlables en la celda además de sí misma.
      std::vector<Entity> others = idFromPos(row, col);
      bool hasControllableAbove = false;

      for (Entity other : others) {
        if (other != e && controllables.count(other)) {
          hasControllableAbove = true;
          break;
        }
      }

      // Solo se mueve si NO hay alguien encima.
      if (!hasControllableAbove) {
        shouldMove = true;
      }
    }

    if (shouldMove) {
      positions[e].row = newRow;
      positions[e].col = newCol;
      moved->insert(e);
    }
  }
}

/**
 * @brief Verifica si algun efecto especial (Win, defeat, sink, melt) fue ocasionado.
 */
void Game::checkSpecialEffects() {
  // Verificar si algún jugador ha ganado
  for (Entity e : controllables) {
    if (gameWon || !positions.count(e)) continue;
    const Position& pos = positions[e];

    std::vector<Entity> others = idFromPos(pos.row, pos.col);
    for (Entity other : others) {
      if (e == other) continue;
      if (attributes.count(other) && attributes.at(other).isWin) {
        gameWon = true;
        return;
      }
    }
  }

  // Verificar si algún jugador ha sido derrotado
  std::vector<Entity> toRemove;
  for (Entity e : controllables) {
    if (!positions.count(e)) continue;
    const Position& pos = positions[e];

    std::vector<Entity> others = idFromPos(pos.row, pos.col);
    for (Entity other : others) {
      if (e == other) continue;
      if (attributes.count(other) && attributes.at(other).isDefeat) {
        std::cout << "Entidad " << e << " derrotada\n";
        toRemove.push_back(e);
      }
    }
  }

  for (Entity e : toRemove) {
    positions.erase(e);
    playersData.erase(e);
    controllables.erase(e);
    tags.erase(e);
    renders.erase(e);
    attributes.erase(e);
  }

  // Verificar si alguna entidad cayó en un objeto SINK
  std::set<Entity> sinkToRemove;

  for (const auto& [e, pos] : positions) {
    std::vector<Entity> others = idFromPos(pos.row, pos.col);
    for (Entity other : others) {
      if (e == other) continue;
      bool sinkInvolved = (attributes.count(e) && attributes.at(e).isSink)
                        || (attributes.count(other) && attributes.at(other).isSink);
      if (sinkInvolved) {
        sinkToRemove.insert(e);
        sinkToRemove.insert(other);
      }
    }
  }

  for (Entity e : sinkToRemove) {
    positions.erase(e);
    playersData.erase(e);
    controllables.erase(e);
    tags.erase(e);
    renders.erase(e);
    attributes.erase(e);
  }

    // Verificar si entidades con MELT tocan a una HOT
  std::set<Entity> meltToRemove;

  for (const auto& [e, pos] : positions) {
    if (!attributes.count(e) || !attributes[e].isMelt) continue;

    std::vector<Entity> others = idFromPos(pos.row, pos.col);
    for (Entity other : others) {
      if (e == other) continue;
      if (attributes.count(other) && attributes[other].isHot) {
        meltToRemove.insert(e);
        break; // Basta con que toque una HOT
      }
    }
  }

  for (Entity e : meltToRemove) {
    positions.erase(e);
    playersData.erase(e);
    controllables.erase(e);
    tags.erase(e);
    renders.erase(e);
    attributes.erase(e);
  }

}

/**
 * @brief Limpia el mapa y lo reconstruye desde positions y tags
 */
void Game::rebuildMapFromPositions() {
  // Limpia el mapa y lo reconstruye desde positions y tags
  for (auto& row : map)
    for (auto& cell : row)
      cell = "EMPTY";

  for (const auto& [e, pos] : positions) {
    if (tags.count(e)) {
      map[pos.row][pos.col] = tags[e].tag;
    }
  }
}

//* Drawing */

/**
 * @brief Método principal de dibujado de gráficos.
 * 
 * Este método inicia el proceso de renderizado del frame actual. 
 * Limpia la pantalla, luego llama a funciones auxiliares para 
 * dibujar el mapa del juego y las entidades controlables, y finalmente 
 * termina el dibujo.
 */
void Game::draw() {
  BeginDrawing();
  ClearBackground(BLACK);
  drawMap();
  drawControllables();

  if (gameWon) {
    DrawText("¡Ganaste!", screenW / 2 - MeasureText("¡Ganaste!", 40) / 2, screenH / 2 - 20, 40, YELLOW);
  }

  EndDrawing();
}

/**
 * @brief Dibuja el mapa a partir del piso, posteriormente dibuja las entidades
 * visibles, exceptuando a los controlables.
 */
void Game::drawMap() {
  // Dibuja todo el piso si existe un tile ID para "EMPTY"
  if (tileIDs.count("EMPTY")) {
    for (int r = 0; r < (int)map.size(); ++r) {
      for (int c = 0; c < (int)map[0].size(); ++c) {
        drawTile(tileIDs.at("EMPTY"), r, c);
      }
    }
  }

  // Ordenar antes de dibujar (si no se ha hecho antes de frame)
  //sortEntities();

  // Dibuja las entidades en orden de prioridad
  for (Entity e : renderOrder) {
    if (!positions.count(e)) continue;
    if (!tags.count(e)) continue;
    if (!renders.count(e)) continue;

    const Position& pos = positions[e];
    const std::string& tag = tags[e].tag;

    if (tag != "EMPTY" && tileIDs.count(tag)) {
      drawTile(renders[e].spriteId, pos.row, pos.col);
    }
  }
}

/**
 * @brief Dibuja a los controlables sobre el mapa.
 */
void Game::drawControllables() {
  // Esta función podría no ser necesaria si drawMap() ya dibuja todo
  for (Entity e : controllables) {
    if (positions.count(e) && renders.count(e)) {
      const Position& pos = positions.at(e);
      const Renderable& rend = renders.at(e);
      drawTile(rend.spriteId, pos.row, pos.col);
    }
  }
}

/**
 * @brief Dibuja un tile en el mapa.
 * 
 * @param id ID dentro del spritesheet.
 * @param row Fila en la que se va a dibujar el tile.
 * @param col Columna en la que se va a dibujar el tile.
 */
void Game::drawTile(int id, int row, int col) {
  Rectangle src = {
    (float)((id % tiles.cols) * tiles.width),
    (float)((id / tiles.cols) * tiles.height),
    (float)tiles.width,
    (float)tiles.height
  };

  Rectangle dst = {
    (float)(col * cellW),
    (float)(row * cellH),
    (float)cellW,
    (float)cellH
  };

  DrawTexturePro(tiles.texture, src, dst, Vector2{0, 0}, 0, WHITE);
}


//* Gestor de estados previos */

/**
 * @brief Almacena un estado de juego en un momento dado.
 */
void Game::saveGameState() {
  GameState snapshot;
  snapshot.positions = positions;
  snapshot.tags = tags;
  snapshot.attributes = attributes;
  snapshot.playersData = playersData;
  snapshot.renders = renders;
  snapshot.controllables = controllables;
  snapshot.rules = rules;
  snapshot.map = map;

  history.push_back(snapshot);
}

/**
 * @brief Regresa el juego a un estado previo.
 */
void Game::undoGameState() {
  if (history.empty()) return;

  GameState snapshot = history.back();
  history.pop_back();

  positions = snapshot.positions;
  tags = snapshot.tags;
  attributes = snapshot.attributes;
  playersData = snapshot.playersData;
  renders = snapshot.renders;
  controllables = snapshot.controllables;
  rules = snapshot.rules;
  map = snapshot.map;
}


//* Manejo de reglas */

/**
 * @brief Limpia, detecta y activa las reglas del juego en un momento dado.
 */
void Game::applyRules() {
  attributes.clear();
  controllables.clear();
  playersData.clear();

  std::vector<std::pair<std::string, std::string>> transformations;

  // Guardar reglas
  for (const auto& [subject, properties] : rules) {
    for (const std::string& property : properties) {
      if (subject == "EMPTY") continue;

      std::string objectTag = subject;
      if (subject.size() > 2 && subject.compare(subject.size() - 2, 2, "_t") == 0) {
        objectTag = subject.substr(0, subject.size() - 2);
        if (objectTag == "IS" || objectTag == "AND") {
          return;
        }
      }

      if (property == "YOU" || property == "WIN" || property == "STOP" || 
          property == "PUSH" || property == "HOT" || property == "SINK" || 
          property == "DEFEAT" || property == "MELT") {
        // Se aplicarán más adelante
        continue;
      } else {
        std::string cleanProperty = property;
        if (property.size() > 2 && property.compare(property.size() - 2, 2, "_t") == 0) {
          cleanProperty = property.substr(0, property.size() - 2);
        }
        transformations.emplace_back(objectTag, cleanProperty);
      }
    }
  }
  // Aplicar transformaciones primero
  for (const auto& [from, to] : transformations) {
    for (auto& [e, tag] : tags) {
      if (tag.tag == from) {
        tag.tag = to;
        if (tileIDs.count(to)) {
          renders[e].spriteId = tileIDs[to];
        }
        // Limpia atributos previos (se asignarán como si fueran 'to')
        attributes[e] = Attributes();
      }
    }
  }

  // Re-aplicar todas las reglas de propiedades según el tag actual
  for (const auto& [subject, properties] : rules) {
    for (const std::string& property : properties) {
      std::string objectTag = subject;
      if (subject.size() > 2 && subject.compare(subject.size() - 2, 2, "_t") == 0) {
        objectTag = subject.substr(0, subject.size() - 2);
      }

      for (const auto& [e, tag] : tags) {
        if (tag.tag == objectTag) {
          attributes[e].isInert = false;

          if (property == "YOU") {
            controllables.insert(e);
            playersData[e] = PlayerData{positions[e], Direction{0, 0}};
          } else if (property == "STOP") {
            attributes[e].isStop = true;
          } else if (property == "PUSH") {
            attributes[e].isPush = true;
          } else if (property == "WIN") {
            attributes[e].isWin = true;
          } else if (property == "HOT") {
            attributes[e].isHot = true;
          } else if (property == "SINK") {
            attributes[e].isSink = true;
          } else if (property == "DEFEAT") {
            attributes[e].isDefeat = true;
          } else if (property == "MELT") {
            attributes[e].isMelt = true;
          }
          }
        }
      }
    }

  // Todos los *_t son PUSH
  for (const auto& [e, tag] : tags) {
    const std::string& t = tag.tag;
    if (t.size() > 2 && t.compare(t.size() - 2, 2, "_t") == 0) {
      attributes[e].isPush = true;
      attributes[e].isInert = false;
    }
  }

  // Crear atributos vacíos para entidades que no tienen
  for (const auto& [e, tag] : tags) {
    if (controllables.count(e)) continue;
    if (!attributes.count(e)) {
      attributes[e] = Attributes();
    }
  }

  printContainers();
}

/**
 * @brief Detecta si hay alguna regla activa partiendo desde una posición dada.
 * @param row Fila desde la cual se empieza a analizar.
 * @param columna Columna desde la cual se empieza a analizar.
 */
void Game::wordHandler(int row, int col) {
  std::string subject = extractWord(row, col);

  // Solo procesar si subject es palabra válida
  if (subject == "EMPTY" || !isWord(subject)) return;
  if (subject == "IS_t" || subject == "AND_t") return;

  // Reglas horizontales desde (row, col)
  for (int c = col + 1; c + 1 < (int)map[0].size(); c += 2) {
    std::string verb = extractWord(row, c);
    std::string property = extractWord(row, c + 1);

    if (verb != "IS_t") break;
    if (!isWord(property)) break;

    std::string propertyStr = wordToProperty(property);
    if (!propertyStr.empty()) {
      rules[subject].push_back(propertyStr);
      std::cout << "Regla detectada: " << subject << " IS " << propertyStr << "\n";
    }
  }

  // Reglas verticales desde (row, col)
  for (int r = row + 1; r + 1 < (int)map.size(); r += 2) {
    std::string verb = extractWord(r, col);
    std::string property = extractWord(r + 1, col);

    if (verb != "IS_t") break;
    if (!isWord(property)) break;

    std::string propertyStr = wordToProperty(property);
    if (!propertyStr.empty()) {
      rules[subject].push_back(propertyStr);
      std::cout << "Regla detectada: " << subject << " IS " << propertyStr << "\n";
    }
  }
}


//* Utility */

/**
 * @brief Determina si un tag corresponde a una palabra del juego.
 * @param identifier Tag a comparar.
 * 
 * @return `true` si es palabra, de lo contrario `false`.
 */
bool Game::isWord(const std::string& identifier) const {
  static const std::set<std::string> wordSet = {
    "BABA_t", "ROCK_t", "WALL_t", "FLAG_t",
    "IS_t", "YOU_t", "WIN_t", "PUSH_t", "STOP_t",
    "HOT_t", "SINK_t", "DEFEAT_t", "MELT_t",
    "WATER_t", "LAVA_t", "SKULL_t"
  };
  return wordSet.count(identifier);
}

/**
 * @brief Determina si en una coordenada existe alguna entidad diferente
 * de EMPTY.
 * 
 * @param row Fila a analizar.
 * @param col Columna a analizar.
 * 
 * @return `true` si es entidad diferente de EMPTY, de lo contrario `false`.
 */
bool Game::isObject(int row, int col) const {
  // Devuelve true si hay cualquier entidad en la celda (excepto EMPTY)
  for (const auto& [e, pos] : positions) {
    if (pos.row == row && pos.col == col) {
      std::string tag = tags.at(e).tag;
      if (tag != "EMPTY") {
        return true;
      }
    }
  }
  return false;
}

/**
 * @brief Determina si en una coordenada hay una palabra.
 * 
 * @param row Fila a analizar.
 * @param col Columna a analizar.
 * 
 * @return `true` si hay una palabra, de lo contrario `false`.
 */
bool Game::isText(int row, int col) const {
  // Devuelve true si la entidad en esa celda tiene tag terminado en "_t"
  for (const auto& [e, pos] : positions) {
    if (pos.row == row && pos.col == col) {
      std::string tag = tags.at(e).tag;
      if (tag.size() > 2 && tag.compare(tag.size() - 2, 2, "_t") == 0) {
        return true;
      }
    }
  }
  return false;
}

/**
 * @brief Obtiene el ID de las entidades en una coordenada.
 * 
 * @param row Fila a analizar.
 * @param col Columna a analizar.
 * 
 * @return Vector de IDs.
 */
std::vector<Entity> Game::idFromPos(int row, int col) const {
  std::vector<Entity> entities;
  for (const auto& [e, pos] : positions) {
    if (pos.row == row && pos.col == col) {
      entities.push_back(e);
    }
  }
  return entities;
}

/**
 * @brief Obtiene las tags de las entidades en una coordenada.
 * 
 * @param row Fila a analizar.
 * @param col Columna a analizar.
 * 
 * @return Vector de tags.
 */
std::vector<std::string> Game::tagFromPos(int row, int col) const {
  std::vector<std::string> result;

  for (const auto& [e, pos] : positions) {
    if (pos.row == row && pos.col == col) {
      auto it = tags.find(e);
      if (it != tags.end()) {
        result.push_back(it->second.tag);
      }
    }
  }

  if (result.empty()) {
    result.push_back("EMPTY");
  }

  return result;
}

/**
 * @brief Obtiene la palabra existente en una coordenada.
 * 
 * @param row Fila a analizar.
 * @param col Columna a analizar.
 * 
 * @return Palabra presente en la coordenada, de lo contrario `EMPTY`.
 */
std::string Game::extractWord(int row, int col) const {
  std::vector<std::string> tags = this->tagFromPos(row, col);
  for (size_t i = 0; i < tags.size(); ++i) {
    if (this->isWord(tags[static_cast<int>(i)]))
      return tags[static_cast<int>(i)];
  }
  return "EMPTY";
}

/**
 * @brief Transforma un tag de tipo palabra a uno de tipo atributo.
 * 
 * @param word Tag a transformar.
 * @return Tag transformado.
 */
std::string Game::wordToProperty(const std::string& word) const {
  if (word == "YOU_t") return "YOU";
  if (word == "WIN_t") return "WIN";
  if (word == "STOP_t") return "STOP";
  if (word == "PUSH_t") return "PUSH";
  if (word == "HOT_t") return "HOT";
  if (word == "MELT_t") return "MELT";
  if (word == "SINK_t") return "SINK";
  if (word == "DEFEAT_t") return "DEFEAT";
  if (word == "BABA_t") return "BABA";
  if (word == "FLAG_t") return "FLAG";
  if (word == "ROCK_t") return "ROCK";
  if (word == "WALL_t") return "WALL";
  if (word == "LAVA_t") return "LAVA";
  if (word == "WATER_t") return "WATER";
  if (word == "SKULL_t") return "SKULL";
  return "";
}

/**
 * @brief Determina si una coordenada se encuentra dentro los límites del mapa.
 * 
 * @param row Fila a analizar.
 * @param col Columna a analizar.
 * 
 * @return `true` si esta dentro de los límites, de lo contrario `false`.
 */
bool Game::inBoundaries(int row, int col) const {
  if (row < 0 || row >= (int)map.size() || col < 0
    || col >= (int)map[0].size()) {
    return false;
  }
  return true;
}

/**
 * @brief Imprime un dump en consola con la información del juego.
 */
void Game::printContainers() const {
    std::cout << "\n=== GAME CONTAINERS DUMP ===\n";

    // Recolectar todas las entidades únicas de forma segura
    std::set<Entity> allEntities;
    for (const auto& pair : positions) allEntities.insert(pair.first);
    for (const auto& pair : tags) allEntities.insert(pair.first);
    for (const auto& pair : attributes) allEntities.insert(pair.first);
    for (const auto& pair : playersData) allEntities.insert(pair.first);
    for (const auto& pair : renders) allEntities.insert(pair.first);
    for (Entity e : controllables) allEntities.insert(e);

    std::cout << "Total entities detected across all containers: "
      << allEntities.size() << "\n\n";

    // Estadísticas de cada contenedor
    std::cout << "Container sizes:\n";
    std::cout << "- positions:    " << positions.size() << "\n";
    std::cout << "- tags:         " << tags.size() << "\n";
    std::cout << "- attributes:   " << attributes.size() << "\n";
    std::cout << "- playersData:  " << playersData.size() << "\n";
    std::cout << "- renders:      " << renders.size() << "\n";
    std::cout << "- controllables:" << controllables.size() << "\n\n";

    // Imprimir cada entidad con sus datos
    for (Entity e : allEntities) {
        std::cout << "Entity " << e << ":\n";

        // Position
        auto posIt = positions.find(e);
        if (posIt != positions.end()) {
            std::cout << "  Position: (" << posIt->second.row << ", "
              << posIt->second.col << ")\n";
        } else {
            std::cout << "  Position: MISSING\n";
        }

        // Tag
        auto tagIt = tags.find(e);
        if (tagIt != tags.end()) {
            std::cout << "  Tag: \"" << tagIt->second.tag << "\"\n";
        } else {
            std::cout << "  Tag: MISSING\n";
        }

        // Attributes
        auto attrIt = attributes.find(e);
        if (attrIt != attributes.end()) {
            const Attributes& a = attrIt->second;
            std::cout << "  Attributes: ["
                      << "INERT=" << a.isInert << " "
                      << "WIN=" << a.isWin << " "
                      << "STOP=" << a.isStop << " "
                      << "PUSH=" << a.isPush << " "
                      << "HOT=" << a.isHot << " "
                      << "SINK=" << a.isSink << " "
                      << "DEFEAT=" << a.isDefeat << "]\n";
        } else {
            std::cout << "  Attributes: NONE\n";
        }

        // PlayerData
        auto pdIt = playersData.find(e);
        if (pdIt != playersData.end()) {
            std::cout << "  PlayerData: pos(" << pdIt->second.pos.row << ","
                      << pdIt->second.pos.col << ") dir("
                      << pdIt->second.dir.dRow << ","
                      << pdIt->second.dir.dCol << ")\n";
        }

        // Renderable
        auto rendIt = renders.find(e);
        if (rendIt != renders.end()) {
            std::cout << "  Renderable: spriteId="
              << rendIt->second.spriteId << "\n";
        }

        // Controllable
        if (controllables.count(e)) {
            std::cout << "  CONTROLLABLE\n";
        }

        // Reglas que afectan a esta entidad (por etiqueta)
        if (tagIt != tags.end()) {
            const std::string& tag = tagIt->second.tag;
            for (const auto& [subject, props] : rules) {
              if (subject == tag) {
                for (const auto& property : props) {
                  std::cout << "  Rule: " << subject << " IS " << property << "\n";
                }
              }
            }
        }

        std::cout << std::endl;
    }

    // Imprimir reglas globales
    std::cout << "\nGlobal Rules:\n";
    for (const auto& [subject, props] : rules) {
      for (const auto& property : props) {
        std::cout << "- " << subject << " IS " << property << "\n";
      }
    }

    // Imprimir configuración de tiles
    std::cout << "\nTile Configuration:\n";
    std::cout << "Texture: " << (tiles.texture.id ? "LOADED" : "MISSING")
      << "\n";
    std::cout << "Tile size: " << tiles.width << "x" << tiles.height << "\n";
    std::cout << "Grid: " << tiles.rows << " rows, " << tiles.cols << " cols\n";

    std::cout << "\nTile Mappings:\n";
    for (const auto& mapping : tileIDs) {
        std::cout << "\"" << mapping.first << "\" -> " << mapping.second
          << "\n";
    }

    for (int r = 0; r < (int)map.size(); ++r) {
      for (int c = 0; c < (int)map[0].size(); ++c) {
        std::cout << map[r][c] << " ";
      }
      std::cout << "\n";
    }

    std::cout << "=== END OF DUMP ===\n\n";
}

/**
 * @brief Reorganiza las entidades para la renderizacion.
 */
void Game::sortEntities() {
  std::vector<std::pair<int, Entity>> sortedList;

  for (const auto& [e, render] : renders) {
    int priority = 6;  // Default: lo menos prioritario
    const bool hasTag = tags.count(e);
    const std::string tag = hasTag ? tags.at(e).tag : "";

    if (tag == "EMPTY") {
      priority = 0;
    }
    else if (attributes.count(e) && attributes.at(e).isInert) {
      priority = 1;
    }
    else if (attributes.count(e) && (
      attributes.at(e).isStop || attributes.at(e).isWin || attributes.at(e).isHot ||
      attributes.at(e).isSink || attributes.at(e).isDefeat || attributes.at(e).isMelt)) {
      priority = 2;
    }
    else if (attributes.count(e) && attributes.at(e).isPush) {
      priority = 3;
    }
    else if (!tag.empty() && tag.size() > 2 && tag.substr(tag.size() - 2) == "_t") {
      priority = 4;
    }
    else if (controllables.count(e)) {
      priority = 5;
    }

    sortedList.emplace_back(priority, e);
  }

  std::sort(sortedList.begin(), sortedList.end(), [](const auto& a, const auto& b) {
    return a.first < b.first;
  });

  renderOrder.clear();
  for (const auto& [_, entity] : sortedList) {
    renderOrder.push_back(entity);
  }
}

/**
 * @brief Verifica si el usuario gano. y determina el comportamiento a seguir del juego.
 */
void Game::handleWinInput() {
  if (IsKeyPressed(KEY_R)) {
    positions.clear();
    tags.clear();
    attributes.clear();
    playersData.clear();
    renders.clear();
    controllables.clear();
    history.clear();
    rules.clear();
    map.clear();
    renderOrder.clear();

    nextEntity = 0;
    gameWon = false;
    exitToMenu = false;
    keyWasPressed = false;
    loadLevel(currentLevelPath);
    gameWon = false;
  } else if (IsKeyPressed(KEY_M)) {
    exitToMenu = true;
  }
}

/**
 * @brief Muestra al usuario un mensaje de victoria.
 */
void Game::drawWinScreen() {
  BeginDrawing();
  ClearBackground(DARKPURPLE);

  DrawText("¡Ganaste!", GetScreenWidth() / 2 - MeasureText("¡Ganaste!", 40) / 2, 100, 40, YELLOW);
  DrawText("Presiona R para reiniciar", GetScreenWidth() / 2 - MeasureText("Presiona R para reiniciar", 20) / 2, 200, 20, WHITE);
  DrawText("Presiona M para volver al menú", GetScreenWidth() / 2 - MeasureText("Presiona M para volver al menú", 20) / 2, 240, 20, WHITE);

  EndDrawing();
}