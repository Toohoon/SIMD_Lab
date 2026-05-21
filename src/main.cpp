#include <iostream>
#include <fstream>
#include <vector>
#include <cstdint>
#include <string>
#include <filesystem>
#include <iomanip>
#include <sstream>
#include <chrono>

#include "../include/ARGB8888Utils.h"
#include "../include/ARGB8888ToYUV420.h"
#include "../include/YUV420ToARGB8888.h"
#include "../include/alphamix.h"

#ifndef MODE_NAME
#define MODE_NAME "baseline"
#endif

using namespace std;
namespace fs = std::filesystem;
using Clock = chrono::high_resolution_clock;

long long ElapsedMs(Clock::time_point startTime, Clock::time_point endTime) {
    return chrono::duration_cast<chrono::milliseconds>(endTime - startTime).count();
}

bool ReadBinaryFile(const string& filePath, vector<uint8_t>& buffer, int expectedSize) {
    ifstream input(filePath, ios::binary);

    if (!input) {
        cerr << "Failed to open input file: " << filePath << endl;
        return false;
    }

    buffer.resize(expectedSize);

    input.read(reinterpret_cast<char*>(buffer.data()), expectedSize);

    if (input.gcount() != expectedSize) {
        cerr << "File size is not enough: " << filePath << endl;
        cerr << "Expected: " << expectedSize << " bytes, got: " << input.gcount() << " bytes" << endl;
        return false;
    }

    return true;
}

bool WriteBinaryFile(const string& filePath, const vector<uint8_t>& buffer) {
    ofstream output(filePath, ios::binary);

    if (!output) {
        cerr << "Failed to open output file: " << filePath << endl;
        return false;
    }

    output.write(reinterpret_cast<const char*>(buffer.data()), buffer.size());

    return true;
}

string BuildPart2FrameOutputFileName(const string& outputDir, const string& demoName, int frame, int alpha) {
    ostringstream fileName;
    fileName << outputDir
             << "/" << demoName << "_part2_yuv420_frame_"
             << setw(3) << setfill('0') << frame
             << "_alpha_"
             << setw(3) << setfill('0') << alpha
             << ".yuv";
    return fileName.str();
}

string BuildPart3FrameOutputFileName(const string& outputDir, int frame, int alpha) {
    ostringstream fileName;
    fileName << outputDir
             << "/part3_yuv420_frame_"
             << setw(3) << setfill('0') << frame
             << "_alpha_"
             << setw(3) << setfill('0') << alpha
             << ".yuv";
    return fileName.str();
}

int RunPart2(const string& demoName) {
    int width = 1920;
    int height = 1080;
    int frameCount = 85;

    int yuvSize = width * height * 3 / 2;
    int argbSize = width * height * 4;

    string inputDir = "demo";
    string outputDir = "output";

    fs::create_directories(outputDir);

    string inputFile = inputDir + "/" + demoName + ".yuv";

    vector<uint8_t> yuvData;
    vector<uint8_t> argbData(argbSize);
    vector<uint8_t> mixedArgbData(argbSize);
    vector<uint8_t> mixedYuvData(yuvSize);

    long long inputReadMs = 0;
    long long yuvToArgbMs = 0;
    long long alphaMixMs = 0;
    long long argbToYuvMs = 0;
    long long outputWriteMs = 0;

    auto timerStart = Clock::now();
    if (!ReadBinaryFile(inputFile, yuvData, yuvSize)) {
        return 1;
    }
    inputReadMs += ElapsedMs(timerStart, Clock::now()); // 读取输入文件的时间

    timerStart = Clock::now();
    YUV420ToARGB8888(
        yuvData.data(),
        argbData.data(),
        width,
        height
    );
    yuvToArgbMs += ElapsedMs(timerStart, Clock::now()); // YUV420 转 ARGB8888 的时间

    for (int frame = 0; frame < frameCount; frame++) {
        int alpha = 1 + frame * 3;
        string outputFile = BuildPart2FrameOutputFileName(outputDir, demoName, frame, alpha);

        timerStart = Clock::now();
        AlphaMixARGB8888(
            argbData.data(),
            mixedArgbData.data(),
            width,
            height,
            alpha
        );
        alphaMixMs += ElapsedMs(timerStart, Clock::now()); // Alpha 混合的时间

        timerStart = Clock::now();
        ARGB8888ToYUV420(
            mixedArgbData.data(),
            mixedYuvData.data(),
            width,
            height
        );
        argbToYuvMs += ElapsedMs(timerStart, Clock::now()); // ARGB8888 转 YUV420 的时间

        timerStart = Clock::now();
        if (!WriteBinaryFile(outputFile, mixedYuvData)) {
            return 1;
        }
        outputWriteMs += ElapsedMs(timerStart, Clock::now());

        // if (frame == 0 || frame == frameCount - 1) {
        //     cout << "Frame " << frame << ", alpha = " << alpha << endl;
        //     PrintARGB8888Summary(
        //         mixedArgbData.data(),
        //         width,
        //         height,
        //         10
        //     );
        // }
    }

    cout << "Convert success!" << endl;
    cout << "Mode: " << MODE_NAME << endl;
    cout << "Part: part2" << endl;
    cout << "Frames: " << frameCount << endl;
    cout << "Alpha range: 1, 4, 7, ..., " << 1 + (frameCount - 1) * 3 << endl;
    cout << "Input file: " << inputFile << endl;
    cout << "Output directory: " << outputDir << endl;
    cout << "Input read time: " << inputReadMs << " ms" << endl;
    cout << "YUV420 to ARGB8888 time: " << yuvToArgbMs << " ms" << endl;
    cout << "Alpha mix time: " << alphaMixMs << " ms" << endl;
    cout << "ARGB8888 to YUV420 time: " << argbToYuvMs << " ms" << endl;
    cout << "Output write time: " << outputWriteMs << " ms" << endl;
    cout << "Compute time without I/O: " << yuvToArgbMs + alphaMixMs + argbToYuvMs << " ms" << endl;

    return 0;
}

