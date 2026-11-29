#include <opencv2/opencv.hpp>
#include <time.h>
#include <cstdio>

static double gen_time() {
    timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec * 1e-9;
}

static double cpu_time() {
    timespec ts;
    clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &ts);
    return ts.tv_sec + ts.tv_nsec * 1e-9;
}

int main() {
    cv::VideoCapture cap(0);
    if (!cap.isOpened())
        return 0;

    cv::Mat frame;
    const char* win = "test";

    int frames = 0;
    double gen_start = gen_time();
    double cpu_capture = 0.0;
    double cpu_process = 0.0;
    double cpu_show = 0.0;
    double cpu_wait = 0.0;

    while (true) {
        double c0 = cpu_time();
        cap >> frame;
        double c1 = cpu_time();
        if (frame.empty())
            break;

        double c2 = cpu_time();
        cv::GaussianBlur(frame, frame, cv::Size(5, 5), 0);
        cv::cvtColor(frame, frame, cv::COLOR_BGR2GRAY);
        double c3 = cpu_time();

        double c4 = cpu_time();
        cv::imshow(win, frame);
        double c5 = cpu_time();

        double c6 = cpu_time();
        int c = cv::waitKey(1);
        double c7 = cpu_time();

        cpu_capture += c1 - c0;
        cpu_process += c3 - c2;
        cpu_show += c5 - c4;
        cpu_wait += c7 - c6;
        frames++;

        if (frames % 200 == 0) {
            double wall_total = gen_time() - gen_start;
            double cpu_total  = cpu_capture + cpu_process + cpu_show + cpu_wait;

            std::printf("frames=%d  FPS=%.2f\n", frames, frames / wall_total);
            std::printf("  Capture: %6.1f %% of CPU  (%.3f ms/frame)\n", 100.0 * cpu_capture / cpu_total, 1000.0 * cpu_capture / frames);
            std::printf("  Process: %6.1f %% of CPU  (%.3f ms/frame)\n", 100.0 * cpu_process / cpu_total, 1000.0 * cpu_process / frames);
            std::printf("  Show: %6.1f %% of CPU  (%.3f ms/frame)\n", 100.0 * cpu_show / cpu_total, 1000.0 * cpu_show / frames);
            std::printf("  Wait: %6.1f %% of CPU  (%.3f ms/frame)\n", 100.0 * cpu_wait / cpu_total, 1000.0 * cpu_wait / frames);
        }

        if (c == 27)
            break;
    }

    cap.release();
    cv::destroyAllWindows();
    return 0;
}
