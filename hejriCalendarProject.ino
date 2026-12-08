#include "DisplayManager.h"

DisplayManager display;

void setup() {
  // put your setup code here, to run once:
  Serial.begin(115200);
  
  delay(500);
  
  Serial.println();
  Serial.println("=================================");
  Serial.println("  Tunisian Calendar Project   ");
  Serial.println("=================================");

  // Init epaper display 
  display.begin();

  Serial.printf("Screen: %d x %d\n", display.width(), display.height());

  // Draw test pattern
  display.drawCalender();

  // Hibernate after refresh
  display.sleep();

}

void loop() {
  // put your main code here, to run repeatedly:

}
