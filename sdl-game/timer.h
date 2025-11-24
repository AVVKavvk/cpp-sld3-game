#pragma once

class Timer {
    float time, length;
    bool timeout;

   public:
    Timer(float length) : time(0), length(length), timeout(false) {}

    void step(float deltaTime) {
        time += deltaTime;

        if (time >= length) {
            time -= length;
            timeout = true;
        }
    }

    bool isTimeout() const { return timeout; }
    bool getTime() const { return time; }
    float getLength() const { return length; }
    void reset() { time = 0; }
};