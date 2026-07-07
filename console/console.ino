#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h> 

// ---------------- OLED Configuration ----------------
#define i2c_Address 0x3c
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
Adafruit_SH1106G display = Adafruit_SH1106G(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// ---------------- Joystick Configuration ----------------
#define JOY_X A0
#define JOY_Y A1
#define JOY_SW 2 // The joystick click

// Analog thresholds for movement
const int JOY_CENTER = 512;
const int THRESHOLD = 200; 

// ---------------- Game State Machine ----------------
enum GameState {
  STATE_MENU,
  STATE_PONG,
  STATE_SNAKE,
  STATE_TETRIS,
  STATE_ASHI_EASTER_EGG
};
GameState currentState = STATE_MENU;

// ---------------- Secret Trigger Variable ----------------
bool isProposalMode = false;

// ---------------- Menu Variables ----------------
int menuSelection = 0;
const int NUM_MENU_ITEMS = 3;
bool joystickMoved = false;

// ---------------- Pong Variables ----------------
int paddle1Y = 24, paddle2Y = 24;
const int paddleHeight = 16, paddleWidth = 3;
float ballX = 64, ballY = 32;
float ballSpeedX = 2.5, ballSpeedY = 1.5;
int score1 = 0, score2 = 0;
const int WINNING_SCORE = 5; // Reaching this triggers the win

void setup() {
  Serial.begin(9600);
  
  // Initialize Joystick Switch with Internal Pullup
  pinMode(JOY_SW, INPUT_PULLUP);

  // Initialize Display
  if (!display.begin(i2c_Address, true)) {
    Serial.println(F("SH1106 allocation failed"));
    for(;;);
  }
  
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SH110X_WHITE);
  display.setCursor(20, 25);
  display.println("MEGA OS BOOTING...");
  display.display();
  delay(1500);
}

void loop() {
  display.clearDisplay();

  switch (currentState) {
    case STATE_MENU:
      runMenu();
      break;
    case STATE_PONG:
      runPong();
      break;
    case STATE_SNAKE:
      display.setCursor(10, 30);
      display.print("SNAKE ENGINE NULL");
      handleExitToMenu();
      break;
    case STATE_TETRIS:
      display.setCursor(10, 30);
      display.print("TETRIS ENGINE NULL");
      handleExitToMenu();
      break;
    case STATE_ASHI_EASTER_EGG:
      runCinematicSequence();
      break;
  }
  
  display.display();
}

// ========================================================
// ENGINE: MAIN MENU
// ========================================================
void runMenu() {
  display.setTextSize(2);
  display.setCursor(15, 0);
  display.println("MEGA CADE");

  display.setTextSize(1);
  display.setCursor(30, 25);
  if (menuSelection == 0) display.print("> ");
  display.println("1. PONG");

  display.setCursor(30, 35);
  if (menuSelection == 1) display.print("> ");
  display.println("2. SNAKE");

  display.setCursor(30, 45);
  if (menuSelection == 2) display.print("> ");
  display.println("3. TETRIS");

  // Read Joystick
  int yVal = analogRead(JOY_Y);
  int xVal = analogRead(JOY_X);
  bool clicked = (digitalRead(JOY_SW) == LOW);

  // THE SECRET PASSWORD LOGIC: Joystick hard RIGHT + CLICK
  // This silently arms the proposal mode and drops you straight into Pong!
  if (xVal > 800 && clicked) {
    isProposalMode = true; 
    resetPong();
    currentState = STATE_PONG; 
    delay(500); // Debounce
    return;
  }

  // Menu Navigation
  if (yVal > JOY_CENTER + THRESHOLD && !joystickMoved) { 
    menuSelection = (menuSelection + 1) % NUM_MENU_ITEMS;
    joystickMoved = true;
  }
  else if (yVal < JOY_CENTER - THRESHOLD && !joystickMoved) { 
    menuSelection = (menuSelection - 1 + NUM_MENU_ITEMS) % NUM_MENU_ITEMS;
    joystickMoved = true;
  }
  else if (clicked && !joystickMoved) {
    joystickMoved = true;
    if (menuSelection == 0) resetPong();
    if (menuSelection == 0) currentState = STATE_PONG;
    if (menuSelection == 1) currentState = STATE_SNAKE;
    if (menuSelection == 2) currentState = STATE_TETRIS;
  }
  
  if (yVal > JOY_CENTER - THRESHOLD && yVal < JOY_CENTER + THRESHOLD && !clicked) {
    joystickMoved = false;
  }
}

