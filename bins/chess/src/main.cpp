#include "sdl/chess_app.hxx"

int main() {
  chess::ui::ChessApp app;
  if (!app.init()) {
    return 1;
  }
  return app.run();
}
