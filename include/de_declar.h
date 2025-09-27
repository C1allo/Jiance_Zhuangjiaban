#pragma once

#include <opencv2/opencv.hpp>
#include <vector>

// 参数类
class HSVParams {
public:
    int hmin = 0, smin = 184, vmin = 165;
    int hmax = 179, smax = 255, vmax = 255;
    int areaThresh = 280;
    int distMin = 50, distMax = 129;
};

// 图像预处理类
class ImageProcessor {
public:
    static std::vector<std::vector<cv::Point>> process(const cv::Mat& img, const HSVParams& params);
private:
    static cv::Mat preprocessMask(const cv::Mat& mask);
};

// 轮廓分析与绘制类
class ContourAnalyzer {
public:
    static void analyzeAndDraw(cv::Mat& result, 
                              const std::vector<std::vector<cv::Point>>& contours, 
                              const HSVParams& params);
private:
    static double calcCenterDist(const std::vector<cv::Point>& c1, const std::vector<cv::Point>& c2);
    static bool isDistValid(const std::vector<cv::Point>& c1, const std::vector<cv::Point>& c2, const HSVParams& p);
    static std::pair<cv::Point, cv::Point> getTopBottomMids(const std::vector<cv::Point>& contour);
    static std::vector<cv::Point> getRedBoxCorners(const std::vector<cv::Point>& c1, const std::vector<cv::Point>& c2);
};

