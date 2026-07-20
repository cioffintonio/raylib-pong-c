// Pong Game - A simple pong implementation using Raylib
#include <raylib.h>
#include <stdbool.h>
#include <math.h>

// ─── GAME CONSTANTS ───
#define TRAIL_LENGTH 6              // Ball trail length in frames
#define INITIAL_BALL_SPEED 4.5f     // Initial ball speed
#define BALL_SPEED_INCREASE_P1 1.2f // Speed increase on Player 1 paddle hit
#define BALL_SPEED_INCREASE_P2 1.1f // Speed increase on Player 2 paddle hit
#define AI_SPEED_BASE 4.2f          // Base AI speed
#define AI_SPEED_MULTIPLIER 0.35f   // Difficulty multiplier per point
#define AI_MAX_SPEED 5.8f           // Maximum AI speed
#define AI_TOLERANCE 10.0f          // AI positional tolerance (pixels)
#define PADDLE_SPEED 6.0f           // Paddle movement speed
#define WINNING_SCORE 10            // Score needed to win

// Game structures definition
typedef struct {
    float x, y;         // Coordinates of the top-left corner
    float width;        // Paddle width
    float height;       // Paddle height
    float speed;        // Paddle movement speed
    int score;          // Player score
} Paddle;

typedef struct {
    float x, y;                           // Ball coordinates
    float speed_x;                        // Horizontal speed
    float speed_y;                        // Vertical speed
    float radius;                         // Ball radius
    Vector2 previous_positions[TRAIL_LENGTH]; // Ball trail positions
} Ball;

typedef enum {
    STATE_MENU,
    STATE_GAMEPLAY,
    STATE_GAME_OVER
} GAME_STATE;

// Function prototypes
Wave GenerateSyntheticBeep(int frequency, float duration);
void ResetBallPosition(Ball *ball, int screen_width, int screen_height);

