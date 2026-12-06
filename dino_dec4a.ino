
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);

#define BUTTON 2

// Obstacle types
#define SMALL_TREE 0
#define TALL_TREE 1
#define HIGH_BIRD 2
#define LOW_BIRD 3

// Dinosaur running frame 1
byte dino1[8] = {
  B00111,
  B00101,
  B00111,
  B10110,
  B11111,
  B01110,
  B01010,
  B01000
};

// Dinosaur running frame 2
byte dino2[8] = {
  B00111,
  B00101,
  B00111,
  B10110,
  B11111,
  B01110,
  B01000,
  B01010
};

// Jumping dinosaur
byte dinoJump[8] = {
  B00111,
  B00101,
  B00111,
  B10110,
  B11111,
  B01110,
  B01010,
  B00000
};

// Small tree
byte smallTree[8] = {
  B00000,
  B00000,
  B00100,
  B00100,
  B10101,
  B11111,
  B00100,
  B00100
};

// Tall tree
byte tallTree[8] = {
  B00100,
  B01110,
  B01110,
  B11111,
  B11111,
  B00100,
  B00100,
  B00100
};

// Bird frame 1
byte bird1[8] = {
  B00000,
  B00000,
  B00100,
  B01110,
  B11111,
  B00100,
  B00000,
  B00000
};

// Bird frame 2
byte bird2[8] = {
  B00000,
  B00000,
  B00000,
  B10001,
  B01110,
  B00100,
  B00000,
  B00000
};

// Game variables
int obstaclePosition = 15;
int obstacleType = SMALL_TREE;
int score = 0;

int moveSpeed = 300;
int nextSpeedScore = 5;
int spawnDelay = 0;

bool jumping = false;
bool gameActive = false;
bool frame = false;

unsigned long jumpStart = 0;
unsigned long jumpDuration = 500;

unsigned long lastMove = 0;
unsigned long lastAnimation = 0;
unsigned long lastRender = 0;

// Button debounce
bool lastReading = HIGH;
bool stableButton = HIGH;
unsigned long debounceTime = 0;

// Button detection
bool buttonPressed() {
  bool reading = digitalRead(BUTTON);

  if (reading != lastReading) {
    lastReading = reading;
    debounceTime = millis();
  }

  if (millis() - debounceTime > 35) {
    if (reading != stableButton) {
      stableButton = reading;

      if (stableButton == LOW) {
        return true;
      }
    }
  }

  return false;
}

// Random obstacle
void newObstacle() {
  obstaclePosition = 15;
  obstacleType = random(0, 4);
}

// Start game
void startGame() {
  score = 0;
  moveSpeed = 300;
  nextSpeedScore = 5;

  obstacleType = SMALL_TREE;
  obstaclePosition = 15;
  spawnDelay = 0;

  jumping = false;
  frame = false;

  gameActive = true;

  lastMove = millis();
  lastAnimation = millis();
  lastRender = 0;

  lcd.clear();
}

// Game over
void gameOver() {
  gameActive = false;
  jumping = false;

  lcd.clear();

  lcd.setCursor(3, 0);
  lcd.print("GAME OVER!");

  lcd.setCursor(0, 1);
  lcd.print("SCORE:");
  lcd.print(score);

  lcd.setCursor(10, 1);
  lcd.print("RETRY");
}

// Start jump according to obstacle

void makeJump() {

  if (jumping) return;

  // Same jump duration for every obstacle
  jumpDuration = 750;

  jumping = true;
  jumpStart = millis();
}


// Display game
void drawGame() {

  char top[17] = "                ";
  char bottom[17] = "                ";

  // Score
  snprintf(top + 10, 7, "S:%04d", score);

  // Dinosaur
  if (jumping) {
    top[1] = 2;
  }
  else {
    bottom[1] = frame ? 0 : 1;
  }

  // Obstacle
  if (obstaclePosition >= 0 &&
      obstaclePosition < 16) {

    if (obstacleType == SMALL_TREE) {
      bottom[obstaclePosition] = 3;
    }

    else if (obstacleType == TALL_TREE) {
      bottom[obstaclePosition] = 4;
    }

    else if (obstacleType == HIGH_BIRD) {
      top[obstaclePosition] = frame ? 5 : 6;
    }

    else if (obstacleType == LOW_BIRD) {
      bottom[obstaclePosition] = frame ? 5 : 6;
    }
  }

  lcd.setCursor(0, 0);
  lcd.print(top);

  lcd.setCursor(0, 1);
  lcd.print(bottom);
}

// Setup
void setup() {

  pinMode(BUTTON, INPUT_PULLUP);

  lcd.init();
  lcd.backlight();

  lcd.createChar(0, dino1);
  lcd.createChar(1, dino2);
  lcd.createChar(2, dinoJump);
  lcd.createChar(3, smallTree);
  lcd.createChar(4, tallTree);
  lcd.createChar(5, bird1);
  lcd.createChar(6, bird2);

  randomSeed(analogRead(A0));

  lcd.setCursor(2, 0);
  lcd.print("DINO RUNNER");

  lcd.setCursor(1, 1);
  lcd.print("PRESS TO START");
}

// Main game
void loop() {

  unsigned long now = millis();

  // Button
  if (buttonPressed()) {

    if (!gameActive) {
      startGame();
    }
    else {
      makeJump();
    }
  }

  if (!gameActive) return;

  // Finish jumping
  if (jumping && now - jumpStart >= jumpDuration) {
    jumping = false;
  }

  // Move obstacles
  if (now - lastMove >= moveSpeed) {

    lastMove = now;

    if (obstaclePosition >= 0) {

      // Collision detection
      if (obstaclePosition == 1) {

        bool collision = false;

        if (obstacleType == HIGH_BIRD) {
          collision = jumping;
        }
        else {
          collision = !jumping;
        }

        if (collision) {
          gameOver();
          return;
        }
      }

      obstaclePosition--;

      // Score
      if (obstaclePosition == 0) {
        score++;

        // Increase speed every 5 points
        if (score >= nextSpeedScore) {

          if (moveSpeed > 110) {
            moveSpeed -= 20;
          }

          nextSpeedScore += 5;
        }
      }
    }

    else {

      if (spawnDelay > 0) {
        spawnDelay--;
      }
      else {
        newObstacle();
      }
    }
  }

  // Animation
  if (now - lastAnimation >= 150) {
    lastAnimation = now;
    frame = !frame;
  }

  // LCD refresh
  if (now - lastRender >= 80) {
    lastRender = now;
    drawGame();
  }
}
