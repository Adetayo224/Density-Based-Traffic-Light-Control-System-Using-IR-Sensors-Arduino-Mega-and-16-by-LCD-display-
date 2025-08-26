#include <Wire.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);

// IR Sensor pins
int sensorsLane1[] = {2, 3, 4, 5, 6, 7};
int sensorsLane2[] = {8, 9, 10, 11, 12, 13};
int sensorsLane3[] = {22, 23, 24, 25, 26, 27};
int sensorsLane4[] = {28, 29, 30, 31, 32, 33};

// LED pins [R, Y, G]
int lane1LED[] = {34, 35, 36};
int lane2LED[] = {37, 38, 39};
int lane3LED[] = {40, 41, 42};
int lane4LED[] = {43, 44, 45};

int lastGreenLane = -1;

void setup() {
  Serial.begin(9600);

  lcd.begin();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Traffic System");
  delay(2000);
  lcd.clear();

  // Set sensors as input
  for (int i = 0; i < 6; i++) {
    pinMode(sensorsLane1[i], INPUT);
    pinMode(sensorsLane2[i], INPUT);
    pinMode(sensorsLane3[i], INPUT);
    pinMode(sensorsLane4[i], INPUT);
  }

  // Set LEDs as output
  for (int i = 0; i < 3; i++) {
    pinMode(lane1LED[i], OUTPUT);
    pinMode(lane2LED[i], OUTPUT);
    pinMode(lane3LED[i], OUTPUT);
    pinMode(lane4LED[i], OUTPUT);
  }
}

void loop() {
  int count1 = countCars(sensorsLane1);
  int count2 = countCars(sensorsLane2);
  int count3 = countCars(sensorsLane3);
  int count4 = countCars(sensorsLane4);

  Serial.print("Lane 1: "); Serial.print(count1);
  Serial.print(" | Lane 2: "); Serial.print(count2);
  Serial.print(" | Lane 3: "); Serial.print(count3);
  Serial.print(" | Lane 4: "); Serial.println(count4);

  // Check if all lanes are empty
  if (count1 == 0 && count2 == 0 && count3 == 0 && count4 == 0) {
    allGreenMode();
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("ALL CLEAR");
    delay(2000);
    return; // Skip the rest of the loop
  }

  // Show car counts on LCD for 3 seconds
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("L1:"); lcd.print(count1);
  lcd.print(" L2:"); lcd.print(count2);
  lcd.setCursor(0, 1);
  lcd.print("L3:"); lcd.print(count3);
  lcd.print(" L4:"); lcd.print(count4);
  delay(3000);

  // Find max lane
  int maxLane = getMaxLane(count1, count2, count3, count4);

  // Avoid same lane twice in a row
  if (maxLane == lastGreenLane) {
    maxLane = getNextBestLane(count1, count2, count3, count4, lastGreenLane);
  }

  if (maxLane == -1) maxLane = 1; // Fallback

  lastGreenLane = maxLane;

  // Determine green time dynamically (10–20s)
  int greenTime = getGreenTime(maxLane, count1, count2, count3, count4);

  // Yellow light ON before green
  activateYellow(maxLane);
  delay(2000); // Yellow light for 2 seconds

  // Green light ON
  activateLane(maxLane);

  // Countdown on LCD
  for (int i = greenTime; i >= 0; i--) {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Lane ");
    lcd.print(maxLane);
    lcd.print(" GO");
    lcd.setCursor(0, 1);
    lcd.print("Time: ");
    lcd.print(i);
    lcd.print("s");
    delay(1000);
  }
}

int countCars(int sensors[]) {
  int count = 0;
  for (int i = 0; i < 6; i++) {
    if (digitalRead(sensors[i]) == LOW) count++; // Active LOW for IR sensors
  }
  return count;
}

int getMaxLane(int c1, int c2, int c3, int c4) {
  int maxLane = 1;
  int maxCount = c1;
  if (c2 > maxCount) { maxLane = 2; maxCount = c2; }
  if (c3 > maxCount) { maxLane = 3; maxCount = c3; }
  if (c4 > maxCount) { maxLane = 4; maxCount = c4; }
  return maxLane;
}

int getNextBestLane(int c1, int c2, int c3, int c4, int exclude) {
  int counts[4] = {c1, c2, c3, c4};
  int bestLane = -1;
  int bestCount = -1;
  for (int i = 0; i < 4; i++) {
    if ((i+1) != exclude && counts[i] > bestCount) {
      bestCount = counts[i];
      bestLane = i+1;
    }
  }
  return bestLane;
}

int getGreenTime(int lane, int c1, int c2, int c3, int c4) {
  int cars = 0;
  if (lane == 1) cars = c1;
  if (lane == 2) cars = c2;
  if (lane == 3) cars = c3;
  if (lane == 4) cars = c4;
  return map(cars, 0, 6, 10, 20); // New timing range (10-20s)
}

void activateLane(int lane) {
  // All RED first
  digitalWrite(lane1LED[0], HIGH);
  digitalWrite(lane2LED[0], HIGH);
  digitalWrite(lane3LED[0], HIGH);
  digitalWrite(lane4LED[0], HIGH);

  // Turn all GREEN OFF first
  digitalWrite(lane1LED[2], LOW);
  digitalWrite(lane2LED[2], LOW);
  digitalWrite(lane3LED[2], LOW);
  digitalWrite(lane4LED[2], LOW);

  // Selected lane GREEN, others stay RED
  if (lane == 1) { digitalWrite(lane1LED[2], HIGH); digitalWrite(lane1LED[0], LOW); }
  if (lane == 2) { digitalWrite(lane2LED[2], HIGH); digitalWrite(lane2LED[0], LOW); }
  if (lane == 3) { digitalWrite(lane3LED[2], HIGH); digitalWrite(lane3LED[0], LOW); }
  if (lane == 4) { digitalWrite(lane4LED[2], HIGH); digitalWrite(lane4LED[0], LOW); }
}

void activateYellow(int lane) {
  // All yellow off first
  digitalWrite(lane1LED[1], LOW);
  digitalWrite(lane2LED[1], LOW);
  digitalWrite(lane3LED[1], LOW);
  digitalWrite(lane4LED[1], LOW);

  // Turn on yellow for the selected lane
  if (lane == 1) digitalWrite(lane1LED[1], HIGH);
  if (lane == 2) digitalWrite(lane2LED[1], HIGH);
  if (lane == 3) digitalWrite(lane3LED[1], HIGH);
  if (lane == 4) digitalWrite(lane4LED[1], HIGH);
}

void allGreenMode() {
  // All lanes GREEN, all RED and YELLOW off
  digitalWrite(lane1LED[0], LOW);
  digitalWrite(lane2LED[0], LOW);
  digitalWrite(lane3LED[0], LOW);
  digitalWrite(lane4LED[0], LOW);

  digitalWrite(lane1LED[1], LOW);
  digitalWrite(lane2LED[1], LOW);
  digitalWrite(lane3LED[1], LOW);
  digitalWrite(lane4LED[1], LOW);

  digitalWrite(lane1LED[2], HIGH);
  digitalWrite(lane2LED[2], HIGH);
  digitalWrite(lane3LED[2], HIGH);
  digitalWrite(lane4LED[2], HIGH);
}

