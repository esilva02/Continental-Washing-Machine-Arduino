/*
  This code has the goal of bringing an old Continental washing machine, whose control board is dead, back to life.
*/

#define main_water_input 2
#define pressure_switch_full_level 3
#define washing_signal 4
#define soak_signal 5
#define rising_signal 6
#define spin_signal 7
#define enter_pin 8
#define pressure_switch_empty_level 9
#define motor_counter 10
#define motor_clockwise 11
#define waterpump 12

//#define softerner_input 8



// Control Variable:
bool washing = true; // Tells the code if we are on the washing phase or not.
bool motor_direction = false; // false = clockwise and true = counter clockwise.
bool rising = false;
bool complete_cycle = false;
bool soak_clothes = false;
bool soak_cond = false;

// Level return structure:
struct LevelReturn {
  bool values[2];
};

void setup() {
  
  pinMode(pressure_switch_empty_level, INPUT);
  pinMode(pressure_switch_full_level, INPUT);
  pinMode(motor_clockwise, OUTPUT);
  pinMode(motor_counter, OUTPUT);
  pinMode(main_water_input, OUTPUT);
  //pinMode(softerner_input, OUTPUT);
  pinMode(waterpump, OUTPUT);
  pinMode(washing_signal, INPUT);
  pinMode(rising_signal, INPUT);
  pinMode(spin_signal, INPUT);
  pinMode(soak_signal, INPUT);
  pinMode(enter_pin, INPUT);

}

void loop() {
  // Just to be safe, we pull low the two triac controllers and wait a bit for stabilization:
  motor_control_rountine(false);
  delayMicroseconds(200);

  // We check the signal buttons until the enter signal arrives:
  bool wash_cond = false;
  bool rinse_cond = false;
  bool spin_cond = false;
  bool enter_pin_signal = true;
  do{
    wash_cond = digitalRead(washing_signal);
    soak_cond = digitalRead(soak_signal);
    rinse_cond = digitalRead(rising_signal);
    spin_cond = digitalRead(spin_signal);
    enter_pin_signal = digitalRead(enter_pin);
  }while(enter_pin_signal == 0);

  if(wash_cond == true){
    fill_up();
    wash();
  }
  if(rinse_cond == true){
    rinse_clothes();
  }
  if(spin_cond == true){
    spin();
  }

  motor_control_rountine(false);
  digitalWrite(main_water_input, LOW);
  delay(60 * 1000);
  digitalWrite(waterpump, LOW);

  complete_cycle = true; // Here we signal that the cycle is complete, so that the machine does not repeat it.
  while (complete_cycle == true) {
    delay(5000);
  }
}

void fill_up(){
  // We check water level, if low, we add water:
  LevelReturn current_level = checkLevel();
  while(current_level.values[1] == 0){
    current_level = checkLevel();
    digitalWrite(main_water_input, HIGH);
    delay(100);
  }
  digitalWrite(main_water_input, LOW);
}

void wash(){
  washing = true;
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

    // if(soak_cond == true && counter == 100){
    //   delay(5 * 60 * 1000); // Soak for 5 minutes
    // }
  }
  motor_control_rountine(false);
  empty();
}

void rinse_clothes(){
  byte MAX_CYCLE = 15;
  bool rising = true;
  byte cycle_tracker = 0;
  digitalWrite(main_water_input, HIGH);
  digitalWrite(waterpump, HIGH);
  while(rising ==  true){
    motor_control_rountine(true);
    delay(4000);
    //motor_direction = !motor_direction;
    motor_control_rountine(false);
    cycle_tracker++;
    if(cycle_tracker >= MAX_CYCLE){
      rising = false;
    }
    delay(10000);
  }

  digitalWrite(main_water_input, LOW);
  delay(60 * 1000);
  digitalWrite(waterpump, LOW);
}

void empty(){
  LevelReturn current_level = checkLevel();
  while (current_level.values[0] != 0) {
    digitalWrite(waterpump, HIGH);
  }
  delay(60 * 1000);
  digitalWrite(waterpump, LOW);
}

void spin(){
  motor_direction = true;
  byte MAX_CYCLES = 6;
  int track_cycles = 0;
  int cycles_progression = 5;
  while (track_cycles <= MAX_CYCLES){
    motor_control_rountine(true);
    int calc_delay =  ((pow(cycles_progression, 2))/50);
    if(calc_delay <= 0) calc_delay = 1;
    delay(calc_delay * 1000);
    motor_control_rountine(false);
    delay(calc_delay * 2 * 1000);
    cycles_progression = cycles_progression + 5;
    track_cycles++;
  }
  motor_control_rountine(false);
}

LevelReturn checkLevel(){
  LevelReturn level_state = {digitalRead(pressure_switch_empty_level), digitalRead(pressure_switch_full_level)};
  return level_state;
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


