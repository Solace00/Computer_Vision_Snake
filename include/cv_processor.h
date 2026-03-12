#pragma once
#include "common.h"
#include <opencv2/opencv.hpp>

class CVProcessor {
public:
    bool init(int cameraIndex = 0);
    Command update();
    cv::Mat getDebugFrame() const { return debugFrame; }
    bool isOpen() const;
    void release();
    ~CVProcessor() { release(); }

private:
    cv::VideoCapture cap;
    cv::Mat prevGray;
    cv::Mat debugFrame;
    Command classifyMotion(const cv::Mat& thresh, const cv::Mat& frame);
};