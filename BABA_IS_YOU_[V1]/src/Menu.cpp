// Copyright 2025 Josías Orozco <josias.orozco@ucr.ac.cr>
// Esteban Higuera <esteban.higuera@ucr.ac.cr> CC-BY-4.0

#include "Menu.hpp"
#include "Game.hpp"
#include "raylib.h"

/**
 * @brief Metodo que imprime los controles.
 */
void drawControlsScreen();

/**
 * @brief Metodo que genera el path del nivel(es estandarizado).
 */
std::string getLevelPath(int levelNumber);

/**
 * @brief Maneja la ejecución de de los menus.
 */
void Menu::run() {
  std::vector<std::string> options = {
    "Nivel 1",
    "Nivel 2",
    "Nivel 3",
    "Nivel 4",
    "Nivel 5",
    "Controles",
    "Salir"
  };

  int selectedIndex = 0;

  while (!WindowShouldClose()) {
    // Input
    if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) {
      selectedIndex = (selectedIndex + 1) % options.size();
    } else if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) {
      selectedIndex = (selectedIndex - 1 + options.size()) % options.size();
    } else if (IsKeyPressed(KEY_ENTER)) {
      if (selectedIndex >= 0 && selectedIndex <= 4) {
        // Jugar nivel
        Game game;
        game.init(getLevelPath(selectedIndex + 1));
        game.run();
        // game.destroy();

        // Volver al menú
      } else if (selectedIndex == 5) {
        // Controles
        drawControlsScreen();
      } else if (selectedIndex == 6) {
        // Salir
        break;
      }
    }

    // Draw
    BeginDrawing();
    ClearBackground(BLACK);
    DrawText("BABA IS YOU", 180, 40, 40, WHITE);
    DrawText("Usa [W / S] o [ARROW_UP / ARROW_DOWN] para navegar", 150, 100, 20,
      GRAY);
    DrawText("ENTER para seleccionar", 150, 130, 20, GRAY);

    for (int i = 0; i < (int)options.size(); ++i) {
      Color color = (i == selectedIndex) ? YELLOW : WHITE;
      DrawText(options[i].c_str(), 230, 180 + i * 40, 30, color);
    }

    EndDrawing();
  }

  // CloseWindow();
}

void drawControlsScreen() {
  while (!WindowShouldClose()) {
    BeginDrawing();
    ClearBackground(BLACK);
    DrawText("CONTROLES", 200, 50, 30, WHITE);
    DrawText("WASD / Flechas - Mover", 180, 130, 20, LIGHTGRAY);
    DrawText("Z              - Deshacer", 180, 160, 20, LIGHTGRAY);
    DrawText("R              - Reiniciar nivel", 180, 190, 20, LIGHTGRAY);
    DrawText("M              - Volver al menú", 180, 220, 20, LIGHTGRAY);
    DrawText("ENTER          - Seleccionar", 180, 250, 20, LIGHTGRAY);
    DrawText("Presiona M para volver", 180, 320, 20, GRAY);
    EndDrawing();

    if (IsKeyPressed(KEY_M)) break;
  }
}

std::string getLevelPath(int levelNumber) {
  return "./assets/data/level0" + std::to_string(levelNumber) + ".txt";
}
