#include "../Header/FrameLimiter.h"
#include <GLFW/glfw3.h>
#include <thread>
#include <chrono>

FrameLimiter::FrameLimiter(double fps)
    : targetDelta(1.0 / fps), lastFrame(glfwGetTime()) {
}

void FrameLimiter::wait() {
    while (true) {
        double now = glfwGetTime();
        double delta = now - lastFrame;
        if (delta >= targetDelta) {
            lastFrame = now;
            break;
        }
        std::this_thread::sleep_for(std::chrono::duration<double>(targetDelta - delta));
    }
}
