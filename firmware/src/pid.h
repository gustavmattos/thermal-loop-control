#pragma once

class PID {
public:
    PID(float kp, float ki, float kd, float out_min, float out_max);

    void setSetpoint(float sp);
    void setTunings(float kp, float ki, float kd);
    float compute(float measurement, float dt);
    void reset();

private:
    float _kp, _ki, _kd;
    float _setpoint;
    float _integral;
    float _prev_error;
    float _out_min, _out_max;
};
