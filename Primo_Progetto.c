//Pong
#include <raylib.h>
#include <stdbool.h>
#include <math.h>
#define TRAIL_LENGTH 6 // The ball trail will be 6 frames long
// Game structures definition
typedef struct{
    // The paddle will be rectangular for convenience
    float x,y; // Coordinates of the top-left corner of the paddle
    float width;  // Paddle width
    float height;  // Paddle height
    float speed; // Paddle movement speed
    int score; // Player score
}Paddle;
typedef struct {
    float x,y; // Ball coordinates
    float speed_x; // Horizontal speed of the ball
    float speed_y; // Vertical speed of the ball
    float radius; // Ball radius
    Vector2 previous_positions[TRAIL_LENGTH]; // Vector for the ball trail
}Ball;
typedef enum {
    STATE_MENU,
    STATE_GAMEPLAY,
    STATE_GAME_OVER
}GAME_STATE;
//Prototypes
Wave GenerateSyntheticBeep(int frequency, float duration);
//Main
int main() {
    // Game window initialization
    const int screen_width=800;
    const int screen_height=450;
    InitWindow(screen_width, screen_height, "My first game: PONG!");
    SetTargetFPS(60); // Fix FPS at 60

    InitAudioDevice(); // Initialize the audio system

    Wave bounce_wave=GenerateSyntheticBeep(587,0.08f); // Frequency on high D, duration of 0.08s
    Sound bounce_sound=LoadSoundFromWave(bounce_wave);
    UnloadWave(bounce_wave);

    Wave point_wave = GenerateSyntheticBeep(293, 0.25f); // Frequency on low D, duration of 0.25s
    Sound point_sound = LoadSoundFromWave(point_wave);
    UnloadWave(point_wave);



    // Initial state of the state machine
    GAME_STATE current_state = STATE_MENU;
    int winner = 0; // Tracks who won (1 or 2)
    bool ai_mode=false; // 2 players=false, 1 player=true

    // Player 1
    Paddle Player1;
    Player1.width = 20.0f;
    Player1.height = 100.0f;
    Player1.x = 50.0f;
    Player1.y = (float)screen_height/2.0f-Player1.height/2.0f;
    Player1.speed= 6.0f;
    Player1.score = 0;

    // Player 2
    Paddle Player2;
    Player2.width = 20.0f;
    Player2.height = 100.0f;
    Player2.x = (float)screen_width - 50.0f - Player2.width; // Detached from the right border
    Player2.y = (float)screen_height / 2.0f - Player2.height / 2.0f; // Vertically centered
    Player2.speed = 6.0f;
    Player2.score = 0;

    // Ball
    Ball Ball1;
    Ball1.radius=10.0f;
    Ball1.x=screen_width/2.0f;
    Ball1.y=screen_height/2.0f; // Center of the screen
    Ball1.speed_x=4.5f; // Starts moving to the right
    Ball1.speed_y=4.5f; // Starts moving downwards

    // Game Loop
    while (!WindowShouldClose()) {
        // State Machine Management
        switch (current_state) {
            case STATE_MENU: // When enter is pressed, set initial conditions and start playing
                if (IsKeyPressed(KEY_ONE)) { // VS AI mode
                    Player1.score=0;
                    Player2.score=0;
                    Ball1.x=screen_width/2.0;
                    Ball1.y=screen_height/2.0;
                    Ball1.speed_x=4.5f;
                    Ball1.speed_y=4.5f;
                    current_state=STATE_GAMEPLAY;
                    ai_mode=true;
                }
                if (IsKeyPressed(KEY_TWO)) { // 2 players mode
                    // 1 player mode
                    Player1.score=0;
                    Player2.score=0;
                    Ball1.x=screen_width/2.0;
                    Ball1.y=screen_height/2.0;
                    Ball1.speed_x=4.5f;
                    Ball1.speed_y=4.5f;
                    current_state=STATE_GAMEPLAY;
                    ai_mode=false;
                }
                break;
                    case STATE_GAMEPLAY:
                // Input
                // Player1 Input (uses W and S)
                if (IsKeyDown(KEY_W) && (Player1.y > 0)) {
            Player1.y-=Player1.speed; // The paddle goes up by pressing W without leaving the screen
        }
        if (IsKeyDown(KEY_S) && (Player1.y+Player1.height) < screen_height) {
            Player1.y+=Player1.speed; // The paddle goes down by pressing S without leaving the screen
        }
                // Opponent Input (AI or Player2)
                if (ai_mode) {
                    float ai_center = Player2.y + (Player2.height / 2.0f);
                    float ai_speed = 4.2f+(Player1.score*0.35f); // Difficulty increases for each point earned
                    if (ai_speed >5.8)
                        ai_speed=5.8; // To prevent speed from rising above the player's speed

                    // Both movements ONLY happen if the ball goes to the right
                    if (Ball1.speed_x > 0) {
                        // Upward movement (10 pixel tolerance)
                        if (Ball1.y < ai_center - 10.0f) {
                            if (Player2.y > 0) {
                                Player2.y -= ai_speed;
                            }
                        }
                        // Downward movement (10 pixel tolerance)
                        else if (Ball1.y > ai_center + 10.0f) {
                            if ((Player2.y + Player2.height) < screen_height) {
                                Player2.y += ai_speed;
                            }
                        }
                    }
                }
                else {
                    // Player2 Input (uses up and down arrow keys)
                    if (IsKeyDown(KEY_UP) && (Player2.y > 0)) {
                        Player2.y-=Player2.speed; // The paddle goes up by pressing W without leaving the screen
                    }
                    if (IsKeyDown(KEY_DOWN) && (Player2.y+Player2.height) < screen_height) {
                        Player2.y+=Player2.speed; // The paddle goes down by pressing S without leaving the screen
                    }
                }


        // Update
                // Trail update loop
                for (int i=TRAIL_LENGTH-1; i>0; i--) {
                    Ball1.previous_positions[i]=Ball1.previous_positions[i-1];
                }
                // Store current position in the first index
                Ball1.previous_positions[0]=(Vector2){Ball1.x,Ball1.y};

        // Continuous movement of the ball
        Ball1.x+=Ball1.speed_x;
        Ball1.y+=Ball1.speed_y;


        // Ceiling and floor bounce management
        if (Ball1.y-Ball1.radius <=0 || Ball1.y+Ball1.radius >=screen_height) {
            Ball1.speed_y=(-1.0f)*Ball1.speed_y; // Invert the vertical component of the ball's speed to make it bounce
            PlaySound(bounce_sound);
        }
        // Paddle collision management (using function)
        // Create virtual structures for my two paddles and the ball
        Rectangle rectPlayer1 = { Player1.x, Player1.y, Player1.width, Player1.height };
        Rectangle rectPlayer2 = { Player2.x, Player2.y, Player2.width, Player2.height };
        Vector2 Ball1Center = { Ball1.x, Ball1.y };
        // Collision check
        if (CheckCollisionCircleRec(Ball1Center, Ball1.radius, rectPlayer1)) {
            Ball1.speed_x=-Ball1.speed_x*1.2f; // Invert the speed and slightly increase it to increase challenge
            Ball1.x=Ball1.radius+Player1.x+Player1.width; // To avoid bugged double bounces
            PlaySound(bounce_sound);
        }
        if (CheckCollisionCircleRec(Ball1Center, Ball1.radius, rectPlayer2)) {
            Ball1.speed_x=-Ball1.speed_x*1.1f; // Invert the speed and slightly increase it to increase challenge
            Ball1.x=-Ball1.radius+Player2.x; // To avoid bugged double bounces
            PlaySound(bounce_sound);
        }

        // Paddle bypass management
        if (Ball1.x < 0 || Ball1.x > screen_width) {
            if (Ball1.x < 0) {
                // Player 2 scored a point
                Player2.score++;
                Ball1.speed_x = -4.5f; // Ball directed towards the loser (left)
                PlaySound(point_sound);
            }
            else if (Ball1.x > screen_width) {
                // Player 1 scored a point
                Player1.score++;
                Ball1.speed_x = 4.5f; // Ball directed towards the loser (right)
                PlaySound(point_sound);
            }

            // Reset ball to the center with initial speed
            Ball1.x = screen_width / 2.0f;
            Ball1.y = screen_height / 2.0f;
            Ball1.speed_y = 4.5f;
        }

                if (Player1.score==10) {
                    winner=1;
                    current_state=STATE_GAME_OVER;
                }
                if (Player2.score==10) {
                    winner=2;
                    current_state=STATE_GAME_OVER;
                }
                break;
            case STATE_GAME_OVER: // If enter is pressed, return to menu
                if (IsKeyPressed(KEY_ENTER))
                {
                    current_state = STATE_MENU;
                }
                break;
        }

        // Output

        BeginDrawing(); // For rendering
        ClearBackground(BLACK); // Black background
        switch (current_state) {
            case STATE_MENU:
                DrawText("PONG", screen_width/ 2 - MeasureText("PONG", 60) / 2, 80, 60, WHITE);

                DrawText("Select Game Mode:", screen_width / 2 - MeasureText("Select Game Mode:", 20) / 2, 200, 20, GRAY);
                DrawText("Press [1] for VS Computer (AI)", screen_width / 2 - MeasureText("Press [1] for VS Computer (AI)", 18) / 2, 240, 18, WHITE);
                DrawText("Press [2] for 2 Players (Local)", screen_width / 2 - MeasureText("Press [2] per 2 Players (Local)", 18) / 2, 280, 18, WHITE);

                DrawText("Controls - G1: W/S | G2: Arrows", screen_width / 2 - MeasureText("Controls - G1: W/S | G2: Arrows", 14) / 2, 360, 14, DARKGRAY);
                break;
            case STATE_GAMEPLAY:
                // Draw dotted line in the center to separate
                DrawLine(screen_width/2,0,screen_width/2,screen_height,GRAY);
                // Draw Player 1 paddle
                DrawRectangle(Player1.x,Player1.y,Player1.width,Player1.height,WHITE);
                // Draw Player 2 paddle
                DrawRectangle(Player2.x,Player2.y,Player2.width,Player2.height,WHITE);
                // Draw movement trail (from oldest element to most recent)
                for (int i = TRAIL_LENGTH - 1; i >=0; i--) {
                    // Calculate a faded transparency: the older the index, the more transparent
                    float fraction = (float)(TRAIL_LENGTH - i) / (float)TRAIL_LENGTH;
                    float alpha = fraction * 0.4f; // 0.4f sets the maximum brightness of the trail

                    // Slightly shrink the trail circles as they go back
                    float trail_radius = Ball1.radius * fraction;

                    DrawCircleV(Ball1.previous_positions[i], trail_radius, Fade(RED, alpha));
                }
                // Draw ball
                DrawCircle(Ball1.x,Ball1.y,Ball1.radius,RED);
                // Draw text at the top for Player 1 and 2 score
                DrawText(TextFormat("%i",Player1.score),screen_width/4,20,20,WHITE);
                DrawText(TextFormat("%i",Player2.score),3*screen_width/4,20,20,WHITE);
                break;
            case STATE_GAME_OVER:
                // Final victory screen
                DrawText("GAME OVER", screen_width / 2 - MeasureText("GAME OVER", 50) / 2, 100, 50, RED);

                // Show the correct winner on screen (corrected with TextFormat)
                const char* winnerText = TextFormat("Player %i Wins!", winner);
                DrawText(winnerText, screen_width/ 2 - MeasureText(winnerText, 30) / 2, 200, 30, WHITE);

                DrawText("Press ENTER to return to Menu", screen_width / 2 - MeasureText("Press ENTER to return to Menu", 20) / 2, 300, 20, GRAY);
                break;

        }
        EndDrawing();
    }
    // Audio cleanup
    UnloadSound(bounce_sound);
    UnloadSound(point_sound);
    CloseAudioDevice();

    // Close and Clear Screen
    CloseWindow();
    return 0;
}
Wave GenerateSyntheticBeep(int frequency, float duration) {
    Wave wave= {0};
    wave.frameCount = (unsigned int)(44100 * duration);
    wave.sampleRate = 44100;
    wave.sampleSize = 16;
    wave.channels = 1;

    // Allocate space in memory for audio
    short *data = (short *)MemAlloc(wave.frameCount * sizeof(short));
    for (unsigned int i = 0; i < wave.frameCount; i++) {
        // Generate clean sine wave
        float t = (float)i / 44100.0f;
        data[i] = (short)(sinf(2.0f * PI * frequency * t) * 16000.0f); // Moderate amplitude
    }
    wave.data = data;
    return wave;
}