// Main function
int main() {
    // Game window initialization
    const int screen_width = 800;
    const int screen_height = 450;
    InitWindow(screen_width, screen_height, "My first game: PONG!");
    SetTargetFPS(60); // Fix FPS at 60

    InitAudioDevice(); // Initialize audio system

    // Generate sound effects
    Wave bounce_wave = GenerateSyntheticBeep(587, 0.08f); // High D note
    Sound bounce_sound = LoadSoundFromWave(bounce_wave);
    UnloadWave(bounce_wave);

    Wave point_wave = GenerateSyntheticBeep(293, 0.25f); // Low D note
    Sound point_sound = LoadSoundFromWave(point_wave);
    UnloadWave(point_wave);

    // Initial state machine setup
    GAME_STATE current_state = STATE_MENU;
    int winner = 0;      // Tracks who won (1 or 2)
    bool ai_mode = false; // false = 2 players, true = vs AI

    // Player 1 initialization
    Paddle Player1;
    Player1.width = 20.0f;
    Player1.height = 100.0f;
    Player1.x = 50.0f;
    Player1.y = (float)screen_height / 2.0f - Player1.height / 2.0f;
    Player1.speed = PADDLE_SPEED;
    Player1.score = 0;

    // Player 2 initialization
    Paddle Player2;
    Player2.width = 20.0f;
    Player2.height = 100.0f;
    Player2.x = (float)screen_width - 50.0f - Player2.width;
    Player2.y = (float)screen_height / 2.0f - Player2.height / 2.0f;
    Player2.speed = PADDLE_SPEED;
    Player2.score = 0;

    // Ball initialization
    Ball Ball1;
    Ball1.radius = 10.0f;
    Ball1.x = screen_width / 2.0f;
    Ball1.y = screen_height / 2.0f;
    Ball1.speed_x = INITIAL_BALL_SPEED;
    Ball1.speed_y = INITIAL_BALL_SPEED;

    // Game Loop
    while (!WindowShouldClose()) {
        // ─── STATE MACHINE MANAGEMENT ───
        switch (current_state) {
            case STATE_MENU:
                if (IsKeyPressed(KEY_ONE)) { // VS AI mode
                    Player1.score = 0;
                    Player2.score = 0;
                    ResetBallPosition(&Ball1, screen_width, screen_height);
                    current_state = STATE_GAMEPLAY;
                    ai_mode = true;
                }
                if (IsKeyPressed(KEY_TWO)) { // 2 players mode
                    Player1.score = 0;
                    Player2.score = 0;
                    ResetBallPosition(&Ball1, screen_width, screen_height);
                    current_state = STATE_GAMEPLAY;
                    ai_mode = false;
                }
                break;

            case STATE_GAMEPLAY:
                // ─── INPUT HANDLING ───
                // Player 1 input (W/S keys)
                if (IsKeyDown(KEY_W) && (Player1.y > 0)) {
                    Player1.y -= Player1.speed;
                }
                if (IsKeyDown(KEY_S) && (Player1.y + Player1.height) < screen_height) {
                    Player1.y += Player1.speed;
                }

                // Player 2 input (AI or manual)
                if (ai_mode) {
                    float ai_center = Player2.y + (Player2.height / 2.0f);
                    float ai_speed = AI_SPEED_BASE + (Player1.score * AI_SPEED_MULTIPLIER);
                    if (ai_speed > AI_MAX_SPEED)
                        ai_speed = AI_MAX_SPEED;

                    // AI only moves when ball is coming towards it
                    if (Ball1.speed_x > 0) {
                        if (Ball1.y < ai_center - AI_TOLERANCE) {
                            if (Player2.y > 0) {
                                Player2.y -= ai_speed;
                            }
                        } else if (Ball1.y > ai_center + AI_TOLERANCE) {
                            if ((Player2.y + Player2.height) < screen_height) {
                                Player2.y += ai_speed;
                            }
                        }
                    }
                } else {
                    // Player 2 input (Arrow keys)
                    if (IsKeyDown(KEY_UP) && (Player2.y > 0)) {
                        Player2.y -= Player2.speed;
                    }
                    if (IsKeyDown(KEY_DOWN) && (Player2.y + Player2.height) < screen_height) {
                        Player2.y += Player2.speed;
                    }
                }

                // ─── GAME UPDATE ───
                // Trail update loop
                for (int i = TRAIL_LENGTH - 1; i > 0; i--) {
                    Ball1.previous_positions[i] = Ball1.previous_positions[i - 1];
                }
                Ball1.previous_positions[0] = (Vector2){Ball1.x, Ball1.y};

                // Continuous ball movement
                Ball1.x += Ball1.speed_x;
                Ball1.y += Ball1.speed_y;

                // Ceiling and floor collision
                if (Ball1.y - Ball1.radius <= 0 || Ball1.y + Ball1.radius >= screen_height) {
                    Ball1.speed_y = -Ball1.speed_y;
                    PlaySound(bounce_sound);
                }

                // Paddle collision management
                Rectangle rectPlayer1 = {Player1.x, Player1.y, Player1.width, Player1.height};
                Rectangle rectPlayer2 = {Player2.x, Player2.y, Player2.width, Player2.height};
                Vector2 Ball1Center = {Ball1.x, Ball1.y};

                if (CheckCollisionCircleRec(Ball1Center, Ball1.radius, rectPlayer1)) {
                    Ball1.speed_x = -Ball1.speed_x * BALL_SPEED_INCREASE_P1;
                    Ball1.x = Ball1.radius + Player1.x + Player1.width;
                    PlaySound(bounce_sound);
                }
                if (CheckCollisionCircleRec(Ball1Center, Ball1.radius, rectPlayer2)) {
                    Ball1.speed_x = -Ball1.speed_x * BALL_SPEED_INCREASE_P2;
                    Ball1.x = -Ball1.radius + Player2.x;
                    PlaySound(bounce_sound);
                }

                // Paddle bypass (scoring)
                if (Ball1.x < 0 || Ball1.x > screen_width) {
                    if (Ball1.x < 0) {
                        Player2.score++;
                        Ball1.speed_x = -INITIAL_BALL_SPEED;
                        PlaySound(point_sound);
                    } else if (Ball1.x > screen_width) {
                        Player1.score++;
                        Ball1.speed_x = INITIAL_BALL_SPEED;
                        PlaySound(point_sound);
                    }

                    // Reset ball to center
                    ResetBallPosition(&Ball1, screen_width, screen_height);
                }

                // Check for winner
                if (Player1.score == WINNING_SCORE) {
                    winner = 1;
                    current_state = STATE_GAME_OVER;
                }
                if (Player2.score == WINNING_SCORE) {
                    winner = 2;
                    current_state = STATE_GAME_OVER;
                }
                break;

            case STATE_GAME_OVER:
                if (IsKeyPressed(KEY_ENTER)) {
                    current_state = STATE_MENU;
                }
                break;
        }

        // ─── RENDERING ───
        BeginDrawing();
        ClearBackground(BLACK);

        switch (current_state) {
            case STATE_MENU:
                DrawText("PONG", screen_width / 2 - MeasureText("PONG", 60) / 2, 80, 60, WHITE);
                DrawText("Select Game Mode:", screen_width / 2 - MeasureText("Select Game Mode:", 20) / 2, 200, 20, GRAY);
                DrawText("Press [1] for VS Computer (AI)", screen_width / 2 - MeasureText("Press [1] for VS Computer (AI)", 18) / 2, 240, 18, WHITE);
                DrawText("Press [2] for 2 Players (Local)", screen_width / 2 - MeasureText("Press [2] for 2 Players (Local)", 18) / 2, 280, 18, WHITE);
                DrawText("Controls - P1: W/S | P2: Arrows", screen_width / 2 - MeasureText("Controls - P1: W/S | P2: Arrows", 14) / 2, 360, 14, DARKGRAY);
                break;

            case STATE_GAMEPLAY:
                // Center divider line
                DrawLine(screen_width / 2, 0, screen_width / 2, screen_height, GRAY);
                
                // Paddles
                DrawRectangle(Player1.x, Player1.y, Player1.width, Player1.height, WHITE);
                DrawRectangle(Player2.x, Player2.y, Player2.width, Player2.height, WHITE);
                
                // Ball trail
                for (int i = TRAIL_LENGTH - 1; i >= 0; i--) {
                    float fraction = (float)(TRAIL_LENGTH - i) / (float)TRAIL_LENGTH;
                    float alpha = fraction * 0.4f;
                    float trail_radius = Ball1.radius * fraction;
                    DrawCircleV(Ball1.previous_positions[i], trail_radius, Fade(RED, alpha));
                }
                
                // Ball
                DrawCircle(Ball1.x, Ball1.y, Ball1.radius, RED);
                
                // Scores
                DrawText(TextFormat("%i", Player1.score), screen_width / 4, 20, 20, WHITE);
                DrawText(TextFormat("%i", Player2.score), 3 * screen_width / 4, 20, 20, WHITE);
                break;

            case STATE_GAME_OVER:
                DrawText("GAME OVER", screen_width / 2 - MeasureText("GAME OVER", 50) / 2, 100, 50, RED);
                const char *winnerText = TextFormat("Player %i Wins!", winner);
                DrawText(winnerText, screen_width / 2 - MeasureText(winnerText, 30) / 2, 200, 30, WHITE);
                DrawText("Press ENTER to return to Menu", screen_width / 2 - MeasureText("Press ENTER to return to Menu", 20) / 2, 300, 20, GRAY);
                break;
        }

        EndDrawing();
    }

    // ─── CLEANUP ───
    UnloadSound(bounce_sound);
    UnloadSound(point_sound);
    CloseAudioDevice();
    CloseWindow();

    return 0;
}

// Helper function to reset ball position and clear trail
void ResetBallPosition(Ball *ball, int screen_width, int screen_height) {
    ball->x = screen_width / 2.0f;
    ball->y = screen_height / 2.0f;
    ball->speed_y = INITIAL_BALL_SPEED;
    
    // Clear the trail
    for (int i = 0; i < TRAIL_LENGTH; i++) {
        ball->previous_positions[i] = (Vector2){ball->x, ball->y};
    }
}

// Generate synthetic audio beep using sine wave
Wave GenerateSyntheticBeep(int frequency, float duration) {
    Wave wave = {0};
    wave.frameCount = (unsigned int)(44100 * duration);
    wave.sampleRate = 44100;
    wave.sampleSize = 16;
    wave.channels = 1;

    // Allocate memory for audio data
    short *data = (short *)MemAlloc(wave.frameCount * sizeof(short));
    for (unsigned int i = 0; i < wave.frameCount; i++) {
        float t = (float)i / 44100.0f;
        data[i] = (short)(sinf(2.0f * PI * frequency * t) * 16000.0f);
    }
    wave.data = data;
    return wave;
}
