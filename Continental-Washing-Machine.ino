/*
  This code has the goal of bringing an old Continental washing machine, whose control board is dead, back to life.
*/

#define pressure_switch 3
#define motor_clockwise 4
#define motor_counter 5
#define main_water_input 6
#define softerner_input 7
#define waterpump 8
#define signal 13

// Control Variable:
bool washing = true; // Tells the code if we are on the washing phase or not.
volatile bool motor_direction = false; // false = clockwise and true = counter clockwise.
bool rising = false;
bool complete_cycle = false;

void setup() {
  
  pinMode(pressure_switch, INPUT);
  pinMode(motor_clockwise, OUTPUT);
  pinMode(motor_counter, OUTPUT);
  pinMode(main_water_input, OUTPUT);
  pinMode(softerner_input, OUTPUT);
  pinMode(waterpump, OUTPUT);

  digitalWrite(signal, HIGH);
  delay(2000);
  digitalWrite(signal, LOW);

}

void loop() {
  // Here we check if the cycle is complete, if so, we lock the control in the signal phase, so the machien does not repeat the cycle:
  if(complete_cycle == true){
    while(true){
      digitalWrite(signal, HIGH);
      delay(500);
      digitalWrite(signal, LOW);
      delay(500);
    }
  }

  // Just to be safe, we pull low the two triac controllers and wait a bit for stabilization:
  motor_control_rountine(false);
  delayMicroseconds(200);

  // We check water level, if low, we add water:
  bool pressure_switch_val = digitalRead(pressure_switch);
  while(pressure_switch_val == 0){
    pressure_switch_val = digitalRead(pressure_switch);
    digitalWrite(main_water_input, HIGH);
    delay(100);
  }
  digitalWrite(main_water_input, LOW);

  // Reaching correct waterlevel we start our washing movement:
  unsigned long time_tracker = 0;
  while(washing == true){
    // Tracking washing time and switching motor direction:
    static uint8_t counter = 0;
    if(millis() - time_tracker >= 1500){
      counter++;
      time_tracker = millis();
      motor_direction = !motor_direction;
      motor_control_rountine(true);
    }else if(counter >= 200){
      motor_direction = false;
      washing = false;
    }
  }
  motor_control_rountine(false);

  // After washing, we turn on the waterpupm for about 4 minutes to empt the washing machine:
  digitalWrite(waterpump, HIGH);
  delay((4 * 60 * 1000)); // Delay of 4 minutes witht he waterpump on...
  digitalWrite(waterpump, LOW);

  // After empting we rinse the clothes:
  rising = true;
  digitalWrite(main_water_input, HIGH);
  digitalWrite(waterpump, HIGH);
  while(rising ==  true){
    motor_control_rountine(true);
    delay(8000);
    //motor_direction = !motor_direction;
    motor_control_rountine(false);
    delay(10000);
  }

  motor_control_rountine(false);
  digitalWrite(main_water_input, LOW);
  delay(60 * 1000);
  digitalWrite(waterpump, LOW);

  complete_cycle = true; // Here we signal that the cycle is complete, so that the machine does not repeat it.

}

//Routine to control the motor:
void motor_control_rountine(bool status){
  if(motor_direction == true && status){
    digitalWrite(motor_counter, LOW);
    digitalWrite(motor_clockwise, HIGH);
  }else if(status == true) {
    digitalWrite(motor_clockwise, LOW);
    digitalWrite(motor_counter, HIGH);
  }else{
    digitalWrite(motor_clockwise, LOW);
    digitalWrite(motor_counter, LOW);
  }
  
  return;
}

