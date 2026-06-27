import pygame
import json
import subprocess
import sys
import os
import time
from pathlib import Path

# ==================== CONSTANTS ====================

SCREEN_WIDTH  = 1024
SCREEN_HEIGHT = 768
FPS           = 60
COLORS = {
    'bg':     (20,  25,  40),
    'bird':   (255, 200,  0),
    'wall':   (200,  50, 50),
    'fruit':  (255, 100, 100),
    'insect': (100, 200, 100),
    'enemy':  (255, 100,  0),
    'text':   (255, 255, 255),
    'gap':    (20,  25,  40),
}

# FIX: Resolve the correct executable name per platform.
# Original code always checked for "bird_game", which silently failed on Windows
# where the binary is "bird_game.exe".
EXE_NAME = "bird_game.exe" if sys.platform == "win32" else "bird_game"


class BirdGame:
    def __init__(self):
        pygame.init()
        self.screen = pygame.display.set_mode((SCREEN_WIDTH, SCREEN_HEIGHT))
        pygame.display.set_caption("Bird Game")
        self.clock       = pygame.time.Clock()
        self.font_large  = pygame.font.Font(None, 72)
        self.font_medium = pygame.font.Font(None, 48)
        self.font_small  = pygame.font.Font(None, 32)

        self.game_state      = None
        self.game_process    = None
        self.running         = True
        self.game_started    = False
        self.show_start_screen = True
        self.game_over       = False
        self.final_score     = 0
        self.best_score      = 0

        self.load_best_score()

    # ------------------------------------------------------------------
    # Persistence helpers
    # ------------------------------------------------------------------

    def load_best_score(self):
        """Load best score from file."""
        if os.path.exists("best_score.txt"):
            try:
                with open("best_score.txt", "r") as f:
                    self.best_score = int(f.read())
            except Exception:
                self.best_score = 0

    # ------------------------------------------------------------------
    # Drawing helpers
    # ------------------------------------------------------------------

    def draw_start_screen(self):
        """Draw the start screen and return the start-button rect."""
        self.screen.fill(COLORS['bg'])

        title = self.font_large.render("BIRD GAME", True, COLORS['bird'])
        self.screen.blit(title, title.get_rect(center=(SCREEN_WIDTH // 2, 150)))

        subtitle = self.font_small.render(
            "Navigate through walls and collect food", True, COLORS['text'])
        self.screen.blit(subtitle, subtitle.get_rect(center=(SCREEN_WIDTH // 2, 250)))

        instructions = [
            "Controls:",
            "UP - Move Up",
            "DOWN - Move Down",
            "LEFT - Move Left",
            "RIGHT - Move Right",
            "",
            "Collect fruits and insects for points",
            "Avoid walls and enemy birds!",
            "Best Score: " + str(self.best_score),
        ]
        y_pos = 320
        for line in instructions:
            text = self.font_small.render(line, True, COLORS['text'])
            self.screen.blit(text, text.get_rect(center=(SCREEN_WIDTH // 2, y_pos)))
            y_pos += 40

        bw, bh = 200, 60
        bx = SCREEN_WIDTH  // 2 - bw // 2
        by = SCREEN_HEIGHT - 120
        pygame.draw.rect(self.screen, COLORS['bird'], (bx, by, bw, bh))
        pygame.draw.rect(self.screen, COLORS['text'], (bx, by, bw, bh), 2)
        btn_text = self.font_medium.render("START GAME", True, COLORS['bg'])
        self.screen.blit(btn_text, btn_text.get_rect(center=(bx + bw // 2, by + bh // 2)))

        return pygame.Rect(bx, by, bw, bh)

    def draw_game(self):
        """Draw the in-game frame."""
        self.screen.fill(COLORS['bg'])
        if not self.game_state:
            return

        # Walls (draw each side of the gap separately)
        for wall in self.game_state.get('walls', []):
            x, y   = wall['x'],       wall['y']
            w, h   = wall['width'],   wall['height']
            gap_x  = wall['gap_x']
            gap_w  = wall['gap_width']
            pygame.draw.rect(self.screen, COLORS['wall'], (x,           y, gap_x,             h))
            pygame.draw.rect(self.screen, COLORS['wall'], (gap_x + gap_w, y, w - gap_x - gap_w, h))

        # Fruits
        for fruit in self.game_state.get('fruits', []):
            if not fruit.get('eaten', False):
                pygame.draw.circle(
                    self.screen, COLORS['fruit'],
                    (int(fruit['x'] + 10), int(fruit['y'] + 10)), 10)

        # Insects
        for insect in self.game_state.get('insects', []):
            if not insect.get('eaten', False):
                pygame.draw.ellipse(
                    self.screen, COLORS['insect'],
                    (insect['x'], insect['y'], insect['width'], insect['height']))

        # Enemy birds (triangle pointing left)
        for enemy in self.game_state.get('enemies', []):
            ex, ey = enemy['x'], enemy['y']
            ew, eh = enemy['width'], enemy['height']
            points = [(ex + ew // 2, ey), (ex, ey + eh), (ex + ew, ey + eh)]
            pygame.draw.polygon(self.screen, COLORS['enemy'], points)

        # Player bird
        player = self.game_state.get('player', {})
        pygame.draw.rect(
            self.screen, COLORS['bird'],
            (player.get('x', 0), player.get('y', 0),
             player.get('width', 30), player.get('height', 25)))

        # HUD
        self.screen.blit(
            self.font_small.render(f"Score: {self.game_state.get('score', 0)}", True, COLORS['text']),
            (20, 20))
        self.screen.blit(
            self.font_small.render(f"Best:  {self.game_state.get('best_score', 0)}", True, COLORS['text']),
            (20, 60))

    def draw_game_over_screen(self):
        """Draw the game-over screen and return the restart-button rect."""
        self.screen.fill(COLORS['bg'])

        go_text = self.font_large.render("GAME OVER", True, COLORS['enemy'])
        self.screen.blit(go_text, go_text.get_rect(center=(SCREEN_WIDTH // 2, 150)))

        fs_text = self.font_medium.render(f"Your Score: {self.final_score}", True, COLORS['bird'])
        self.screen.blit(fs_text, fs_text.get_rect(center=(SCREEN_WIDTH // 2, 300)))

        bs_text = self.font_medium.render(f"Best Score: {self.best_score}", True, COLORS['text'])
        self.screen.blit(bs_text, bs_text.get_rect(center=(SCREEN_WIDTH // 2, 400)))

        bw, bh = 200, 60
        bx = SCREEN_WIDTH  // 2 - bw // 2
        by = SCREEN_HEIGHT - 120
        pygame.draw.rect(self.screen, COLORS['bird'], (bx, by, bw, bh))
        pygame.draw.rect(self.screen, COLORS['text'], (bx, by, bw, bh), 2)
        btn_text = self.font_medium.render("RESTART", True, COLORS['bg'])
        self.screen.blit(btn_text, btn_text.get_rect(center=(bx + bw // 2, by + bh // 2)))

        return pygame.Rect(bx, by, bw, bh)

    # ------------------------------------------------------------------
    # Engine process management
    # ------------------------------------------------------------------

    def start_game_engine(self):
        """Launch the C++ game engine subprocess."""
        if not os.path.exists(EXE_NAME):
            print(f"Error: '{EXE_NAME}' not found — please build the C++ code first.")
            return False
        try:
            self.game_process = subprocess.Popen(
                [f"./{EXE_NAME}"],
                stdin=subprocess.PIPE,
                stdout=subprocess.DEVNULL,
                stderr=subprocess.DEVNULL,
                text=True,
                bufsize=1,
            )
            return True
        except Exception as e:
            print(f"Error starting game engine: {e}")
            return False

    def stop_game_engine(self):
        """Cleanly terminate the C++ subprocess.

        FIX: Original code called terminate() without wait(), leaving zombie
        processes in the OS process table.  Always call wait() after terminate().
        """
        if self.game_process:
            try:
                self.send_input_to_engine("quit")
            except Exception:
                pass
            try:
                self.game_process.terminate()
                self.game_process.wait()   # FIX: prevents zombie processes
            except Exception:
                pass
            self.game_process = None

    def load_game_state(self):
        """Load game state from the JSON file written by the C++ engine."""
        try:
            if os.path.exists("game_state.json"):
                with open("game_state.json", "r") as f:
                    self.game_state = json.load(f)
                return True
        except Exception:
            # JSON may be partially written (race condition); skip this frame
            pass
        return False

    def send_input_to_engine(self, input_str):
        """Send a command string to the C++ engine via stdin."""
        if self.game_process and self.game_process.stdin:
            try:
                self.game_process.stdin.write(input_str + "\n")
                self.game_process.stdin.flush()
            except Exception:
                pass

    # ------------------------------------------------------------------
    # Event handling
    # ------------------------------------------------------------------

    def handle_events(self):
        """Process Pygame events; returns False when the window is closed."""
        for event in pygame.event.get():
            if event.type == pygame.QUIT:
                return False

            if event.type == pygame.KEYDOWN:
                if self.show_start_screen:
                    if event.key in (pygame.K_SPACE, pygame.K_RETURN):
                        if self.start_game_engine():
                            self.show_start_screen = False
                            self.game_started = True

                elif self.game_over:
                    if event.key in (pygame.K_SPACE, pygame.K_RETURN):
                        self._restart_game()

                # Movement keys are now handled continuously in run()

        return True

    def _restart_game(self):
        """Stop the current engine and return to the start screen."""
        self.stop_game_engine()
        self.show_start_screen = True
        self.game_started = False
        self.game_over    = False

    # ------------------------------------------------------------------
    # Main loop
    # ------------------------------------------------------------------

    def run(self):
        while self.running:
            self.running = self.handle_events()

            if self.show_start_screen:
                button_rect = self.draw_start_screen()
                pygame.display.flip()

                mouse_pos = pygame.mouse.get_pos()
                if pygame.mouse.get_pressed()[0] and button_rect.collidepoint(mouse_pos):
                    if self.start_game_engine():
                        self.show_start_screen = False
                        self.game_started = True

            elif self.game_over:
                button_rect = self.draw_game_over_screen()
                pygame.display.flip()

                mouse_pos = pygame.mouse.get_pos()
                if pygame.mouse.get_pressed()[0] and button_rect.collidepoint(mouse_pos):
                    self._restart_game()

            elif self.game_started:
                keys = pygame.key.get_pressed()
                if keys[pygame.K_UP]:    self.send_input_to_engine("up")
                if keys[pygame.K_DOWN]:  self.send_input_to_engine("down")
                if keys[pygame.K_LEFT]:  self.send_input_to_engine("left")
                if keys[pygame.K_RIGHT]: self.send_input_to_engine("right")

                if self.load_game_state():
                    self.draw_game()

                    if self.game_state.get('game_over', False):
                        self.game_over   = True
                        self.final_score = self.game_state.get('score', 0)
                        self.best_score  = self.game_state.get('best_score', 0)
                        # Tell engine to exit; full cleanup happens on next restart
                        self.send_input_to_engine("quit")

                pygame.display.flip()

            self.clock.tick(FPS)

        # Final cleanup
        self.stop_game_engine()
        pygame.quit()


if __name__ == "__main__":
    game = BirdGame()
    game.run()
