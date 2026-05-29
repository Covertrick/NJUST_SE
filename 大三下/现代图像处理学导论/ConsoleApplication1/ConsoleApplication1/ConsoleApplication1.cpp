#include <opencv.hpp>
#include <iostream>
#include <cmath>
#define M_PI 3.14159265753
using namespace std;
using namespace cv;

// 生成高斯核
Mat createGaussianKernel(int size, double sigma) {
    int halfSize = size / 2;
    Mat kernel(size, size, CV_64F);

    double sum = 0.0;
    for (int y = -halfSize; y <= halfSize; y++) {
        for (int x = -halfSize; x <= halfSize; x++) {
            double value = exp(-(x * x + y * y) / (2 * sigma * sigma)) / (2 * M_PI * sigma * sigma);
            kernel.at<double>(y + halfSize, x + halfSize) = value;
            sum += value;
        }
    }

    // 归一化，使得高斯核的和为1
    kernel /= sum;

    return kernel;
}

// 镜像扩展图像边界
Mat mirrorExtend(const Mat& img, int kernelSize) {
    int border = kernelSize / 2;
    int rows = img.rows;
    int cols = img.cols;
    Mat extendedImg = Mat::zeros(rows + 2 * border, cols + 2 * border, img.type());

    // 对原图像进行镜像扩展
    for (int y = 0; y < rows; y++) {
        for (int x = 0; x < cols; x++) {
            // 将原图像的像素复制到扩展图像的中心
            extendedImg.at<Vec3b>(y + border, x + border) = img.at<Vec3b>(y, x);
        }
    }

    // 扩展上边界
    for (int y = 0; y < border; y++) {
        for (int x = 0; x < cols; x++) {
            // 镜像扩展：上边界是通过反射下边界像素来填充
            extendedImg.at<Vec3b>(border - y - 1, x + border) = img.at<Vec3b>(y, x);
        }
    }

    // 扩展下边界
    for (int y = rows - border; y < rows; y++) {
        for (int x = 0; x < cols; x++) {
            // 镜像扩展：下边界是通过反射上边界像素来填充
            extendedImg.at<Vec3b>(rows + border + (rows - y - 1), x + border) = img.at<Vec3b>(y, x);
        }
    }

    // 扩展左边界
    for (int y = 0; y < rows; y++) {
        for (int x = 0; x < border; x++) {
            // 镜像扩展：左边界是通过反射右边界像素来填充
            extendedImg.at<Vec3b>(y + border, border - x - 1) = img.at<Vec3b>(y, x);
        }
    }

    // 扩展右边界
    for (int y = 0; y < rows; y++) {
        for (int x = cols - border; x < cols; x++) {
            // 镜像扩展：右边界是通过反射左边界像素来填充
            extendedImg.at<Vec3b>(y + border, cols + border + (cols - x - 1)) = img.at<Vec3b>(y, x);
        }
    }

    return extendedImg;
}


// 对图像应用高斯模糊
Mat applyGaussianBlur(const Mat& img, int kernelSize, double sigma) {
    Mat result = img.clone();
    int border = kernelSize / 2;

    // 对图像进行镜像扩展
    Mat extendedImg = mirrorExtend(img, kernelSize);

    // 生成高斯核
    Mat kernel = createGaussianKernel(kernelSize, sigma);

    // 对每个像素进行卷积操作
    for (int y = border; y < img.rows + border; y++) {
        for (int x = border; x < img.cols + border; x++) {
            Vec3b sum(0, 0, 0);
            for (int ky = -border; ky <= border; ky++) {
                for (int kx = -border; kx <= border; kx++) {
                    // 获取扩展后的图像中对应位置的像素值
                    Vec3b pixel = extendedImg.at<Vec3b>(y + ky, x + kx);
                    // 高斯核的权重
                    double weight = kernel.at<double>(ky + border, kx + border);
                    // 累加加权后的像素值
                    sum[0] += pixel[0] * weight;
                    sum[1] += pixel[1] * weight;
                    sum[2] += pixel[2] * weight;
                }
            }
            // 将加权后的结果赋给目标像素
            result.at<Vec3b>(y - border, x - border) = sum;
        }
    }

    return result;
}

int main() {
    // 读取图像
    Mat img;
    img = imread("C:\\Users\\金瑞翀\\Pictures\\test1.jpg");

    // 检查图像是否加载成功
    if (img.empty()) {
        cout << "请确认图像文件名是否正确" << endl;
        return 0;
    }

    // 设置高斯模糊的参数
    int kernelSize = 9; // 高斯核的大小
    double sigma = 5.0;  // 高斯核的标准差

    // 对图像应用高斯模糊
    Mat blurredImg = applyGaussianBlur(img, kernelSize, sigma);

    // 显示原始图像和模糊后的图像
    imshow("Original Image", img);
    imshow("Blurred Image", blurredImg);

    // 等待用户按键
    waitKey(0);

    return 0;
}
