#include "de_declar.h"
#include <opencv2/opencv.hpp>
#include <algorithm>

// ImageProcessor预处理类实现
cv::Mat ImageProcessor::preprocessMask(const cv::Mat& mask) {
    cv::Mat filtered;
    cv::GaussianBlur(mask, filtered, cv::Size(5, 5), 0);
    cv::Mat kernel = cv::getStructuringElement(cv::MORPH_RECT, cv::Size(3, 3));
    cv::erode(filtered, filtered, kernel);
    cv::dilate(filtered, filtered, kernel);
    return filtered;
}

std::vector<std::vector<cv::Point>> ImageProcessor::process(const cv::Mat& img, const HSVParams& params) {
    cv::Mat hsv, mask;
    cv::cvtColor(img, hsv, cv::COLOR_BGR2HSV);
    cv::inRange(hsv, cv::Scalar(params.hmin, params.smin, params.vmin), 
                cv::Scalar(params.hmax, params.smax, params.vmax), mask);
    
    cv::Mat processedMask = preprocessMask(mask);
    
    std::vector<std::vector<cv::Point>> contours;
    cv::findContours(processedMask, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
    
    std::vector<std::vector<cv::Point>> validContours;
    for (const auto& c : contours) {
        if (cv::contourArea(c) > params.areaThresh)
            validContours.push_back(c);
    }
    return validContours;
}

// ContourAnalyzer类实现
double ContourAnalyzer::calcCenterDist(const std::vector<cv::Point>& c1, const std::vector<cv::Point>& c2) {
    cv::Moments m1 = cv::moments(c1), m2 = cv::moments(c2);
    cv::Point2f c1Center(m1.m10/m1.m00, m1.m01/m1.m00);
    cv::Point2f c2Center(m2.m10/m2.m00, m2.m01/m2.m00);
    return cv::norm(c1Center - c2Center);
}

bool ContourAnalyzer::isDistValid(const std::vector<cv::Point>& c1, const std::vector<cv::Point>& c2, const HSVParams& p) {
    double dist = calcCenterDist(c1, c2);
    return dist >= p.distMin && dist <= p.distMax;
}

std::pair<cv::Point, cv::Point> ContourAnalyzer::getTopBottomMids(const std::vector<cv::Point>& contour) {
    cv::Rect rect = cv::boundingRect(contour);
    return {
        cv::Point(rect.x + rect.width/2, rect.y),
        cv::Point(rect.x + rect.width/2, rect.y + rect.height)
    };
}

std::vector<cv::Point> ContourAnalyzer::getRedBoxCorners(const std::vector<cv::Point>& c1, const std::vector<cv::Point>& c2) {
    auto [t1, b1] = getTopBottomMids(c1);
    auto [t2, b2] = getTopBottomMids(c2);
    
    std::vector<cv::Point> mids = {t1, b1, t2, b2};
    std::sort(mids.begin(), mids.end(), [](const cv::Point& a, const cv::Point& b) {
        return a.x != b.x ? a.x < b.x : a.y < b.y;
    });
    
    return {
        mids[0].y < mids[1].y ? mids[0] : mids[1],
        mids[2].y < mids[3].y ? mids[2] : mids[3],
        mids[2].y > mids[3].y ? mids[2] : mids[3],
        mids[0].y > mids[1].y ? mids[0] : mids[1]
    };
}

void ContourAnalyzer::analyzeAndDraw(cv::Mat& result, 
                                    const std::vector<std::vector<cv::Point>>& contours, 
                                    const HSVParams& params) {
    std::vector<bool> matched(contours.size(), false);
    
    for (size_t i = 0; i < contours.size(); ++i) {
        if (matched[i]) continue;
        for (size_t j = i+1; j < contours.size(); ++j) {
            if (matched[j]) continue;
            if (isDistValid(contours[i], contours[j], params)) {
                matched[i] = matched[j] = true;
                auto corners = getRedBoxCorners(contours[i], contours[j]);
                
                for (int k = 0; k < 4; ++k) {
                    cv::line(result, corners[k], corners[(k+1)%4], cv::Scalar(0,0,255), 2);
                    cv::putText(result, std::to_string(k+1), 
                               corners[k] + cv::Point(5, -5),
                               cv::FONT_HERSHEY_SIMPLEX, 0.6, cv::Scalar(0,10,250), 1);
                }
            }
        }
    }
}
