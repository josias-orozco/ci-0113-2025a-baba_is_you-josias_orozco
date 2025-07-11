// Copyright 2025 Josías Orozco <josias.orozco@ucr.ac.cr>
// Esteban Higuera <esteban.higuera@ucr.ac.cr> CC-BY-4.0
#include "Game.hpp"

//* Métodos principales */
void Game::init() {
  this->title = "BABA IS YOU";
  this->screenW = 500;
  this->screenH = 500;
  this->fps = 60;

  InitWindow(this->screenW, this->screenH, this->title.c_str());
  SetTargetFPS(this->fps);
  this->loadLevel("./assets/data/level01.txt");
  this->loadTextures();
  this->printContainers();
}

void Game::run() {
  while (!WindowShouldClose()) {
    handleInput();
    update();
    draw();
  }
}

void Game::destroy() {
  CloseWindow();
}


//* Carga de nivel */
void Game::loadTextures() {
  Image image = LoadImage("./assets/images/sprite_sheet.png");
  tiles.texture = LoadTextureFromImage(image);
  UnloadImage(image);

  this->tiles.rows = 1;
  this->tiles.cols = 8;
  this->tiles.width = 24;
  this->tiles.height = 24;
}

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

  if (anyTextMoved) {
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
  }

  keyWasPressed = false;
}

void Game::updatePlayerDir(Entity e, int dRow, int dCol) {
  if (playersData.count(e)) {
    playersData[e].dir.dRow = dRow;
    playersData[e].dir.dCol = dCol;
  }
}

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
void Game::draw() {
  BeginDrawing();
  ClearBackground(BLACK);
  drawMap();
  drawControllables();
  EndDrawing();
}

void Game::drawMap() {
  // Dibuja todo el piso si existe un tile ID para "EMPTY"
  if (tileIDs.count("EMPTY")) {
    for (int r = 0; r < (int)map.size(); ++r) {
      for (int c = 0; c < (int)map[0].size(); ++c) {
        drawTile(tileIDs.at("EMPTY"), r, c);
      }
    }
  }

  // Dibuja las entidades visibles
  for (const auto& [e, rend] : renders) {
    if (positions.find(e) == positions.end()) continue;
    const std::string& tag = tags.at(e).tag;
    if (tag != "EMPTY" && tileIDs.count(tag)) {
      const Position& pos = positions.at(e);
      drawTile(tileIDs.at(tag), pos.row, pos.col);
    }
  }
}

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
void Game::applyRules() {
  attributes.clear();
  controllables.clear();
  playersData.clear();

  for (const auto& [subject, property] : rules) {
    if (subject == "EMPTY") continue;

    std::string objectTag = subject;
    if (subject.size() > 2 && subject.compare(subject.size() - 2, 2, "_t")
      == 0) {
      objectTag = subject.substr(0, subject.size() - 2);
    }


    // Manejar casos.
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
        }
      }
    }
  }

  for (const auto& [e, tag] : tags) {
    const std::string& t = tag.tag;
    if (t.size() > 2 && t.compare(t.size() - 2, 2, "_t") == 0) {
      attributes[e].isPush = true;
      attributes[e].isInert = false;
    }
  }

  for (const auto& [e, tag] : tags) {
    if (controllables.count(e)) continue;
    if (!attributes.count(e)) {
      attributes[e] = Attributes();
    }
  }
  printContainers();
}

void Game::wordHandler(int row, int col) {
  std::string subject = extractWord(row, col);

  // Solo procesar si subject es palabra válida
  if (subject == "EMPTY" || !isWord(subject)) return;

  // Regla horizontal
  if (col + 2 < (int)map[0].size()) {
    std::string verb = extractWord(row, col + 1);
    std::string property = extractWord(row, col + 2);

    if (isWord(verb) && verb == "IS_t" && isWord(property)) {
      std::string propertyStr = wordToProperty(property);
      if (!propertyStr.empty()) {
        rules[subject] = propertyStr;
        std::cout << "Regla detectada: " << subject << " IS " << propertyStr
          << "\n";
      }
    }
  }

  // Regla vertical
  if (row + 2 < (int)map.size()) {
    std::string verb = extractWord(row + 1, col);
    std::string property = extractWord(row + 2, col);

    if (isWord(verb) && verb == "IS_t" && isWord(property)) {
      std::string propertyStr = wordToProperty(property);
      if (!propertyStr.empty()) {
        rules[subject] = propertyStr;
        std::cout << "Regla detectada: " << subject << " IS " << propertyStr
          << "\n";
      }
    }
  }
}


//* Efectos */
void Game::isWin(const std::string& receiver) {
  for (size_t i = 0; i < map.size(); ++i) {
    for (size_t j = 0; j < map[0].size(); ++j) {
      std::vector<Entity> ids = idFromPos(i, j);

      for (size_t k = 0; k < ids.size(); ++k) {
        Entity id = ids[static_cast<int>(k)];
        std::string tag = this->tags[id].tag;

        if (tag == receiver) {
          attributes[id].isWin = true;
        }
      }
    }
  }
}