// ========================================================
// ENGINE: PONG 
// ========================================================
void runPong() {
  int yVal = analogRead(JOY_Y);

  // Player 1 (Left Paddle)
  if (yVal < JOY_CENTER - THRESHOLD && paddle1Y > 0) paddle1Y -= 3;
  if (yVal > JOY_CENTER + THRESHOLD && paddle1Y < SCREEN_HEIGHT - paddleHeight) paddle1Y += 3;
  
  // AI (Right Paddle)
  if (ballY < paddle2Y + (paddleHeight/2) && paddle2Y > 0) paddle2Y -= 2;
  if (ballY > paddle2Y + (paddleHeight/2) && paddle2Y < SCREEN_HEIGHT - paddleHeight) paddle2Y += 2;

  // Ball Physics
  ballX += ballSpeedX;
  ballY += ballSpeedY;

  if (ballY <= 0 || ballY >= SCREEN_HEIGHT - 2) ballSpeedY = -ballSpeedY;

  // Collisions
  if (ballX <= paddleWidth && ballY >= paddle1Y && ballY <= paddle1Y + paddleHeight) {
    ballSpeedX = -ballSpeedX;
    ballX = paddleWidth + 1; 
  }
  
  if (ballX >= SCREEN_WIDTH - paddleWidth - 2 && ballY >= paddle2Y && ballY <= paddle2Y + paddleHeight) {
    ballSpeedX = -ballSpeedX;
    ballX = SCREEN_WIDTH - paddleWidth - 3;
  }

  // Scoring
  if (ballX < 0) { score2++; resetBall(); }
  if (ballX > SCREEN_WIDTH) { score1++; resetBall(); }

  // ----------------------------------------------------
  // THE WIN CONDITION & CINEMATIC INTERCEPT
  // ----------------------------------------------------
  if (score1 >= WINNING_SCORE) {
    // If the secret code was entered in the menu, intercept the win!
    if (isProposalMode) {
      currentState = STATE_ASHI_EASTER_EGG;
      isProposalMode = false; // Reset the flag
    } else {
      currentState = STATE_MENU; // Normal win returns to menu
    }
  } else if (score2 >= WINNING_SCORE) {
    currentState = STATE_MENU; // If AI wins, return to menu
  }

  // Render Graphics
  display.drawRect(0, paddle1Y, paddleWidth, paddleHeight, SH110X_WHITE);
  display.drawRect(SCREEN_WIDTH - paddleWidth, paddle2Y, paddleWidth, paddleHeight, SH110X_WHITE); 
  display.fillRect((int)ballX, (int)ballY, 2, 2, SH110X_WHITE); 
  
  for (int i = 0; i < SCREEN_HEIGHT; i += 4) {
    display.drawPixel(SCREEN_WIDTH / 2, i, SH110X_WHITE);
  }
  display.setCursor(45, 2); display.print(score1);
  display.setCursor(75, 2); display.print(score2);

  handleExitToMenu();
}

void resetBall() {
  ballX = 64; ballY = 32;
  ballSpeedX = -ballSpeedX; 
  delay(500); 
}

void resetPong() {
  score1 = 0; score2 = 0;
  isProposalMode = false; // Failsafe reset
  resetBall();
}

// ========================================================
// ENGINE: THE CINEMATIC SEQUENCE
// ========================================================
void runCinematicSequence() {
  display.setTextSize(1);
  
  // Scene 1
  display.clearDisplay();
  display.setCursor(20, 30);
  display.print("SYSTEM OVERRIDE");
  display.display();
  delay(2500);
  
  // Scene 2
  display.clearDisplay();
  display.setCursor(15, 20);
  display.print("I still remember");
  display.setCursor(5, 35);
  display.print("the first time I saw");
  display.setCursor(25, 50);
  display.print("you in class...");
  display.display();
  delay(4000);

  // Scene 3
  display.clearDisplay();
  display.setCursor(15, 20);
  display.print("To be honest, my");
  display.setCursor(10, 35);
  display.print("attendance only got");
  display.setCursor(0, 50);
  display.print("better because of you.");
  display.display();
  delay(4000);
  
  // Final Scene
  display.clearDisplay();
  display.setTextSize(2);
  display.setCursor(35, 10);
  display.print("Ashi,");
  display.setTextSize(1);
  display.setCursor(15, 35);
  display.print("Will you go on a");
  display.setCursor(25, 50);
  display.print("date with me?");
  display.display();
  
  // Lock the screen until clicked
  while(digitalRead(JOY_SW) == HIGH) {
      delay(10);
  }
  currentState = STATE_MENU;
  delay(300); // debounce
}

void handleExitToMenu() {
  if (digitalRead(JOY_SW) == LOW) {
    currentState = STATE_MENU;
    isProposalMode = false; // Wipe the flag if they quit early
    delay(300);
  }
}