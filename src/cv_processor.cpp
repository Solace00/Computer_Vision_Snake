#include "cv_processor.h"
#include <iostream>

bool CVProcessor::init(int cameraIndex) {
    cap.open(cameraIndex);
    if (!cap.isOpened()) {
        std::cerr << "[CV] Cannot open camera " << cameraIndex << "\n";
        return false;
    }
    cap.set(cv::CAP_PROP_FRAME_WIDTH, 640);
    cap.set(cv::CAP_PROP_FRAME_HEIGHT, 480);
    cap.set(cv::CAP_PROP_FPS, 30);
    std::cout << "[CV] Camera " << cameraIndex << " opened.\n";
    return true;
}

bool CVProcessor::isOpen() const { return cap.isOpened(); }

void CVProcessor::release() {
    if (cap.isOpened()) cap.release();
}

Command CVProcessor::update() {
    cv::Mat frame;
    cap >> frame;
    if (frame.empty()) return Command::NONE;

    cv::flip(frame, frame, 1);

    cv::Mat gray, blurred, diff, thresh;
    cv::cvtColor(frame, gray, cv::COLOR_BGR2GRAY);
    cv::GaussianBlur(gray, blurred, cv::Size(21, 21), 0);

    if (prevGray.empty()) {
        prevGray = blurred.clone();
        debugFrame = frame.clone();
        return Command::NONE;
    }

    cv::absdiff(prevGray, blurred, diff);
    cv::threshold(diff, thresh,
        Config::MOTION_THRESH, 255, cv::THRESH_BINARY);

    cv::Mat kernel = cv::getStructuringElement(
        cv::MORPH_ELLIPSE, cv::Size(5, 5));
    cv::dilate(thresh, thresh, kernel, cv::Point(-1, -1), 2);
    cv::erode(thresh, thresh, kernel);

    Command cmd = classifyMotion(thresh, frame);

    debugFrame = frame.clone();

    // Draw grid overlay
    int w = frame.cols, h = frame.rows;
    cv::line(debugFrame, { w / 3,0 }, { w / 3,h }, { 0,255,0 }, 1);
    cv::line(debugFrame, { 2 * w / 3,0 }, { 2 * w / 3,h }, { 0,255,0 }, 1);
    cv::line(debugFrame, { 0,h / 3 }, { w,h / 3 }, { 0,255,0 }, 1);
    cv::line(debugFrame, { 0,2 * h / 3 }, { w,2 * h / 3 }, { 0,255,0 }, 1);

    std::string cmdStr;
    switch (cmd) {
    case Command::LEFT:  cmdStr = "LEFT";  break;
    case Command::RIGHT: cmdStr = "RIGHT"; break;
    case Command::UP:    cmdStr = "UP";    break;
    case Command::DOWN:  cmdStr = "DOWN";  break;
    default:             cmdStr = "NONE";  break;
    }
    cv::putText(debugFrame, cmdStr, { 10,35 },
        cv::FONT_HERSHEY_SIMPLEX, 1.2,
        { 0,0,255 }, 2);

    prevGray = blurred.clone();
    return cmd;
}

Command CVProcessor::classifyMotion(const cv::Mat& thresh,
    const cv::Mat& frame) {
    std::vector<std::vector<cv::Point>> contours;
    cv::findContours(thresh, contours,
        cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);

    int w = frame.cols, h = frame.rows;
    int left = 0, right = 0, up = 0, down = 0;

    for (const auto& c : contours) {
        if (cv::contourArea(c) < Config::AREA_MIN) continue;
        cv::Moments mom = cv::moments(c);
        if (mom.m00 == 0) continue;
        int cx = (int)(mom.m10 / mom.m00);
        int cy = (int)(mom.m01 / mom.m00);
        if (cx < w / 3)       left++;
        else if (cx > 2 * w / 3) right++;
        if (cy < h / 3)       up++;
        else if (cy > 2 * h / 3) down++;
    }

    int T = Config::CMD_THRESHOLD;
    int h_max = std::max(left, right);
    int v_max = std::max(up, down);

    if (h_max >= T || v_max >= T) {
        if (h_max >= v_max)
            return (left > right) ? Command::LEFT : Command::RIGHT;
        else
            return (up > down) ? Command::UP : Command::DOWN;
    }
    return Command::NONE;
}