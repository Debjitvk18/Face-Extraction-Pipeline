#pragma once

#include <filesystem>
#include <string>
#include <vector>

#include <opencv2/core.hpp>
#include <opencv2/objdetect.hpp>

struct AppConfig
{
    std::filesystem::path framesDir;
    std::filesystem::path outputDir;
    std::filesystem::path cascadePath;
    double scaleFactor{1.1};
    int minNeighbors{5};
    cv::Size minFaceSize{30, 30};
};

class FaceExtractor
{
public:
    explicit FaceExtractor(AppConfig config);

    // Runs the full workflow: discover frames, detect faces, and save crops.
    void run();

private:
    AppConfig config_;

    std::vector<std::filesystem::path> collectSortedFrameFiles() const;
    cv::CascadeClassifier loadCascade() const;
    std::vector<cv::Rect> detectFacesInImage(const cv::Mat &image, cv::CascadeClassifier &cascade) const;

    void processSingleFrame(
        const std::filesystem::path &framePath,
        std::size_t frameIndex,
        cv::CascadeClassifier &cascade) const;

    static bool isJpegFile(const std::filesystem::path &path);
    static int extractTrailingFrameNumber(const std::filesystem::path &path);
};
