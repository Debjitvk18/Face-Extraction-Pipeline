#include "face_extractor.hpp"

#include <algorithm>
#include <cctype>
#include <iostream>
#include <limits>
#include <regex>
#include <stdexcept>

#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>
#include <opencv2/objdetect.hpp>

FaceExtractor::FaceExtractor(AppConfig config)
    : config_(std::move(config)) {}

void FaceExtractor::run()
{
    if (!std::filesystem::exists(config_.framesDir))
    {
        throw std::runtime_error("Frames directory does not exist: " + config_.framesDir.string());
    }
    if (!std::filesystem::is_directory(config_.framesDir))
    {
        throw std::runtime_error("Frames path is not a directory: " + config_.framesDir.string());
    }

    std::filesystem::create_directories(config_.outputDir);

    auto cascade = loadCascade();
    const auto frames = collectSortedFrameFiles();

    if (frames.empty())
    {
        throw std::runtime_error("No JPEG frames found in directory: " + config_.framesDir.string());
    }

    std::cout << "Found " << frames.size() << " frame(s) in " << config_.framesDir << "\n";

    for (std::size_t i = 0; i < frames.size(); ++i)
    {
        processSingleFrame(frames[i], i + 1, cascade);
    }
}

std::vector<std::filesystem::path> FaceExtractor::collectSortedFrameFiles() const
{
    std::vector<std::filesystem::path> frameFiles;

    for (const auto &entry : std::filesystem::directory_iterator(config_.framesDir))
    {
        if (!entry.is_regular_file())
        {
            continue;
        }

        const auto &path = entry.path();
        if (isJpegFile(path))
        {
            frameFiles.push_back(path);
        }
    }

    std::sort(frameFiles.begin(), frameFiles.end(), [](const auto &lhs, const auto &rhs)
              {
        const int lhsNum = extractTrailingFrameNumber(lhs);
        const int rhsNum = extractTrailingFrameNumber(rhs);

        if (lhsNum != rhsNum) {
            // Numeric ordering keeps frame_2 before frame_10.
            return lhsNum < rhsNum;
        }

        return lhs.filename().string() < rhs.filename().string(); });

    return frameFiles;
}

cv::CascadeClassifier FaceExtractor::loadCascade() const
{
    cv::CascadeClassifier cascade;
    if (!cascade.load(config_.cascadePath.string()))
    {
        throw std::runtime_error("Failed to load Haar cascade XML: " + config_.cascadePath.string());
    }
    return cascade;
}

std::vector<cv::Rect> FaceExtractor::detectFacesInImage(
    const cv::Mat &image,
    cv::CascadeClassifier &cascade) const
{
    cv::Mat gray;
    cv::cvtColor(image, gray, cv::COLOR_BGR2GRAY);
    cv::equalizeHist(gray, gray);

    std::vector<cv::Rect> faces;
    cascade.detectMultiScale(
        gray,
        faces,
        config_.scaleFactor,
        config_.minNeighbors,
        0,
        config_.minFaceSize);

    return faces;
}

void FaceExtractor::processSingleFrame(
    const std::filesystem::path &framePath,
    std::size_t frameIndex,
    cv::CascadeClassifier &cascade) const
{
    const cv::Mat image = cv::imread(framePath.string(), cv::IMREAD_COLOR);
    if (image.empty())
    {
        throw std::runtime_error("Failed to read image: " + framePath.string());
    }

    const auto faces = detectFacesInImage(image, cascade);
    const auto frameOutputDir = config_.outputDir / ("frame_" + std::to_string(frameIndex));
    std::filesystem::create_directories(frameOutputDir);

    for (std::size_t i = 0; i < faces.size(); ++i)
    {
        cv::Rect bounded = faces[i] & cv::Rect(0, 0, image.cols, image.rows);
        const cv::Mat faceCrop = image(bounded).clone();

        const auto outPath = frameOutputDir / ("face_" + std::to_string(i + 1) + ".jpg");
        if (!cv::imwrite(outPath.string(), faceCrop))
        {
            throw std::runtime_error("Failed to write cropped face image: " + outPath.string());
        }
    }

    std::cout
        << "Processed " << framePath.filename().string()
        << " | faces detected: " << faces.size()
        << " | output: " << frameOutputDir.string()
        << "\n";
}

bool FaceExtractor::isJpegFile(const std::filesystem::path &path)
{
    if (!path.has_extension())
    {
        return false;
    }

    std::string ext = path.extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c)
                   { return static_cast<char>(std::tolower(c)); });

    return ext == ".jpg" || ext == ".jpeg";
}

int FaceExtractor::extractTrailingFrameNumber(const std::filesystem::path &path)
{
    static const std::regex trailingNumberPattern(R"((\d+)(?!.*\d))");
    const std::string fileName = path.filename().string();

    std::smatch match;
    if (std::regex_search(fileName, match, trailingNumberPattern) && !match.empty())
    {
        return std::stoi(match.str(1));
    }

    // Files without a number are pushed toward the end by using a max value.
    return std::numeric_limits<int>::max();
}
