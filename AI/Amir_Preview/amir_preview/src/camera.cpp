// The only C++ file. Use the luckfox-pico build of opencv-mobile.
#include "config.h"
#include "camera.h"
#include <opencv2/core/core.hpp>
#include <opencv2/highgui/highgui.hpp>
#include <opencv2/imgproc/imgproc.hpp>
#include <cstdio>
#include <exception>

static cv::VideoCapture cap;
static cv::Mat image;
static bool borrowed;

extern "C" int camera_open(void)
{
    try {
        // This backend takes the requested size BEFORE open().
        cap.set(cv::CAP_PROP_FRAME_WIDTH, CAMERA_WIDTH);
        cap.set(cv::CAP_PROP_FRAME_HEIGHT, CAMERA_HEIGHT);
        cap.open(0);
        if (cap.isOpened()) return 0;
    } catch (const std::exception &e) {
        std::fprintf(stderr, "camera open: %s\n", e.what());
    } catch (...) { std::fprintf(stderr, "camera open failed\n"); }
    std::fprintf(stderr, "Check CSI, rkisp_mainpath, rkipc and the Luckfox OpenCV package.\n");
    return -1;
}

extern "C" int camera_read(struct frame *out)
{
    if (!out || borrowed) return -1;
    try {
        cap >> image;
        if (image.empty()) return 0;
        if (image.type() != CV_8UC3) {
            std::fprintf(stderr, "Expected 8-bit BGR output\n");
            image.release();
            return -1;
        }
        out->width = image.cols;
        out->height = image.rows;
        out->stride = image.step[0];
        out->bgr = image.data;
        out->bytes = static_cast<size_t>(image.dataend - image.data);
        borrowed = true;
        return 1;
    } catch (const std::exception &e) {
        std::fprintf(stderr, "camera read: %s\n", e.what());
    } catch (...) { std::fprintf(stderr, "camera read failed\n"); }
    image.release();
    return -1;
}

extern "C" void camera_release(void)
{
    image.release();
    borrowed = false;
}

extern "C" void camera_close(void)
{
    if (borrowed) camera_release();
    try { cap.release(); }
    catch (...) { std::fprintf(stderr, "camera close failed\n"); }
}
