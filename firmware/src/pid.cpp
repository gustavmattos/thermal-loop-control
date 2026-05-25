#include "pid.h"
#include <algorithm>

PID::PID(float kp, float ki, float kd, float out_min, float out_max)
    : _kp(kp), _ki(ki), _kd(kd), _out_min(out_min), _out_max(out_max),
      _setpoint(0), _integral(0), _prev_error(0) {}

void PID::setSetpoint(float sp) { _setpoint = sp; }

void PID::setTunings(float kp, float ki, float kd) {
    _kp = kp; _ki = ki; _kd = kd;
}

float PID::compute(float measurement, float dt) {
    if (dt <= 0.0f) return _out_min;

    float error = _setpoint - measurement;
    _integral += error * dt;
    float derivative = (error - _prev_error) / dt;

    float output = _kp * error + _ki * _integral + _kd * derivative;
    output = std::max(_out_min, std::min(_out_max, output));

    _prev_error = error;
    return output;
}

void PID::reset() {
    _integral = 0;
    _prev_error = 0;
}