int RunPart3() {
    int width = 1920;
    int height = 1080;
    int frameCount = 85;

    int yuvSize = width * height * 3 / 2;
    int argbSize = width * height * 4;

    string inputDir = "demo";
    string outputDir = "output";
    string firstInputFile = inputDir + "/dem1.yuv";
    string secondInputFile = inputDir + "/dem2.yuv";

    fs::create_directories(outputDir);

    vector<uint8_t> firstYuvData;
    vector<uint8_t> secondYuvData;
    vector<uint8_t> firstArgbData(argbSize);
    vector<uint8_t> secondArgbData(argbSize);
    vector<uint8_t> blendedArgbData(argbSize);
    vector<uint8_t> blendedYuvData(yuvSize);

    long long inputReadMs = 0;
    long long yuvToArgbMs = 0;
    long long alphaBlendMs = 0;
    long long argbToYuvMs = 0;
    long long outputWriteMs = 0;

    auto timerStart = Clock::now();
    if (!ReadBinaryFile(firstInputFile, firstYuvData, yuvSize)) {
        return 1;
    }
    inputReadMs += ElapsedMs(timerStart, Clock::now());// 读取输入文件的时间

    timerStart = Clock::now();
    if (!ReadBinaryFile(secondInputFile, secondYuvData, yuvSize)) {
        return 1;
    }
    inputReadMs += ElapsedMs(timerStart, Clock::now());// 读取输入文件的时间

    timerStart = Clock::now();
    YUV420ToARGB8888(
        firstYuvData.data(),
        firstArgbData.data(),
        width,
        height
    );
    yuvToArgbMs += ElapsedMs(timerStart, Clock::now());// YUV420 转 ARGB8888 的时间

    timerStart = Clock::now();
    YUV420ToARGB8888(
        secondYuvData.data(),
        secondArgbData.data(),
        width,
        height
    );
    yuvToArgbMs += ElapsedMs(timerStart, Clock::now());// YUV420 转 ARGB8888 的时间

    for (int frame = 0; frame < frameCount; frame++) {
        int alpha = 1 + frame * 3;
        string outputFile = BuildPart3FrameOutputFileName(outputDir, frame, alpha);

        timerStart = Clock::now();
        AlphaBlendTwoARGB8888(
            firstArgbData.data(),
            secondArgbData.data(),
            blendedArgbData.data(),
            width,
            height,
            alpha
        );
        alphaBlendMs += ElapsedMs(timerStart, Clock::now());// Alpha 混合的时间

        timerStart = Clock::now();
        ARGB8888ToYUV420(
            blendedArgbData.data(),
            blendedYuvData.data(),
            width,
            height
        );
        argbToYuvMs += ElapsedMs(timerStart, Clock::now());// ARGB8888 转 YUV420 的时间

        timerStart = Clock::now();
        if (!WriteBinaryFile(outputFile, blendedYuvData)) {
            return 1;
        }
        outputWriteMs += ElapsedMs(timerStart, Clock::now());
    }

    cout << "Convert success!" << endl;
    cout << "Mode: " << MODE_NAME << endl;
    cout << "Part: part3" << endl;
    cout << "Frames: " << frameCount << endl;
    cout << "Alpha range: 1, 4, 7, ..., " << 1 + (frameCount - 1) * 3 << endl;
    cout << "First input file: " << firstInputFile << endl;
    cout << "Second input file: " << secondInputFile << endl;
    cout << "Output directory: " << outputDir << endl;
    cout << "Input read time: " << inputReadMs << " ms" << endl;
    cout << "YUV420 to ARGB8888 time: " << yuvToArgbMs << " ms" << endl;
    cout << "Alpha blend time: " << alphaBlendMs << " ms" << endl;
    cout << "ARGB8888 to YUV420 time: " << argbToYuvMs << " ms" << endl;
    cout << "Output write time: " << outputWriteMs << " ms" << endl;
    cout << "Compute time without I/O: " << yuvToArgbMs + alphaBlendMs + argbToYuvMs << " ms" << endl;

    return 0;
}

int main(int argc, char* argv[]) {
    auto startTime = Clock::now();

    string partName = "part2";
    string demoName = "dem1";

    if (argc >= 2) {
        partName = argv[1];
    }

    if (argc >= 3) {
        demoName = argv[2];
    }

    if (partName == "part2") {
        int result = RunPart2(demoName);
        auto endTime = Clock::now();
        auto elapsedMs = ElapsedMs(startTime, endTime);
        cout << "Total time: " << elapsedMs << " ms" << endl;
        //cout << "Total time: " << fixed << setprecision(3) << elapsedMs / 1000.0 << " s" << endl;
        return result;
    }

    if (partName == "part3") {
        int result = RunPart3();
        auto endTime = Clock::now();
        auto elapsedMs = ElapsedMs(startTime, endTime);
        cout << "Total time: " << elapsedMs << " ms" << endl;
        //cout << "Total time: " << fixed << setprecision(3) << elapsedMs / 1000.0 << " s" << endl;
        return result;
    }

    cerr << "Unknown part: " << partName << endl;
    cerr << "Usage: ./main part2 [dem1|dem2]" << endl;
    cerr << "       ./main part3" << endl;
    return 1;
}