void Game::isStop(const std::string& receiver) {
  for (size_t i = 0; i < map.size(); ++i) {
    for (size_t j = 0; j < map[0].size(); ++j) {
      std::vector<Entity> ids = idFromPos(i, j);

      for (size_t k = 0; k < ids.size(); ++k) {
        Entity id = ids[static_cast<int>(k)];
        std::string tag = this->tags[id].tag;

        if (tag == receiver) {
          attributes[id].isStop = true;
        }
      }
    }
  }
}

void Game::isPush(const std::string& receiver) {
  for (size_t i = 0; i < map.size(); ++i) {
    for (size_t j = 0; j < map[0].size(); ++j) {
      std::vector<Entity> ids = idFromPos(i, j);

      for (size_t k = 0; k < ids.size(); ++k) {
        Entity id = ids[static_cast<int>(k)];
        std::string tag = this->tags[id].tag;

        if (tag == receiver) {
          attributes[id].isPush = true;
        }
      }
    }
  }
}

void Game::isHot(const std::string& receiver) {
  for (size_t i = 0; i < map.size(); ++i) {
    for (size_t j = 0; j < map[0].size(); ++j) {
      std::vector<Entity> ids = idFromPos(i, j);

      for (size_t k = 0; k < ids.size(); ++k) {
        Entity id = ids[static_cast<int>(k)];
        std::string tag = this->tags[id].tag;

        if (tag == receiver) {
          attributes[id].isHot = true;
        }
      }
    }
  }
}

void Game::isSink(const std::string& receiver) {
  for (size_t i = 0; i < map.size(); ++i) {
    for (size_t j = 0; j < map[0].size(); ++j) {
      std::vector<Entity> ids = idFromPos(i, j);

      for (size_t k = 0; k < ids.size(); ++k) {
        Entity id = ids[static_cast<int>(k)];
        std::string tag = this->tags[id].tag;

        if (tag == receiver) {
          attributes[id].isSink = true;
        }
      }
    }
  }
}

void Game::isDefeat(const std::string& receiver) {
  for (size_t i = 0; i < map.size(); ++i) {
    for (size_t j = 0; j < map[0].size(); ++j) {
      std::vector<Entity> ids = idFromPos(i, j);

      for (size_t k = 0; k < ids.size(); ++k) {
        Entity id = ids[static_cast<int>(k)];
        std::string tag = this->tags[id].tag;

        if (tag == receiver) {
          attributes[id].isDefeat = true;
        }
      }
    }
  }
}


//* Utility */
bool Game::isWord(const std::string& identifier) const {
  static const std::set<std::string> wordSet = {
    "BABA_t", "ROCK_t", "WALL_t", "FLAG_t",
    "IS_t", "YOU_t", "WIN_t", "PUSH_t", "STOP_t",
    "HOT_t", "SINK_t", "DEFEAT_t"
  };
  return wordSet.count(identifier);
}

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

std::vector<Entity> Game::idFromPos(int row, int col) const {
  std::vector<Entity> entities;
  for (const auto& [e, pos] : positions) {
    if (pos.row == row && pos.col == col) {
      entities.push_back(e);
    }
  }
  return entities;
}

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

std::string Game::extractWord(int row, int col) const {
  std::vector<std::string> tags = this->tagFromPos(row, col);
  for (size_t i = 0; i < tags.size(); ++i) {
    if (this->isWord(tags[static_cast<int>(i)]))
      return tags[static_cast<int>(i)];
  }
  return "EMPTY";
}

std::string Game::wordToProperty(const std::string& word) {
  if (word == "YOU_t") return "YOU";
  if (word == "WIN_t") return "WIN";
  if (word == "STOP_t") return "STOP";
  if (word == "PUSH_t") return "PUSH";
  if (word == "HOT_t") return "HOT";
  if (word == "SINK_t") return "SINK";
  if (word == "DEFEAT_t") return "DEFEAT";
  return "";
}

bool Game::inBoundaries(int row, int col) {
  if (row < 0 || row >= (int)map.size() || col < 0
    || col >= (int)map[0].size()) {
    return false;
  }
  return true;
}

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
            for (const auto& [subject, property] : rules) {
                if (subject == tag) {
                    std::cout << "  Rule: " << subject << " IS "
                      << property << "\n";
                }
            }
        }

        std::cout << std::endl;
    }

    // Imprimir reglas globales
    std::cout << "\nGlobal Rules:\n";
    for (const auto& [subject, property] : rules) {
        std::cout << "- " << subject << " IS " << property << "\n";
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

    std::cout << "=== END OF DUMP ===\n\n";
}
