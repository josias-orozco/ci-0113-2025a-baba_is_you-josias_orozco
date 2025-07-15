// Copyright 2025 Josías Orozco <josias.orozco@ucr.ac.cr>
// Esteban Higuera <esteban.higuera@ucr.ac.cr> CC-BY-4.0

#include "Menu.hpp"
#include "raylib.h"

int main() {
  InitWindow(500, 500, "BABA IS YOU");
  SetTargetFPS(60);
  ToggleFullscreen();

  Menu menu;
  menu.run();

  CloseWindow();  // <--- Solo aquí
  return 0;
}
