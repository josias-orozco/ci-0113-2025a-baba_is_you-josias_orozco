#include "Game.hpp"

void Game::init() {
  this->title = "BABA IS YOU";
  this->screenW = 500;
  this->screenH = 500;
  this->fps = 60;

  InitWindow(this->screenW, this->screenH, this->title.c_str());
  SetTargetFPS(this->fps);
  this->loadLevel("./assets/data/level_01.txt");
  this->loadTextures();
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

void Game::loadTextures() {
  Image image = LoadImage("./assets/images/sokoban.png");
  tiles.texture = LoadTextureFromImage(image);
  UnloadImage(image);

  tiles.rows = 8;
  tiles.cols = 13;
  tiles.width = 64;
  tiles.height = 64;
}

void Game::loadLevel(const std::string& filename) {
  std::ifstream file(filename);
  if (!file.is_open()) {
    throw std::runtime_error("No se pudo abrir el archivo de nivel.");
  }

  int rows, cols;
  file >> rows >> cols >> cellW >> cellH;
  screenW = cols * cellW;
  screenH = rows * cellH;
  SetWindowSize(screenW, screenH);

  map.clear();
  map.resize(rows, std::vector<char>(cols));

  for (int r = 0; r < rows; ++r) {
    for (int c = 0; c < cols; ++c) {
      file >> map[r][c];

      char ch = map[r][c];
      Entity e = createEntity();
      positions[e] = {r, c};
      renders[e] = Renderable{0};
    }
  }

  int objectCount;
  file >> objectCount;

  for (int i = 0; i < objectCount; ++i) {
    int r, c;
    char type;
    file >> r >> c >> type;

    Entity e = createEntity();
    positions[e] = {r, c};
    renders[e] = {0};
    map[r][c] = type;

    if (tileIDs.count(type)) {
      renders[e].spriteId = tileIDs[type];
    }
  }

  int babaRow, babaCol;
  file >> babaRow >> babaCol;

  Entity baba = createEntity();
  positions[baba] = {babaRow, babaCol};
  renders[baba] = {0};
  controllables.insert(baba);
  playersData[baba] = PlayerData{positions[baba], Direction{0, 0}};

  int ruleCount;
  file >> ruleCount;
  file.ignore();

  for (int i = 0; i < ruleCount; ++i) {
    std::string line;
    std::getline(file, line);
    if (line.empty()) continue;

    std::istringstream iss(line);
    std::string subject, verb, property;
    iss >> subject >> verb >> property;

    if (verb == "is") {
      rules.emplace_back(subject, property);
    }
  }

  char symbol;
  int spriteId;
  while (file >> symbol >> spriteId) {
    if (!std::isalpha(symbol) && !std::isdigit(symbol)) {
      break;
    }
    tileIDs[symbol] = spriteId;
  }

  for (auto& [e, rend] : renders) {
    const Position& pos = positions[e];
    char ch = map[pos.row][pos.col];
    if (tileIDs.count(ch)) {
      rend.spriteId = tileIDs[ch];
    }
  }

  if (tileIDs.count('p')) {
    for (Entity cont : controllables) {
      if (renders.count(cont)) {
        renders[cont].spriteId = tileIDs['p'];
      }
    }
  }

  file.close();
}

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

void Game::update() {
  if (!keyWasPressed) return;

  for (Entity e : controllables) {
    auto& pdata = playersData[e];
    Position& pos = positions[e];
    int newRow = pos.row + pdata.dir.dRow;
    int newCol = pos.col + pdata.dir.dCol;

    if (newRow < 0 || newRow >= (int)map.size() ||
        newCol < 0 || newCol >= (int)map[0].size()) {
      continue;
    }

    saveGameState();
    pos.row = newRow;
    pos.col = newCol;
    pdata.pos = pos;
    updatePlayerDir(e, 0, 0);
  }

  keyWasPressed = false;
}

void Game::updatePlayerDir(Entity e, int dRow, int dCol) {
  if (playersData.count(e)) {
    playersData[e].dir.dRow = dRow;
    playersData[e].dir.dCol = dCol;
  }
}

void Game::updatePlayerPos(Entity e) {
  if (playersData.count(e)) {
    Position& pos = positions[e];
    PlayerData& pdata = playersData[e];
    pos.row += pdata.dir.dRow;
    pos.col += pdata.dir.dCol;
    pdata.pos = pos;
  }
}

void Game::draw() {
  BeginDrawing();
  ClearBackground(RAYWHITE);
  drawMap();
  drawControllables();
  EndDrawing();
}

void Game::drawMap() {
  for (const auto& [e, rend] : renders) {
    if (positions.find(e) == positions.end()) continue;
    const Position& pos = positions.at(e);

    int floorId = tileIDs['e'];
    drawTile(floorId, pos.row, pos.col);

    char ch = map[pos.row][pos.col];
    if (ch != 'e' && tileIDs.find(ch) != tileIDs.end()) {
      drawTile(rend.spriteId, pos.row, pos.col);
    }
  }
}

void Game::drawControllables() {
  for (Entity e : controllables) {
    if (positions.count(e) == 0 || renders.count(e) == 0) continue;

    const Position& pos = positions.at(e);
    const Renderable& rend = renders.at(e);

    if (tileIDs.count('e')) {
      int floorId = tileIDs['e'];
      drawTile(floorId, pos.row, pos.col);
    }

    drawTile(rend.spriteId, pos.row, pos.col);
  }
}

void Game::drawTile(int id, int row, int col) {
  Rectangle src = {
    (float)((id % this->tiles.cols) - 1) * this->tiles.width,
    (float)((id / this->tiles.cols)) * this->tiles.height,
    (float)this->tiles.width,
    (float)this->tiles.height
  };

  Rectangle dst = {
    (float)(col * this->cellW),
    (float)(row * this->cellH),
    (float)(this->cellW),
    (float)(this->cellH)
  };

  Vector2 origin = {0.0f, 0.0f};
  DrawTexturePro(this->tiles.texture, src, dst, origin, 0, WHITE);
}