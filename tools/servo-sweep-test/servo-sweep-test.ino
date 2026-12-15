const int PIN = 18;
void ang(int a){ ledcWrite(PIN, (500 + a*2000/180) * 65535L / 20000); }
void setup(){ Serial.begin(115200); ledcAttach(PIN, 50, 16); }
void loop(){ Serial.println("60"); ang(60); delay(1000); Serial.println("120"); ang(120); delay(1000); }
