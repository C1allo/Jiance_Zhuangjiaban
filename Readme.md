# 装甲板识别
*识别Robomaster的装甲板的简易小程序*

## 构建
- 采用Vscode Cmake构建编译
 
- 主要文件为de_declar.h和de_dfine.cpp两个文件

- 调试时请直接用main的可执行文件


## 算法分析
    基本识别步骤

    填写参数—>图像预处理—>找到灯条轮廓—>条件筛选—>装甲板的筛选

1. 参数选择:选择HSV上下限，以及后期过滤的面积area，装甲板灯条的距离条件dist
   ```cpp
    class HSVParams {
    public:
    int hmin = 0, smin = 184, vmin = 165;
    int hmax = 179, smax = 255, vmax = 255;
    int areaThresh = 280;
    int distMin = 50, distMax = 129;
    };

    ```
2. 预处理：  
   
预处理采用的方法是先将图片转化为HSV，用上一步的参数提取掩码图像，在对掩码图像进行高斯模糊平滑图像，再利用腐蚀去除小噪点，再膨胀恢复稳定提取的灯条图像大小  
```CPP

cv::Mat ImageProcessor::preprocessMask(const cv::Mat& mask) {
    cv::Mat filtered;  
    cv::GaussianBlur(mask, filtered, cv::Size(5, 5), 0);
    // 操作核
    cv::Mat kernel = cv::getStructuringElement(cv::MORPH_RECT, cv::Size(3, 3));
    cv::erode(filtered, filtered, kernel);
    cv::dilate(filtered, filtered, kernel);
    return filtered; 
}

```

3. 找轮廓


```cpp
std::vector<std::vector<cv::Point>> ImageProcessor::process(const cv::Mat& img, const HSVParams& params) {
    cv::Mat hsv, mask;  // hsv：HSV色彩空间图像；mask：阈值分割后的掩码
    
    // 将BGR图像转换为HSV图像（OpenCV默认读取格式为BGR）
    cv::cvtColor(img, hsv, cv::COLOR_BGR2HSV);
    
    // 根据HSV阈值范围生成掩码：
    // 落在[hmin,smin,vmin]到[hmax,smax,vmax]
    cv::inRange(hsv, cv::Scalar(params.hmin, params.smin, params.vmin), 
    cv::Scalar(params.hmax, params.smax, params.vmax), mask);
    
    // 预处理函数在2中定义
    cv::Mat processedMask = preprocessMask(mask);
    // 存储检测到的所有轮廓（每个轮廓是一组点的集合）
    std::vector<std::vector<cv::Point>> contours;
    // 提取轮廓：
    cv::findContours(processedMask, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);//选取顶点
    
    // 存储筛选后的有效轮廓
    std::vector<std::vector<cv::Point>> validContours;
    
    //筛选出面积大于阈值的轮廓
    for (const auto& c : contours) {
        // 计算轮廓面积，与参数中的面积阈值比较
        if (cv::contourArea(c) > params.areaThresh)
            validContours.push_back(c);  // 保留有效轮廓
    }
    return validContours;  // 返回筛选后的有效轮廓列表
}


```
4. 条件判断加绘制轮廓  :  
   在各种方法的尝试中，发现使用：长宽比，x差比率，y差比率，效果都不是很理想。最后发现只用一个距离条件的效果很不错。
      
    即：两个灯条几何中心距离，这个距离在配对的两个灯条间是远小于不配对间的。而且有一个十分明显的阈值，所以我只选择了这一个识别条件。

```cpp

double ContourAnalyzer::calcCenterDist(const std::vector<cv::Point>& c1, const std::vector<cv::Point>& c2) {
    // 计算两个轮廓的矩
    cv::Moments m1 = cv::moments(c1), m2 = cv::moments(c2);
    // 计算轮廓1的中心点：x = 一阶x矩/零阶矩，y = 一阶y矩/零阶矩
    cv::Point2f c1Center(m1.m10/m1.m00, m1.m01/m1.m00);
    // 计算轮廓2的中心点
    cv::Point2f c2Center(m2.m10/m2.m00, m2.m01/m2.m00);
    // 两个中心点的欧氏距离
    return cv::norm(c1Center - c2Center);
}
//判断中心距离是否达标
bool ContourAnalyzer::isDistValid(const std::vector<cv::Point>& c1, const std::vector<cv::Point>& c2, const HSVParams& p) {
    double dist = calcCenterDist(c1, c2);值）
    return dist >= p.distMin && dist <= p.distMax;
}


std::pair<cv::Point, cv::Point> ContourAnalyzer::getTopBottomMids(const std::vector<cv::Point>& contour) {
    // 计算轮廓的最小外接矩形（能完全包围轮廓的最小矩形，边与坐标轴平行）
    cv::Rect rect = cv::boundingRect(contour);
    // 计算上边中点和下边中点：
    return {
        cv::Point(rect.x + rect.width/2, rect.y),
        cv::Point(rect.x + rect.width/2, rect.y + rect.height)
    };
}


std::vector<cv::Point> ContourAnalyzer::getRedBoxCorners(const std::vector<cv::Point>& c1, const std::vector<cv::Point>& c2) {
    // 获取两个轮廓的上下边中点
    auto [t1, b1] = getTopBottomMids(c1);  // c1的上边中点t1、下边中点b1
    auto [t2, b2] = getTopBottomMids(c2);  // c2的上边中点t2、下边中点b2
    
    // 收集所有4个中点，方便绘制和标记数字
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
    // 标记数组：记录每个轮廓是否已匹配
    std::vector<bool> matched(contours.size(), false);
    
    // 外层循环：遍历第一个轮廓（索引i）
    for (size_t i = 0; i < contours.size(); ++i) {
        if (matched[i]) continue;  // 若已匹配，跳过当前轮廓
        
        // 内层循环：遍历i之后的轮廓（索引j>i），避免重复遍历（如i=0,j=1 和 i=1,j=0）
        for (size_t j = i+1; j < contours.size(); ++j) {
            if (matched[j]) continue;  // 若已匹配，跳过当前轮廓
            
            // 判断两个轮廓的距离是否有效，有效则进行匹配
            if (isDistValid(contours[i], contours[j], params)) {
                matched[i] = matched[j] = true;  // 标记两个轮廓为已匹配
                // 生成当前轮廓对的红色边框顶点
                auto corners = getRedBoxCorners(contours[i], contours[j]);
                
                // 循环绘制边框和顶点编号（k从0到3，对应4个顶点）
                for (int k = 0; k < 4; ++k) {
                    // 绘制边框线段：连接当前顶点k和下一个顶点（(k+1)%4实现循环，如k=3时连接3→0）
                    cv::line(result, corners[k], corners[(k+1)%4], cv::Scalar(0,0,255), 2);
                    // 绘制顶点编号
                    cv::putText(result, std::to_string(k+1), 
                               corners[k] + cv::Point(5, -5), ）
                               cv::FONT_HERSHEY_SIMPLEX, 0.6, 
                               cv::Scalar(0,10,250), 1);       
                }
            }
        }
    }
}

```
## 缺陷
1. 缺乏运动的目标跟踪机制无法利用之前已经获得的装甲板的位置跟踪下一帧中的装甲板位置来优化算法的时间。  
2. 无法计算装甲板的距离，应该根据离装甲板的距离选择不同的处理方法
3. 只是最简单的识别
4. 识别框有微小抖动

