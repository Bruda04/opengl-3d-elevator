#pragma once

class FrameLimiter {
    double targetDelta;
    double lastFrame;
public:
    FrameLimiter(double fps);
    void wait();
};