#include <Wire.h>
#include <Servo.h>
#include <PID_v1.h>

// --- AYARLAR VE PINLER ---
#define MPU6050_ADDR 0x68
#define ESC_PIN      9
#define ESC_MIN      1000
#define ESC_MAX      2000
#define ESC_IDLE     1400   // ← ARTTIRILDI: kolu havada tutacak temel güç

Servo esc;

// --- PID DEĞİŞKENLERİ ---
double Setpoint = 0.0;
double Input    = 0;
double Output   = 0;

// --- PID KATSAYILARI ---
double Kp = 1;
double Ki = 0.5;
double Kd = 0.5;

PID myPID(&Input, &Output, &Setpoint, Kp, Ki, Kd, DIRECT);  // ← REVERSE → DIRECT

const unsigned long PID_INTERVAL = 10;
unsigned long lastTime = 0;

// --- SENSÖR DEĞİŞKENLERİ ---
int16_t accelX, accelY, accelZ, gyroX, gyroY, gyroZ;
float compAngle = 0;
float gyroBiasX = 0;
float angleOffset = 0;

void mpuInit();
void calibrateGyro();
void readMPU6050();
void calculateAngle(float dt);
void controlMotor();
void tunePID();

void setup() {
  Serial.begin(115200);

  esc.attach(ESC_PIN);
  Serial.println("ESC Kalibrasyonu Basliyor...");
  esc.writeMicroseconds(ESC_MAX);
  delay(5000);
  esc.writeMicroseconds(ESC_MIN);
  delay(4000);
  esc.writeMicroseconds(ESC_MIN);
  Serial.println("ESC Hazir!");

  Wire.begin();
  Wire.setClock(400000);
  mpuInit();
  calibrateGyro();

  myPID.SetMode(AUTOMATIC);
  myPID.SetSampleTime(PID_INTERVAL);
  myPID.SetOutputLimits(-500, 500);

  Serial.println("PID Basladi. Hedef: 0 derece (fiziksel 90 derece)");
  Serial.println("u/j=Kp  i/k=Ki  o/l=Kd  r=reset  d=yon  +/-=IDLE ayar");

  lastTime = millis();
}

void loop() {
  unsigned long now = millis();

  if (now - lastTime >= PID_INTERVAL) {
    float dt = (float)(now - lastTime) / 1000.0;
    lastTime = now;

    readMPU6050();
    calculateAngle(dt);

    Input = compAngle;
    myPID.Compute();

    controlMotor();
    tunePID();

    static int skip = 0;
    if (skip++ > 10) {
      Serial.print("Aci: ");     Serial.print(compAngle, 1);
      Serial.print(" | Hata: "); Serial.print(Input - Setpoint, 1);
      Serial.print(" | PID: ");  Serial.print(Output, 1);
      Serial.print(" | ESC: ");  Serial.println(esc.readMicroseconds());
      skip = 0;
    }
  }
}

// ---------------- MPU6050 ----------------
void mpuInit() {
  Wire.beginTransmission(MPU6050_ADDR);
  Wire.write(0x6B); Wire.write(0x00);
  Wire.endTransmission(true);
  delay(100);

  Wire.beginTransmission(MPU6050_ADDR);
  Wire.write(0x1B); Wire.write(0x00);
  Wire.endTransmission(true);

  Wire.beginTransmission(MPU6050_ADDR);
  Wire.write(0x1C); Wire.write(0x00);
  Wire.endTransmission(true);
}

void calibrateGyro() {
  Serial.println("Kol 90 derecede dik tutun... Kalibrasyon basliyor.");
  delay(2000);

  long sum = 0;
  for (int i = 0; i < 1000; i++) {
    readMPU6050();
    sum += gyroX;
    delay(2);
  }
  gyroBiasX = (float)sum / 1000.0 / 131.0;

  readMPU6050();
  float rawAngle = atan2((float)accelY, (float)accelZ) * 180.0 / PI;
  angleOffset = rawAngle;
  compAngle = 0;

  Serial.print("Kalibrasyon OK. Offset: ");
  Serial.println(rawAngle);
}

void readMPU6050() {
  Wire.beginTransmission(MPU6050_ADDR);
  Wire.write(0x3B);
  Wire.endTransmission(false);
  Wire.requestFrom(MPU6050_ADDR, 14, true);

  accelX = (Wire.read() << 8) | Wire.read();
  accelY = (Wire.read() << 8) | Wire.read();
  accelZ = (Wire.read() << 8) | Wire.read();
  Wire.read(); Wire.read();
  gyroX  = (Wire.read() << 8) | Wire.read();
  gyroY  = (Wire.read() << 8) | Wire.read();
  gyroZ  = (Wire.read() << 8) | Wire.read();
}

void calculateAngle(float dt) {
  float rawAngle   = atan2((float)accelY, (float)accelZ) * 180.0 / PI;
  float accelAngle = rawAngle - angleOffset;
  float gyroRate   = (gyroX / 131.0) - gyroBiasX;
  compAngle = 0.98 * (compAngle + gyroRate * dt) + 0.02 * accelAngle;
}

// ---------------- MOTOR ----------------
bool pidReverse = false;   // DIRECT modda başlıyor

void controlMotor() {
  if (abs(compAngle) > 45.0) {
    esc.writeMicroseconds(ESC_MIN);
    myPID.SetMode(MANUAL);
    Output = 0;
    myPID.SetMode(AUTOMATIC);
    Serial.println("GUVENLIK: Aci limiti asildi, motor durduruldu!");
    return;
  }

  int escValue = ESC_IDLE + (int)Output;
  escValue = constrain(escValue, ESC_MIN, ESC_MAX);
  esc.writeMicroseconds(escValue);
}

// ---------------- SERİAL AYAR ----------------
int idleAdjust = 0;

void tunePID() {
  if (Serial.available()) {
    char cmd = Serial.read();

    if      (cmd == 'u') Kp += 0.1;
    else if (cmd == 'j') Kp -= 0.1;
    else if (cmd == 'i') Ki += 0.05;
    else if (cmd == 'k') Ki -= 0.05;
    else if (cmd == 'o') Kd += 0.1;
    else if (cmd == 'l') Kd -= 0.1;
    else if (cmd == 'r') {
      myPID.SetMode(MANUAL);
      Output = 0;
      myPID.SetMode(AUTOMATIC);
      Serial.println("Integral Reset!");
    }
    else if (cmd == 'd') {
      pidReverse = !pidReverse;
      myPID.SetControllerDirection(pidReverse ? REVERSE : DIRECT);
      Serial.print("PID Yon: ");
      Serial.println(pidReverse ? "REVERSE" : "DIRECT");
    }
    else if (cmd == '+') {
      idleAdjust += 20;
      Serial.print("IDLE: "); Serial.println(ESC_IDLE + idleAdjust);
    }
    else if (cmd == '-') {
      idleAdjust -= 20;
      Serial.print("IDLE: "); Serial.println(ESC_IDLE + idleAdjust);
    }

    if (Kp < 0) Kp = 0;
    if (Ki < 0) Ki = 0;
    if (Kd < 0) Kd = 0;

    myPID.SetTunings(Kp, Ki, Kd);

    Serial.print("Kp: "); Serial.print(Kp);
    Serial.print(" Ki: "); Serial.print(Ki);
    Serial.print(" Kd: "); Serial.println(Kd);
  }
}