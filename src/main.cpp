#include "de_declar.h"
#include <opencv2/opencv.hpp>
#include <iostream>

int main() {
    cv::VideoCapture cap("../video/R2.avi");
    HSVParams params;
    cv::Mat frame, result;
    while (true) {
        if (!cap.read(frame) || frame.empty()) {
            cap.set(cv::CAP_PROP_POS_FRAMES, 0);
            continue;
        }
         auto contours = ImageProcessor::process(frame, params);
        result = frame.clone();
        ContourAnalyzer::analyzeAndDraw(result, contours, params);
        cv::imshow("Result", result);
        cv::waitKey(33);
    }
    cap.release();
    cv::destroyAllWindows();
    return 0;
}
