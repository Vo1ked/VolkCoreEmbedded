#include <Arduino.h>

class AcceleratingChasePattern {
private:
    const uint8_t* pins;
    uint8_t count;
    uint32_t start_interval;
    uint32_t interval;
    uint32_t last_update_time = 0; // Внутрішній таймер-секундомір
    uint8_t current_state = 0;
    uint32_t current_delay = 0;
    uint32_t current_blink_delay;
    uint32_t total_seconds_pass = 0;
    uint32_t time_when_divide_speed;
    uint32_t speed_divider;
    uint8_t current_index = 0;

    void show_all(){
        for (uint8_t i = 0; i < count; i++){
            digitalWrite(pins[i], HIGH);
        }
    }
    
    void hide_all(){
        for (uint8_t i = 0; i < count; i++){
            digitalWrite(pins[i], LOW);
        }
    }

    void change_diod(uint8_t next_diod_index){
    digitalWrite(pins[next_diod_index], HIGH);
    if(next_diod_index > 0)
      digitalWrite(pins[next_diod_index - 1], LOW);
    else
      digitalWrite(pins[count - 1], LOW);
    }

    void run_state(){
        switch (current_state)
        {
        case 0:
           { show_all();
            current_delay = start_interval;
            current_state = 1;
            break;
           }
        case 1:
        {
            hide_all();
            current_delay = start_interval;
            current_state = 2;
            break;
        }
        case 2:
        {
            if (current_delay <= 0)
            {
                current_state = 3;
                break;
            }

            uint32_t divider = 1;
            if (current_delay <= time_when_divide_speed)
            {
                divider = speed_divider;
            }

            change_diod(current_index);
            current_index++;
            if (current_index >= count)
            {
                current_index = 0;
                current_delay -= interval / divider;
            }
            break;
        }
        case 3:
            {
            current_delay = start_interval;
            current_state = 0;
            break;
            }
        default:
            break;
        }
    }
public:
    AcceleratingChasePattern(const uint8_t* pins_arg, uint8_t count_arg,
        uint32_t start_interval_arg, uint32_t interval_arg, 
        uint32_t time_when_divide_speed_arg = 150,uint32_t speed_divider_arg = 10): 
    pins(pins_arg), count(count_arg),
    start_interval(start_interval_arg),  current_blink_delay(start_interval_arg),
     interval(interval_arg), time_when_divide_speed(time_when_divide_speed_arg), speed_divider(speed_divider_arg){}

    void init() {
        for (uint8_t i = 0; i < count; i++) {
            pinMode(pins[i], OUTPUT);
            digitalWrite(pins[i], LOW);
        }
    }

    void tick(){
        total_seconds_pass += millis();
        if (total_seconds_pass >= current_delay)
        {
            run_state();
            total_seconds_pass = 0;
        }
    }
};
