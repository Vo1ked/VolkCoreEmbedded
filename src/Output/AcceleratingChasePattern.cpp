#include <Arduino.h>

class AcceleratingChasePattern {
private:
    const uint8_t* _pins;
    uint8_t _count;
    uint32_t _startInterval;
    uint32_t _interval;
    uint32_t _lastUpdateTime = 0; // Внутрішній таймер-секундомір
    uint8_t _currentState = 0;
    uint32_t _currentDelay = 0;
    uint32_t _currentBlinkDelay;
    uint32_t _totalSecondsPass = 0;
    uint32_t _timeWhenDivideSpeed;
    uint32_t _speedDivider;
    uint8_t _currentIndex = 0;

    void showAll(){
        for (uint8_t i = 0; i < _count; i++){
            digitalWrite(_pins[i], HIGH);
        }
    }
    
    void hideAll(){
        for (uint8_t i = 0; i < _count; i++){
            digitalWrite(_pins[i], LOW);
        }
    }

    void changeDiod(uint8_t nextDiodIndex){
    digitalWrite(_pins[nextDiodIndex], HIGH);
    if(nextDiodIndex > 0)
      digitalWrite(_pins[nextDiodIndex - 1], LOW);
    else
      digitalWrite(_pins[_count - 1], LOW);
    }

    void runState(){
        switch (_currentState)
        {
        case 0:
           { showAll();
            _currentDelay = _startInterval;
            _currentState = 1;
            break;
           }
        case 1:
        {
            hideAll();
            _currentDelay = _startInterval;
            _currentState = 2;
            break;
        }
        case 2:
        {
            if (_currentDelay <= 0)
            {
                _currentState = 3;
                break;
            }

            uint32_t divider = 1;
            if (_currentDelay <= _timeWhenDivideSpeed)
            {
                divider = _speedDivider;
            }

            changeDiod(_currentIndex);
            _currentIndex++;
            if (_currentIndex >= _count)
            {
                _currentIndex = 0;
                _currentDelay -= _interval / divider;
            }
            break;
        }
        case 3:
            {
            _currentDelay = _startInterval;
            _currentState = 0;
            break;
            }
        default:
            break;
        }
    }
public:
    AcceleratingChasePattern(const uint8_t* pins, uint8_t count,
        uint32_t startInterval, uint32_t interval, 
        uint32_t timeWhenDivideSpeed = 150,uint32_t speedDivider = 10): 
    _pins(pins), _count(count),
    _startInterval(startInterval),  _currentBlinkDelay(startInterval),
     _interval(interval), _timeWhenDivideSpeed(timeWhenDivideSpeed), _speedDivider(speedDivider){}

    void init() {
        for (uint8_t i = 0; i < _count; i++) {
            pinMode(_pins[i], OUTPUT);
            digitalWrite(_pins[i], LOW);
        }
    }

    void tick(){
        _totalSecondsPass += millis();
        if (_totalSecondsPass >= _currentDelay)
        {
            runState();
            _totalSecondsPass = 0;
        }
    }
};

