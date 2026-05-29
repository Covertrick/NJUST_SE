#include <vector>
#include <fstream>
#include <iostream>
#include <string>
#include <cmath>        // 用于 exp, log, max, sqrt, tanh, abs
#include <algorithm>    // 用于 max_element, transform, random_shuffle
#include <limits>       // 用于 numeric_limits
#include <iomanip>      // 用于 std::fixed, std::setprecision
#include <map>          // 用于按类别计数样本
#include <cstdlib>      // 用于 rand, srand, NULL
#include <ctime>        // 用于 time (for srand)

#include <opencv2/opencv.hpp>
#include <opencv2/highgui/highgui.hpp>

using namespace std; // 使用 std 命名空间
using namespace cv;  // 使用 cv 命名空间

// --- 层数据和层的前向声明 ---
struct LayerData;
class Layer;

// --- 工具函数 ---
typedef unsigned int uint32_t;
//大端到小端
uint32_t reverseInt(uint32_t i) {
    unsigned char c1, c2, c3, c4;
    c1 = i & 255;
    c2 = (i >> 8) & 255;
    c3 = (i >> 16) & 255;
    c4 = (i >> 24) & 255;
    return ((uint32_t)c1 << 24) + ((uint32_t)c2 << 16) + ((uint32_t)c3 << 8) + c4;
}
//存储图像
struct MNIST_Image {
    vector<unsigned char> pixels;
    int width;
    int height;
};
//读取文件
vector<MNIST_Image> read_mnist_images(const string& full_path) {
    ifstream file(full_path.c_str(), ios::binary);
    vector<MNIST_Image> images;
    if (file.is_open()) {
        uint32_t magic_number = 0, number_of_images = 0, n_rows = 0, n_cols = 0;
        file.read((char*)&magic_number, sizeof(magic_number)); magic_number = reverseInt(magic_number);
        file.read((char*)&number_of_images, sizeof(number_of_images)); number_of_images = reverseInt(number_of_images);
        file.read((char*)&n_rows, sizeof(n_rows)); n_rows = reverseInt(n_rows);
        file.read((char*)&n_cols, sizeof(n_cols)); n_cols = reverseInt(n_cols);
        if (magic_number != 2051) { cerr << "图像文件 Magic Number 无效: " << magic_number << endl; return images; }
        int image_size = n_rows * n_cols;
        images.resize(number_of_images);
        for (uint32_t i = 0; i < number_of_images; ++i) {
            images[i].width = n_cols; images[i].height = n_rows;
            images[i].pixels.resize(image_size);
            if (!images[i].pixels.empty()) {
                file.read((char*)&images[i].pixels[0], image_size);
            }
        }
        file.close();
    }
    else { cerr << "无法打开图像文件: " << full_path << endl; }
    return images;
}
//读取标签
vector<unsigned char> read_mnist_labels(const string& full_path) {
    ifstream file(full_path.c_str(), ios::binary);
    vector<unsigned char> labels;
    if (file.is_open()) {
        uint32_t magic_number = 0, number_of_labels = 0;
        file.read((char*)&magic_number, sizeof(magic_number)); magic_number = reverseInt(magic_number);
        file.read((char*)&number_of_labels, sizeof(number_of_labels)); number_of_labels = reverseInt(number_of_labels);
        if (magic_number != 2049) { cerr << "标签文件 Magic Number 无效: " << magic_number << endl; return labels; }
        labels.resize(number_of_labels);
        if (!labels.empty()) {
            file.read((char*)&labels[0], number_of_labels);
        }
        file.close();
    }
    else { cerr << "无法打开标签文件: " << full_path << endl; }
    return labels;
}
//将标签变成独热码
Mat one_hot_encode(unsigned char label, int num_classes) {
    Mat one_hot = Mat::zeros(1, num_classes, CV_32F);
    if (label < num_classes) {
        one_hot.at<float>(0, label) = 1.0f;
    }
    return one_hot;
}
//计算交叉熵
float cross_entropy_loss(const Mat& predictions, const Mat& targets_one_hot) {
    if (predictions.rows != 1 || targets_one_hot.rows != 1 || predictions.cols != targets_one_hot.cols || predictions.cols == 0) {
        cerr << "错误: 交叉熵损失的输入维度不匹配或为空。" << endl;
        return -1.0f; // 返回一个明确的错误指示值
    }
    Mat log_predictions;
    float epsilon = 1e-9f; // 防止log(0)
    Mat clamped_predictions;
    cv::max(predictions, epsilon, clamped_predictions); // 将预测值限制在一个很小的正数以上
    cv::log(clamped_predictions, log_predictions);
    Mat loss_terms = -targets_one_hot.mul(log_predictions);
    return (float)sum(loss_terms)[0];
}
//计算准确率
float calculate_accuracy(const Mat& predictions, unsigned char true_label) {
    if (predictions.rows != 1 || predictions.empty() || predictions.cols == 0) {
        cerr << "错误: 准确率计算的预测维度不正确或为空。" << endl;
        return 0.0f;
    }
    Point predicted_class_loc;
    minMaxLoc(predictions, 0, 0, 0, &predicted_class_loc);
    return (predicted_class_loc.x == true_label) ? 1.0f : 0.0f;
}

//随机浮点数生成
float random_float(float min_r, float max_r) {
    if (min_r >= max_r) return min_r; // 处理边界情况
    return min_r + static_cast<float>(rand()) / (static_cast<float>(RAND_MAX / (max_r - min_r)));
}

struct LayerData {
    enum DataType { TYPE_UNINITIALIZED, TYPE_MAT, TYPE_VECTOR_MAT, TYPE_ERROR };
    DataType type;
    Mat mat_data;
    vector<Mat> vec_mat_data;
    string error_message; // 用于存储错误信息

    LayerData() : type(TYPE_UNINITIALIZED) {}
    LayerData(const Mat& m) : type(TYPE_MAT), mat_data(m) {}
    LayerData(const vector<Mat>& vm) : type(TYPE_VECTOR_MAT), vec_mat_data(vm) {}

    bool isMat() const { return type == TYPE_MAT; }
    bool isVecMat() const { return type == TYPE_VECTOR_MAT; }
    bool isError() const { return type == TYPE_ERROR; }
    bool isUninitialized() const { return type == TYPE_UNINITIALIZED; }

    const Mat& getMat() const { if (!isMat()) throw runtime_error("LayerData: 请求Mat，但类型不匹配 (" + getTypeName() + ") 或错误。" + error_message); return mat_data; }
    Mat& getMat() { if (!isMat()) throw runtime_error("LayerData: 请求Mat，但类型不匹配 (" + getTypeName() + ") 或错误。" + error_message); return mat_data; }
    const vector<Mat>& getVecMat() const { if (!isVecMat()) throw runtime_error("LayerData: 请求vector<Mat>，但类型不匹配 (" + getTypeName() + ") 或错误。" + error_message); return vec_mat_data; }
    vector<Mat>& getVecMat() { if (!isVecMat()) throw runtime_error("LayerData: 请求vector<Mat>，但类型不匹配 (" + getTypeName() + ") 或错误。" + error_message); return vec_mat_data; }

    void setError(const string& msg = "") { type = TYPE_ERROR; error_message = msg; }
    void setMat(const Mat& m) { type = TYPE_MAT; mat_data = m; vec_mat_data.clear(); error_message.clear(); }
    void setVecMat(const vector<Mat>& vm) { type = TYPE_VECTOR_MAT; vec_mat_data = vm; mat_data = Mat(); error_message.clear(); }
    string getTypeName() const {
        if (isMat()) return "Mat";
        if (isVecMat()) return "VecMat";
        if (isError()) return "Error";
        if (isUninitialized()) return "Uninitialized";
        return "Unknown";
    }
};

class Layer {
public:
    LayerData stored_input;  // 用于存储反向传播时需要的输入
    LayerData stored_output; // 有些层可能也需要存储输出 (例如ReLU)
    virtual ~Layer() {} // 基类的虚析构函数
    virtual void forward(const LayerData& input, LayerData& output) = 0;
    virtual void backward(const LayerData& gradient_from_next_layer, LayerData& gradient_wrt_input_for_prev_layer) = 0;
    virtual void update_parameters(float learning_rate) = 0; // 即使没有参数，也需要实现
};

class Conv2DLayer : public Layer {
public:
    int num_filters;
    int kernel_size;
    int stride;
    int padding;
    vector<Mat> weights_kernels; // 存储卷积核权重
    vector<float> biases;        // 存储偏置项
    bool initialized;

    // 用于存储反向传播计算出的梯度
    vector<Mat> d_weights_kernels; // 卷积核的梯度
    vector<float> d_biases;        // 偏置的梯度

    // 存储前向传播时的输入通道数，以便反向传播时使用
    int last_input_channels;


    Conv2DLayer(int num_filters_val, int kernel_size_val, int stride_val = 1, int padding_val = 0)
        : num_filters(num_filters_val), kernel_size(kernel_size_val), stride(stride_val), padding(padding_val), initialized(false), last_input_channels(0) {
    }

    void initialize_weights(int input_channels, double min_val = -0.1, double max_val = 0.1) {
        if (input_channels <= 0) {
            cerr << "错误: Conv2DLayer 初始化权重时 input_channels 必须大于0。" << endl;
            initialized = false;
            return;
        }
        last_input_channels = input_channels; // 记录输入通道数
        weights_kernels.resize(num_filters * input_channels);
        biases.resize(num_filters);
        d_weights_kernels.resize(num_filters * input_channels);
        d_biases.resize(num_filters, 0.0f);

        for (size_t i = 0; i < weights_kernels.size(); ++i) {
            weights_kernels[i] = Mat(kernel_size, kernel_size, CV_32F);
            d_weights_kernels[i] = Mat::zeros(kernel_size, kernel_size, CV_32F); // 初始化梯度为0
            for (int r = 0; r < kernel_size; ++r) {
                for (int c = 0; c < kernel_size; ++c) {
                    weights_kernels[i].at<float>(r, c) = random_float(min_val, max_val);
                }
            }
        }
        for (int i = 0; i < num_filters; ++i) { biases[i] = random_float(min_val, max_val); }
        initialized = true;
    }

    void forward(const LayerData& input, LayerData& output) {
        stored_input = input; // 存储输入以备反向传播使用
        vector<Mat> output_feature_maps;

        int current_input_channels = 0;
        int input_h = 0, input_w = 0;

        if (input.isMat()) {
            const Mat& input_map = input.getMat();
            if (input_map.empty()) { output.setError("Conv2D fwd: 输入Mat为空。"); stored_output = output; return; }
            current_input_channels = 1;
            input_h = input_map.rows;
            input_w = input_map.cols;
            if (!initialized) { initialize_weights(current_input_channels); }
            else if (last_input_channels != current_input_channels) {
                output.setError("Conv2D fwd: 输入通道数与初始化时不符 (Mat)。"); stored_output = output; return;
            }
        }
        else if (input.isVecMat()) {
            const vector<Mat>& input_feature_maps_vec = input.getVecMat();
            if (input_feature_maps_vec.empty()) { output.setError("Conv2D fwd: 输入vector<Mat>为空。"); stored_output = output; return; }
            current_input_channels = input_feature_maps_vec.size();
            input_h = input_feature_maps_vec[0].rows;
            input_w = input_feature_maps_vec[0].cols;
            if (!initialized) { initialize_weights(current_input_channels); }
            else if (last_input_channels != current_input_channels) {
                output.setError("Conv2D fwd: 输入通道数与初始化时不符 (VecMat)。"); stored_output = output; return;
            }
        }
        else {
            output.setError("Conv2D fwd: 未知或未初始化的输入类型。");
            stored_output = output;
            return;
        }

        if (!initialized) { // 如果初始化失败
            output.setError("Conv2D fwd: 权重未初始化成功。"); stored_output = output; return;
        }


        if (weights_kernels.size() != (size_t)num_filters * current_input_channels) {
            output.setError("Conv2D fwd: 权重数量与 (num_filters * input_channels) 不匹配。"); stored_output = output; return;
        }


        int output_height = (input_h - kernel_size + 2 * padding) / stride + 1;
        int output_width = (input_w - kernel_size + 2 * padding) / stride + 1;

        if (output_height <= 0 || output_width <= 0) {
            output.setError("Conv2D fwd: 计算得到的输出尺寸无效 (<=0)。");
            stored_output = output; return;
        }


        for (int f = 0; f < num_filters; ++f) { // 遍历每个滤波器 (输出通道)
            Mat combined_filter_output = Mat::zeros(output_height, output_width, CV_32F);
            for (int c_in = 0; c_in < current_input_channels; ++c_in) { // 遍历每个输入通道
                Mat current_input_channel_map;
                if (input.isMat()) {
                    current_input_channel_map = input.getMat();
                }
                else {
                    current_input_channel_map = input.getVecMat()[c_in];
                }

                Mat padded_input_channel;
                if (padding > 0) {
                    copyMakeBorder(current_input_channel_map, padded_input_channel, padding, padding, padding, padding, BORDER_CONSTANT, Scalar(0));
                }
                else {
                    padded_input_channel = current_input_channel_map;
                }

                size_t kernel_idx = f * current_input_channels + c_in;
                if (kernel_idx >= weights_kernels.size()) {
                    output.setError("Conv2D fwd: 卷积核索引越界。"); stored_output = output; return;
                }
                const Mat& current_kernel = weights_kernels[kernel_idx];

                for (int y_out = 0; y_out < output_height; ++y_out) {
                    for (int x_out = 0; x_out < output_width; ++x_out) {
                        int y_start_padded = y_out * stride;
                        int x_start_padded = x_out * stride;
                        Rect roi(x_start_padded, y_start_padded, kernel_size, kernel_size);

                        if (roi.x + roi.width > padded_input_channel.cols || roi.y + roi.height > padded_input_channel.rows) {
                            output.setError("Conv2D fwd: ROI 超出填充后输入的边界。"); stored_output = output; return;
                        }

                        Mat input_patch = padded_input_channel(roi);
                        Mat product;
                        multiply(input_patch, current_kernel, product);
                        combined_filter_output.at<float>(y_out, x_out) += (float)sum(product)[0];
                    }
                }
            }
            combined_filter_output += biases[f]; // 添加偏置
            output_feature_maps.push_back(combined_filter_output);
        }
        output.setVecMat(output_feature_maps);
        stored_output = output; // 存储输出以备反向传播使用 (例如ReLU层可能需要)
    }

    void backward(const LayerData& gradient_from_next_layer, LayerData& gradient_wrt_input_for_prev_layer) {
        // --- 0. 基本检查和设置 ---
        if (!gradient_from_next_layer.isVecMat()) {
            gradient_wrt_input_for_prev_layer.setError("Conv2D bwd: gradient_from_next_layer 必须是 VecMat。");
            return;
        }
        const vector<Mat>& dL_dOutput_maps = gradient_from_next_layer.getVecMat(); // 这些是损失 L 对本层输出 Z 的梯度 dL/dZ
        if (dL_dOutput_maps.empty() || (int)dL_dOutput_maps.size() != num_filters) {
            gradient_wrt_input_for_prev_layer.setError("Conv2D bwd: 输出梯度图数量与滤波器数量不匹配或为空。");
            return;
        }

        // 获取前向传播时存储的输入信息
        int input_height, input_width, num_input_channels_actual;
        Mat single_input_map_padded;         // 单输入通道情况下的填充后输入
        vector<Mat> multi_input_maps_padded; // 多输入通道情况下的填充后输入

        if (stored_input.isMat()) {
            const Mat& s_input_map = stored_input.getMat();
            if (s_input_map.empty()) { gradient_wrt_input_for_prev_layer.setError("Conv2D bwd: 存储的输入Mat为空。"); return; }
            input_height = s_input_map.rows;
            input_width = s_input_map.cols;
            num_input_channels_actual = 1;
            if (last_input_channels != 1) { gradient_wrt_input_for_prev_layer.setError("Conv2D bwd: 存储的输入通道数与记录不符 (Mat)。"); return; }
            copyMakeBorder(s_input_map, single_input_map_padded, padding, padding, padding, padding, BORDER_CONSTANT, Scalar(0));
        }
        else if (stored_input.isVecMat()) {
            const vector<Mat>& s_input_maps = stored_input.getVecMat();
            if (s_input_maps.empty()) { gradient_wrt_input_for_prev_layer.setError("Conv2D bwd: 存储的输入vector<Mat>为空。"); return; }
            input_height = s_input_maps[0].rows;
            input_width = s_input_maps[0].cols;
            num_input_channels_actual = s_input_maps.size();
            if (last_input_channels != num_input_channels_actual) { gradient_wrt_input_for_prev_layer.setError("Conv2D bwd: 存储的输入通道数与记录不符 (VecMat)。"); return; }
            multi_input_maps_padded.resize(num_input_channels_actual);
            for (int c = 0; c < num_input_channels_actual; ++c) {
                if (s_input_maps[c].empty() || s_input_maps[c].rows != input_height || s_input_maps[c].cols != input_width) {
                    gradient_wrt_input_for_prev_layer.setError("Conv2D bwd: 存储的输入图维度不一致。"); return;
                }
                copyMakeBorder(s_input_maps[c], multi_input_maps_padded[c], padding, padding, padding, padding, BORDER_CONSTANT, Scalar(0));
            }
        }
        else {
            gradient_wrt_input_for_prev_layer.setError("Conv2D bwd: 存储的输入类型未初始化或错误。"); return;
        }

        // 检查权重是否已为正确的输入通道数初始化
        if (weights_kernels.size() != (size_t)num_filters * num_input_channels_actual) {
            gradient_wrt_input_for_prev_layer.setError("Conv2D bwd: 权重数量与 (num_filters * 实际输入通道数) 不匹配。"); return;
        }
        if (d_weights_kernels.size() != weights_kernels.size() || d_biases.size() != (size_t)num_filters) {
            gradient_wrt_input_for_prev_layer.setError("Conv2D bwd: 梯度存储容器大小不正确。"); return;
        }


        // 输出维度 (应与 dL_dOutput_maps[f] 的维度匹配)
        int expected_output_height = (input_height - kernel_size + 2 * padding) / stride + 1;
        int expected_output_width = (input_width - kernel_size + 2 * padding) / stride + 1;
        if (dL_dOutput_maps[0].rows != expected_output_height || dL_dOutput_maps[0].cols != expected_output_width) {
            gradient_wrt_input_for_prev_layer.setError("Conv2D bwd: 输出梯度维度与预期不符。"); return;
        }
        int output_height = dL_dOutput_maps[0].rows;
        int output_width = dL_dOutput_maps[0].cols;

        // 初始化 dL/dX_padded (损失 L 相对于本层填充后输入 X_padded 的梯度)
        // 这个梯度最后会去掉填充，成为传递给前一层的梯度
        vector<Mat> dL_dX_padded_maps(num_input_channels_actual);
        int padded_input_height = input_height + 2 * padding;
        int padded_input_width = input_width + 2 * padding;
        for (int c = 0; c < num_input_channels_actual; ++c) {
            dL_dX_padded_maps[c] = Mat::zeros(padded_input_height, padded_input_width, CV_32F);
        }

        // --- 遍历每个滤波器 (即本层的每个输出通道) ---
        for (int f = 0; f < num_filters; ++f) {
            const Mat& dL_dZf = dL_dOutput_maps[f]; // 损失 L 对本层滤波器 f 输出 Zf 的梯度

            // --- 1. 计算偏置的梯度 (dL/db_f) ---
            // d_biases 应该累加梯度 (如果在一个batch内多次调用backward，但这里是SGD，每次调用后会更新并清零)
            // 对于SGD，每次反向传播计算的是当前样本的梯度，所以直接赋值或累加后在update_parameters中处理。
            // 这里我们假设d_biases在update_parameters之前不清零，所以用 +=
            d_biases[f] += (float)sum(dL_dZf)[0];

            // --- 遍历每个输入通道 ---
            for (int c_in = 0; c_in < num_input_channels_actual; ++c_in) {
                // 获取当前用于计算的填充后的输入通道图
                const Mat& current_padded_input_channel = (num_input_channels_actual == 1) ? single_input_map_padded : multi_input_maps_padded[c_in];
                size_t kernel_idx = f * num_input_channels_actual + c_in; // 计算当前 (滤波器f, 输入通道c_in) 对应的卷积核索引

                if (kernel_idx >= weights_kernels.size()) { // 安全检查
                    gradient_wrt_input_for_prev_layer.setError("Conv2D bwd: 卷积核索引越界。"); return;
                }
                const Mat& W_fc = weights_kernels[kernel_idx]; // 当前卷积核 W_fc

                // --- 2. 计算权重的梯度 (dL/dW_fc) ---
                // dL/dW_fc(ky, kx) = sum_{out_y, out_x} [ dL/dZf(out_y, out_x) * X_padded_c(out_y*stride + ky, out_x*stride + kx) ]
                // 这本质上是输入 X_padded_c 与 dL/dZf 的互相关 (correlation) 操作
                // d_weights_kernels 同样需要累加梯度
                for (int ky = 0; ky < kernel_size; ++ky) { // 遍历卷积核的行
                    for (int kx = 0; kx < kernel_size; ++kx) { // 遍历卷积核的列
                        float grad_sum_for_weight_element = 0.0f;
                        for (int out_y = 0; out_y < output_height; ++out_y) { // 遍历输出梯度图的行
                            for (int out_x = 0; out_x < output_width; ++out_x) { // 遍历输出梯度图的列
                                int in_y_padded = out_y * stride + ky; // 计算对应的填充后输入图中的行索引
                                int in_x_padded = out_x * stride + kx; // 计算对应的填充后输入图中的列索引

                                // 确保索引在填充后的输入图范围内 (理论上padding已保证，但多一层检查无妨)
                                if (in_y_padded >= 0 && in_y_padded < current_padded_input_channel.rows &&
                                    in_x_padded >= 0 && in_x_padded < current_padded_input_channel.cols) {
                                    grad_sum_for_weight_element += dL_dZf.at<float>(out_y, out_x) * current_padded_input_channel.at<float>(in_y_padded, in_x_padded);
                                }
                            }
                        }
                        d_weights_kernels[kernel_idx].at<float>(ky, kx) += grad_sum_for_weight_element;
                    }
                }

                // --- 3. 计算传递给前一层的梯度 (dL/dX_padded_c，由当前滤波器 f 贡献的部分) ---
                // dL/dX_padded_c(in_y_pad, in_x_pad) += sum_{ky,kx where valid} [ dL/dZf((in_y_pad-ky)/stride, (in_x_pad-kx)/stride) * W_fc(ky,kx) ]
                // 这本质上是 dL/dZf (经过步长调整) 与 W_fc 进行卷积 (或者说 dL/dZf 与 rot180(W_fc) 进行互相关)
                // 一个更直接的实现方法是：对于 dL/dZf 中的每个元素，将其乘以 W_fc，然后加到 dL/dX_padded_c 的对应区域
                for (int out_y = 0; out_y < output_height; ++out_y) {
                    for (int out_x = 0; out_x < output_width; ++out_x) {
                        float dL_dZf_val = dL_dZf.at<float>(out_y, out_x); // 当前输出梯度值
                        int y_start_in_padded = out_y * stride; // 对应到填充后输入图的起始行
                        int x_start_in_padded = out_x * stride; // 对应到填充后输入图的起始列

                        for (int ky = 0; ky < kernel_size; ++ky) { // 遍历卷积核的行
                            for (int kx = 0; kx < kernel_size; ++kx) { // 遍历卷积核的列
                                int target_y = y_start_in_padded + ky; // 计算梯度贡献到的填充后输入图的行索引
                                int target_x = x_start_in_padded + kx; // 计算梯度贡献到的填充后输入图的列索引

                                // 确保目标索引在 dL_dX_padded_maps[c_in] 的有效范围内
                                if (target_y >= 0 && target_y < padded_input_height && target_x >= 0 && target_x < padded_input_width) {
                                    dL_dX_padded_maps[c_in].at<float>(target_y, target_x) += dL_dZf_val * W_fc.at<float>(ky, kx);
                                }
                            }
                        }
                    }
                }
            } // 结束对输入通道 c_in 的遍历
        } // 结束对滤波器 f 的遍历

        // --- 4. 去掉 dL_dX_padded_maps 的填充，得到最终传递给前一层的梯度 dL/dX ---
        if (stored_input.isMat()) { // 如果原始输入是单个 Mat
            if (padding > 0) {
                Rect roi(padding, padding, input_width, input_height); // 定义去除填充后的区域
                gradient_wrt_input_for_prev_layer.setMat(dL_dX_padded_maps[0](roi).clone()); // 克隆以确保数据独立
            }
            else {
                gradient_wrt_input_for_prev_layer.setMat(dL_dX_padded_maps[0].clone());
            }
        }
        else if (stored_input.isVecMat()) { // 如果原始输入是 vector<Mat>
            vector<Mat> final_dL_dX_maps(num_input_channels_actual);
            for (int c = 0; c < num_input_channels_actual; ++c) {
                if (padding > 0) {
                    Rect roi(padding, padding, input_width, input_height);
                    final_dL_dX_maps[c] = dL_dX_padded_maps[c](roi).clone();
                }
                else {
                    final_dL_dX_maps[c] = dL_dX_padded_maps[c].clone();
                }
            }
            gradient_wrt_input_for_prev_layer.setVecMat(final_dL_dX_maps);
        }
        // 如果到这里没有设置错误，则反向传播成功
    }


    void update_parameters(float learning_rate) {
        if (!initialized) return; // 如果未初始化，则不更新

        for (size_t i = 0; i < weights_kernels.size(); ++i) {
            if (i < d_weights_kernels.size()) { // 确保梯度存在
                weights_kernels[i] -= learning_rate * d_weights_kernels[i];
                d_weights_kernels[i].setTo(Scalar(0)); // 清零梯度，为下一次迭代做准备
            }
        }
        for (size_t i = 0; i < biases.size(); ++i) {
            if (i < d_biases.size()) { // 确保梯度存在
                biases[i] -= learning_rate * d_biases[i];
                d_biases[i] = 0.0f; // 清零梯度
            }
        }
    }
};

class ReLULayer : public Layer {
public:
    void forward(const LayerData& input, LayerData& output) {
        stored_input = input; // ReLU反向传播需要前向的输入值
        if (input.isVecMat()) {
            const vector<Mat>& input_maps = input.getVecMat();
            if (input_maps.empty()) { output.setError("ReLU fwd: 输入vector<Mat>为空。"); stored_output = output; return; }
            vector<Mat> output_maps; output_maps.reserve(input_maps.size());
            for (size_t i = 0; i < input_maps.size(); ++i) {
                if (input_maps[i].empty()) { output.setError("ReLU fwd: 输入vector<Mat>中存在空Mat。"); stored_output = output; return; }
                output_maps.push_back(max(input_maps[i], 0));
            }
            output.setVecMat(output_maps);
        }
        else if (input.isMat()) {
            if (input.getMat().empty()) { output.setError("ReLU fwd: 输入Mat为空。"); stored_output = output; return; }
            output.setMat(max(input.getMat(), 0));
        }
        else { output.setError("ReLU fwd: 未知或未初始化的输入类型。"); }
        stored_output = output; // 也存储输出，虽然对于标准ReLU的backward不是必须的，但有些变体可能需要
    }
    void backward(const LayerData& gradient_from_next_layer, LayerData& gradient_wrt_input_for_prev_layer) {
        // ReLU的导数：输入 > 0 时为1，否则为0
        if (stored_input.isMat() && gradient_from_next_layer.isMat()) {
            const Mat& X = stored_input.getMat(); // 前向传播时的输入
            const Mat& dL_dY = gradient_from_next_layer.getMat(); // 损失对ReLU层输出Y的梯度
            if (X.empty() || dL_dY.empty() || X.size() != dL_dY.size()) {
                gradient_wrt_input_for_prev_layer.setError("ReLU bwd (Mat): 输入或梯度为空或尺寸不匹配。"); return;
            }
            Mat relu_derivative;
            cv::threshold(X, relu_derivative, 0, 1, THRESH_BINARY); // X > 0 的地方为1 (THRESH_BINARY会将非0值设为maxval)
            relu_derivative.convertTo(relu_derivative, CV_32F);     // 转换为float类型
            gradient_wrt_input_for_prev_layer.setMat(dL_dY.mul(relu_derivative)); // dL/dX = dL/dY * dY/dX
        }
        else if (stored_input.isVecMat() && gradient_from_next_layer.isVecMat()) {
            const vector<Mat>& X_vec = stored_input.getVecMat();
            const vector<Mat>& dL_dY_vec = gradient_from_next_layer.getVecMat();
            if (X_vec.size() != dL_dY_vec.size()) {
                gradient_wrt_input_for_prev_layer.setError("ReLU bwd (VecMat): 输入向量和梯度向量大小不匹配。"); return;
            }
            if (X_vec.empty()) { // 如果向量为空，则无需操作
                gradient_wrt_input_for_prev_layer.setVecMat({}); return;
            }

            vector<Mat> dL_dX_vec; dL_dX_vec.reserve(X_vec.size());
            for (size_t i = 0; i < X_vec.size(); ++i) {
                if (X_vec[i].empty() || dL_dY_vec[i].empty() || X_vec[i].size() != dL_dY_vec[i].size()) {
                    gradient_wrt_input_for_prev_layer.setError("ReLU bwd (VecMat): 向量内Mat为空或尺寸不匹配。"); return;
                }
                Mat relu_derivative;
                cv::threshold(X_vec[i], relu_derivative, 0, 1, THRESH_BINARY);
                relu_derivative.convertTo(relu_derivative, CV_32F);
                dL_dX_vec.push_back(dL_dY_vec[i].mul(relu_derivative));
            }
            gradient_wrt_input_for_prev_layer.setVecMat(dL_dX_vec);
        }
        else {
            gradient_wrt_input_for_prev_layer.setError("ReLU bwd: 存储的输入类型与下一层梯度类型不匹配或无效。");
        }
    }
    void update_parameters(float learning_rate) { /* ReLU层没有需要更新的参数 */ }
};

class MaxPooling2DLayer : public Layer {
public:
    int pool_size;
    int stride;
    // 存储每个输出元素对应的输入图中最大值的位置索引
    // 外层vector对应每个输入特征图，内层vector对应池化后的每个元素，Point是原始输入图中的(x,y)坐标
    vector<vector<Point>> max_indices_coords; // (x,y) in original input map for each pooled output

    MaxPooling2DLayer(int pool_size_val, int stride_val) : pool_size(pool_size_val), stride(stride_val) {
        if (pool_size_val <= 0 || stride_val <= 0) {
            throw runtime_error("MaxPooling2DLayer: pool_size 和 stride 必须大于0。");
        }
    }

    void forward(const LayerData& input, LayerData& output) {
        stored_input = input;
        if (!input.isVecMat()) { output.setError("MaxPool fwd: 输入必须是 vector<Mat>。"); stored_output = output; return; }
        const vector<Mat>& input_maps = input.getVecMat();
        if (input_maps.empty()) { output.setError("MaxPool fwd: 输入特征图向量为空。"); stored_output = output; return; }

        vector<Mat> output_maps; output_maps.reserve(input_maps.size());
        max_indices_coords.assign(input_maps.size(), vector<Point>()); // 清空并重置大小

        for (size_t i = 0; i < input_maps.size(); ++i) {
            const Mat& input_map = input_maps[i];
            if (input_map.empty()) { output.setError("MaxPool fwd: 输入特征图向量中存在空Mat。"); stored_output = output; return; }

            // 检查输入尺寸是否足够进行池化
            if (input_map.rows < pool_size || input_map.cols < pool_size) {
                // output.setError("MaxPool fwd: 输入图尺寸小于池化窗口尺寸。");
                // 这种情况下，输出尺寸会是0，后续会处理
            }

            int output_height = (input_map.rows - pool_size) / stride + 1;
            int output_width = (input_map.cols - pool_size) / stride + 1;

            if (output_height <= 0 || output_width <= 0) { // 如果输出尺寸无效，则为此通道生成一个空Mat
                output_maps.push_back(Mat()); // 添加一个空的Mat作为此通道的输出
                max_indices_coords[i].clear(); // 此通道没有最大值索引
                continue; // 继续处理下一个输入特征图
            }


            Mat pooled_map = Mat(output_height, output_width, CV_32F);
            max_indices_coords[i].resize(output_height * output_width); // 为当前特征图的输出索引分配空间

            for (int y = 0; y < output_height; ++y) {
                for (int x = 0; x < output_width; ++x) {
                    int y_start = y * stride;
                    int x_start = x * stride;
                    Rect roi(x_start, y_start, pool_size, pool_size);

                    if (roi.x + roi.width > input_map.cols || roi.y + roi.height > input_map.rows) {
                        output.setError("MaxPool fwd: ROI 超出输入图边界。"); stored_output = output; return;
                    }

                    Mat patch = input_map(roi);
                    double min_val_d, max_val_d;
                    Point min_loc_patch, max_loc_patch; // 在patch内部的相对坐标
                    minMaxLoc(patch, &min_val_d, &max_val_d, &min_loc_patch, &max_loc_patch);
                    pooled_map.at<float>(y, x) = (float)max_val_d;

                    // 存储最大值在原始输入图中的绝对坐标
                    // 确保索引在范围内
                    if (y * output_width + x < (int)max_indices_coords[i].size()) {
                        max_indices_coords[i][y * output_width + x] = Point(x_start + max_loc_patch.x, y_start + max_loc_patch.y);
                    }
                    else {
                        // 此情况理论上不应发生，因为resize过了
                        output.setError("MaxPool fwd: max_indices_coords 索引越界。"); stored_output = output; return;
                    }
                }
            }
            output_maps.push_back(pooled_map);
        }
        output.setVecMat(output_maps);
        stored_output = output;
    }
    void backward(const LayerData& gradient_from_next_layer, LayerData& gradient_wrt_input_for_prev_layer) {
        if (!gradient_from_next_layer.isVecMat() || !stored_input.isVecMat()) {
            gradient_wrt_input_for_prev_layer.setError("MaxPool bwd: 输入或梯度类型错误。"); return;
        }
        const vector<Mat>& dL_dOutput_vec = gradient_from_next_layer.getVecMat(); // 损失对池化层输出的梯度
        const vector<Mat>& X_vec = stored_input.getVecMat();                     // 池化层的原始输入

        if (dL_dOutput_vec.size() != X_vec.size() || dL_dOutput_vec.size() != max_indices_coords.size()) {
            gradient_wrt_input_for_prev_layer.setError("MaxPool bwd: 输入、梯度、索引向量大小不匹配。"); return;
        }
        if (X_vec.empty()) { // 如果输入为空，则梯度也为空
            gradient_wrt_input_for_prev_layer.setVecMat({}); return;
        }

        vector<Mat> dL_dX_vec; // 损失对池化层输入的梯度
        dL_dX_vec.reserve(X_vec.size());

        for (size_t i = 0; i < X_vec.size(); ++i) {
            if (X_vec[i].empty()) { // 如果某个原始输入图为空
                dL_dX_vec.push_back(Mat()); // 对应的梯度图也为空
                continue;
            }
            Mat dL_dX_map = Mat::zeros(X_vec[i].size(), X_vec[i].type()); // 初始化梯度为0
            const Mat& dL_dOutput_map = dL_dOutput_vec[i]; // 当前通道的输出梯度

            if (dL_dOutput_map.empty()) { // 如果这个通道的输出梯度是空的 (可能因为前向传播时输出尺寸为0)
                dL_dX_vec.push_back(dL_dX_map); // 添加全零梯度图
                continue;
            }


            int grad_idx = 0; // 用于遍历 max_indices_coords[i]
            for (int r_out = 0; r_out < dL_dOutput_map.rows; ++r_out) {
                for (int c_out = 0; c_out < dL_dOutput_map.cols; ++c_out) {
                    if (grad_idx < (int)max_indices_coords[i].size()) {
                        Point max_loc_in_X = max_indices_coords[i][grad_idx++]; // 获取最大值在原始输入图X_vec[i]中的坐标
                        // 将梯度 dL_dOutput_map.at<float>(r_out, c_out) 传递到原始输入图的对应位置
                        if (max_loc_in_X.y >= 0 && max_loc_in_X.y < dL_dX_map.rows &&
                            max_loc_in_X.x >= 0 && max_loc_in_X.x < dL_dX_map.cols) {
                            dL_dX_map.at<float>(max_loc_in_X.y, max_loc_in_X.x) += dL_dOutput_map.at<float>(r_out, c_out);
                        }
                        else {
                            // 索引越界，这通常不应该发生如果max_indices_coords是正确的
                            gradient_wrt_input_for_prev_layer.setError("MaxPool bwd: max_loc_in_X 坐标越界。"); return;
                        }
                    }
                    else {
                        // 梯度索引超出了存储的最大值位置数量，这可能意味着dL_dOutput_map的尺寸与max_indices_coords[i]不匹配
                        gradient_wrt_input_for_prev_layer.setError("MaxPool bwd: grad_idx 越界，dL_dOutput_map 与 max_indices_coords 不匹配。"); return;
                    }
                }
            }
            dL_dX_vec.push_back(dL_dX_map);
        }
        gradient_wrt_input_for_prev_layer.setVecMat(dL_dX_vec);
    }
    void update_parameters(float learning_rate) { /* MaxPooling层没有需要更新的参数 */ }
};

class FlattenLayer : public Layer {
public:
    vector<Size> original_shapes; // 存储原始特征图的尺寸 (高, 宽)
    int num_original_maps;        // 存储原始特征图的数量

    void forward(const LayerData& input, LayerData& output) {
        stored_input = input; // 存储输入以备反向传播使用
        if (!input.isVecMat()) { output.setError("Flatten fwd: 输入必须是 vector<Mat>。"); stored_output = output; return; }
        const vector<Mat>& input_maps = input.getVecMat();

        original_shapes.clear();
        if (input_maps.empty()) { // 如果输入为空向量
            output.setMat(Mat(1, 0, CV_32F)); // 输出一个1x0的空Mat
            num_original_maps = 0;
            stored_output = output;
            return;
        }

        num_original_maps = input_maps.size();
        original_shapes.reserve(num_original_maps);

        int total_elements = 0;
        for (size_t k = 0; k < input_maps.size(); ++k) {
            if (input_maps[k].empty()) { // 如果某个特征图为空
                // 可以选择报错，或者跳过这个特征图
                // 这里选择跳过，但记录一个0x0的形状
                original_shapes.push_back(Size(0, 0));
                continue;
            }
            total_elements += input_maps[k].rows * input_maps[k].cols;
            original_shapes.push_back(input_maps[k].size()); // 存储 Size(width, height)
        }

        if (total_elements == 0 && !input_maps.empty()) { // 如果所有输入图都为空，但输入向量不为空
            output.setMat(Mat(1, 0, CV_32F));
            stored_output = output;
            return;
        }
        if (total_elements == 0 && input_maps.empty()) { // 已在前面处理
            // output.setMat(Mat(1,0,CV_32F)); stored_output = output; return;
        }


        Mat flat_output(1, total_elements, CV_32F);
        int current_col = 0;
        for (size_t k = 0; k < input_maps.size(); ++k) {
            const Mat& input_map = input_maps[k];
            if (input_map.empty() || input_map.total() == 0) continue; // 跳过空图

            if (input_map.isContinuous()) {
                memcpy(flat_output.ptr<float>(0, current_col), input_map.ptr<float>(0), input_map.total() * input_map.elemSize());
            }
            else { // 如果Mat不连续，逐行复制
                for (int r = 0; r < input_map.rows; ++r) {
                    memcpy(flat_output.ptr<float>(0, current_col + r * input_map.cols), input_map.ptr<float>(r), input_map.cols * input_map.elemSize());
                }
            }
            current_col += input_map.total();
        }
        if (current_col != total_elements) { // 安全检查
            output.setError("Flatten fwd: 展平后的元素数量与预期不符。"); stored_output = output; return;
        }
        output.setMat(flat_output);
        stored_output = output;
    }
    void backward(const LayerData& gradient_from_next_layer, LayerData& gradient_wrt_input_for_prev_layer) {
        if (!gradient_from_next_layer.isMat()) {
            gradient_wrt_input_for_prev_layer.setError("Flatten bwd: gradient_from_next_layer 必须是 Mat。"); return;
        }
        // 检查 stored_input 是否与 original_shapes 和 num_original_maps 匹配
        if (!stored_input.isVecMat() && num_original_maps > 0) { // 如果之前有图，现在输入类型不对
            gradient_wrt_input_for_prev_layer.setError("Flatten bwd: 存储的输入类型与记录不符。"); return;
        }
        if (stored_input.isVecMat() && (int)stored_input.getVecMat().size() != num_original_maps) {
            gradient_wrt_input_for_prev_layer.setError("Flatten bwd: 存储的输入图数量与记录不符。"); return;
        }
        if (num_original_maps != (int)original_shapes.size()) {
            gradient_wrt_input_for_prev_layer.setError("Flatten bwd: original_shapes 数量与记录不符。"); return;
        }


        const Mat& dL_dFlat = gradient_from_next_layer.getMat(); // 损失对展平后向量的梯度

        if (num_original_maps == 0) { // 如果前向时没有输入图
            if (!dL_dFlat.empty() && dL_dFlat.total() != 0) {
                gradient_wrt_input_for_prev_layer.setError("Flatten bwd: 前向无输入，但反向有梯度。"); return;
            }
            gradient_wrt_input_for_prev_layer.setVecMat({}); // 返回空向量
            return;
        }


        vector<Mat> dL_dOrig_maps_vec;
        dL_dOrig_maps_vec.reserve(num_original_maps);
        int current_idx = 0; // 在 dL_dFlat 中的当前起始索引

        for (int k = 0; k < num_original_maps; ++k) {
            Size shape = original_shapes[k]; // 获取原始特征图的 Size(width, height)
            int num_elements_in_map = shape.height * shape.width;

            if (num_elements_in_map == 0) { // 如果原始图是空的
                dL_dOrig_maps_vec.push_back(Mat()); // 添加一个空Mat到梯度向量
                continue;
            }

            if (current_idx + num_elements_in_map > dL_dFlat.cols) {
                gradient_wrt_input_for_prev_layer.setError("Flatten bwd: 梯度索引超出 dL_dFlat 的边界。"); return;
            }
            // 从展平的梯度中提取对应当前原始特征图的部分，并 reshape
            Mat reshaped_grad = dL_dFlat.colRange(current_idx, current_idx + num_elements_in_map).clone();
            // reshape(新的通道数, 新的行数) -> reshape(0, shape.height) 表示保持原始通道数（通常为1，因为是单个Mat），行数为shape.height
            // OpenCV的Mat的reshape(int cn, int rows)中，cn是新的通道数。对于2D Mat，cn通常是1。
            // 如果原始是MxN，reshape(1, M)会得到MxN的Mat。
            reshaped_grad = reshaped_grad.reshape(1, shape.height); // cn=1, rows=shape.height -> Mat是 shape.height x shape.width

            if (reshaped_grad.cols != shape.width) { // 校验一下reshape后的宽度是否正确
                gradient_wrt_input_for_prev_layer.setError("Flatten bwd: Reshape后的梯度宽度与原始形状不符。"); return;
            }

            dL_dOrig_maps_vec.push_back(reshaped_grad);
            current_idx += num_elements_in_map;
        }

        if (current_idx != dL_dFlat.cols && !(dL_dFlat.empty() && current_idx == 0)) { // 如果所有元素未被完全使用 (除非dL_dFlat本身为空)
            gradient_wrt_input_for_prev_layer.setError("Flatten bwd: dL_dFlat 中的梯度未被完全分配。"); return;
        }
        gradient_wrt_input_for_prev_layer.setVecMat(dL_dOrig_maps_vec);
    }
    void update_parameters(float learning_rate) { /* Flatten层没有需要更新的参数 */ }
};

class DenseLayer : public Layer {
public:
    int output_neurons;
    Mat weights; // 权重矩阵，形状：input_neurons x output_neurons
    Mat biases;  // 偏置向量，形状：1 x output_neurons
    bool initialized;

    Mat d_weights; // 权重的梯度
    Mat d_biases;  // 偏置的梯度

    DenseLayer(int num_output_neurons) : output_neurons(num_output_neurons), initialized(false) {
        if (num_output_neurons <= 0) {
            throw runtime_error("DenseLayer: output_neurons 必须大于0。");
        }
    }

    void initialize_weights_internal(int input_neurons, double min_val = -0.1, double max_val = 0.1) {
        if (input_neurons <= 0) {
            cerr << "错误: DenseLayer 初始化权重时 input_neurons 必须大于0。" << endl;
            initialized = false;
            return;
        }
        weights = Mat(input_neurons, output_neurons, CV_32F);
        biases = Mat(1, output_neurons, CV_32F); // 偏置是行向量
        d_weights = Mat::zeros(input_neurons, output_neurons, CV_32F);
        d_biases = Mat::zeros(1, output_neurons, CV_32F);

        for (int r = 0; r < weights.rows; ++r) {
            for (int c = 0; c < weights.cols; ++c) {
                weights.at<float>(r, c) = random_float(min_val, max_val);
            }
        }
        for (int c_bias = 0; c_bias < biases.cols; ++c_bias) {
            biases.at<float>(0, c_bias) = random_float(min_val, max_val);
        }
        initialized = true;
    }
    void forward(const LayerData& input, LayerData& output) {
        stored_input = input; // 存储输入
        if (!input.isMat()) { output.setError("Dense fwd: 输入必须是 Mat。"); stored_output = output; return; }
        const Mat& input_mat_const = input.getMat(); // 使用const引用
        if (input_mat_const.empty()) { output.setError("Dense fwd: 输入Mat为空。"); stored_output = output; return; }

        Mat flat_input = input_mat_const.clone(); // 克隆以防修改原始数据
        // 确保输入是 1xN 的行向量
        if (flat_input.rows > 1 && flat_input.cols == 1) { // 如果是 Nx1 列向量
            flat_input = flat_input.t(); // 转置为 1xN
        }
        if (flat_input.rows != 1) {
            output.setError("Dense fwd: 输入必须是1D向量 (1xN Mat)。当前行数: " + to_string(flat_input.rows));
            stored_output = output; return;
        }
        if (flat_input.cols == 0) { // 处理输入维度为0的情况
            output.setError("Dense fwd: 输入向量的列数为0。"); stored_output = output; return;
        }


        if (!initialized) {
            initialize_weights_internal(flat_input.cols);
            if (!initialized) { // 如果初始化失败
                output.setError("Dense fwd: 权重初始化失败。"); stored_output = output; return;
            }
        }

        // 检查输入维度与权重矩阵的输入维度是否匹配
        if (flat_input.cols != weights.rows) {
            output.setError("Dense fwd: 输入维度 (" + to_string(flat_input.cols) + ") 与权重矩阵的输入维度 (" + to_string(weights.rows) + ") 不匹配。");
            stored_output = output; return;
        }

        Mat result = flat_input * weights + biases;
        output.setMat(result);
        stored_output = output;
    }
    void backward(const LayerData& gradient_from_next_layer, LayerData& gradient_wrt_input_for_prev_layer) {
        if (!gradient_from_next_layer.isMat() || !stored_input.isMat()) {
            gradient_wrt_input_for_prev_layer.setError("Dense bwd: 输入或梯度类型错误。"); return;
        }
        const Mat& dL_dOutput = gradient_from_next_layer.getMat(); // 损失对本层输出Y的梯度, 形状 1 x output_neurons
        const Mat& X = stored_input.getMat();                     // 本层输入X, 形状 1 x input_neurons (经过前向处理)

        if (dL_dOutput.empty() || X.empty()) {
            gradient_wrt_input_for_prev_layer.setError("Dense bwd: 输入或梯度为空。"); return;
        }
        if (dL_dOutput.cols != weights.cols || dL_dOutput.rows != 1) { // weights.cols is output_neurons
            gradient_wrt_input_for_prev_layer.setError("Dense bwd: dL_dOutput 维度 (" + to_string(dL_dOutput.rows) + "x" + to_string(dL_dOutput.cols) + ") 与权重输出维度 (" + to_string(weights.cols) + ") 不匹配。"); return;
        }
        if (X.cols != weights.rows || X.rows != 1) { // weights.rows is input_neurons
            gradient_wrt_input_for_prev_layer.setError("Dense bwd: 输入X维度 (" + to_string(X.rows) + "x" + to_string(X.cols) + ") 与权重输入维度 (" + to_string(weights.rows) + ") 不匹配。"); return;
        }
        if (!initialized || d_weights.empty() || d_biases.empty()) {
            gradient_wrt_input_for_prev_layer.setError("Dense bwd: 梯度矩阵未初始化或为空。"); return;
        }


        // 1. 计算权重的梯度 dL/dW = X^T * dL/dOutput
        // X (1 x input_neurons), X.t() (input_neurons x 1)
        // dL_dOutput (1 x output_neurons)
        // dL/dW (input_neurons x output_neurons)
        d_weights += X.t() * dL_dOutput;

        // 2. 计算偏置的梯度 dL/db = dL/dOutput (因为 Y = XW + b, dY/db = I, 所以 dL/db = dL/dY * dY/db = dL/dY)
        // dL_dOutput (1 x output_neurons), d_biases (1 x output_neurons)
        d_biases += dL_dOutput; // 按元素累加，或者直接赋值（如果dL_dOutput是单个样本的梯度）

        // 3. 计算传递给前一层的梯度 dL/dX = dL/dOutput * W^T
        // dL_dOutput (1 x output_neurons)
        // weights (input_neurons x output_neurons), weights.t() (output_neurons x input_neurons)
        // dL/dX (1 x input_neurons)
        Mat dL_dInput = dL_dOutput * weights.t();
        gradient_wrt_input_for_prev_layer.setMat(dL_dInput);
    }
    void update_parameters(float learning_rate) {
        if (!initialized) return;
        weights -= learning_rate * d_weights;
        biases -= learning_rate * d_biases;

        // 清零梯度，为下一次迭代（下一个样本或下一个batch）做准备
        d_weights.setTo(Scalar(0));
        d_biases.setTo(Scalar(0));
    }
};

class SoftmaxLayer : public Layer {
public:
    void forward(const LayerData& input, LayerData& output) {
        stored_input = input; // Softmax的反向传播通常与损失函数结合，这里简单透传梯度
        if (!input.isMat()) { output.setError("Softmax fwd: 输入必须是 Mat。"); stored_output = output; return; }
        const Mat& input_mat = input.getMat();
        if (input_mat.empty()) { output.setError("Softmax fwd: 输入Mat为空。"); stored_output = output; return; }
        if (input_mat.rows != 1) { output.setError("Softmax fwd: 输入必须是1xN的Mat。"); stored_output = output; return; }

        Mat exp_mat;
        double max_val_double;
        minMaxLoc(input_mat, 0, &max_val_double, 0, 0); // 找到最大值以提高数值稳定性
        float max_val = static_cast<float>(max_val_double);

        cv::exp(input_mat - max_val, exp_mat); // 减去最大值防止上溢出
        float sum_exp = (float)sum(exp_mat)[0];
        if (sum_exp == 0) sum_exp = 1e-9f; // 防止除以0

        output.setMat(exp_mat / sum_exp);
        stored_output = output; // 存储softmax的输出，反向传播时可能有用
    }
    void backward(const LayerData& gradient_from_next_layer, LayerData& gradient_wrt_input_for_prev_layer) {
        // Softmax层的反向传播通常与交叉熵损失函数一起计算。
        // 如果损失函数是交叉熵，则 dL/dInput_to_softmax = Softmax_Output - True_Labels_OneHot.
        // 这里的 gradient_from_next_layer 应该就是 (Softmax_Output - True_Labels_OneHot).
        // 所以我们直接将其传递给前一层。
        if (gradient_from_next_layer.isMat()) {
            if (gradient_from_next_layer.getMat().empty() && !stored_input.getMat().empty()) {
                // 如果下一层梯度为空，但本层输入不为空，可能意味着网络末端处理问题
                // 但如果本层输入也为空，则梯度为空是正常的
                // 为简单起见，如果下一层梯度为空，则本层传递的梯度也为空
                gradient_wrt_input_for_prev_layer.setMat(Mat()); return;
            }
            gradient_wrt_input_for_prev_layer.setMat(gradient_from_next_layer.getMat().clone());
        }
        else if (gradient_from_next_layer.isVecMat()) { // 不应该发生
            gradient_wrt_input_for_prev_layer.setError("Softmax bwd: gradient_from_next_layer 不应为 VecMat。");
        }
        else {
            gradient_wrt_input_for_prev_layer.setError("Softmax bwd: gradient_from_next_layer 类型无效。");
        }
    }
    void update_parameters(float learning_rate) { /* Softmax层没有需要更新的参数 */ }
};

class NeuralNetwork {
public:
    vector<Layer*> layers; // 使用原始指针存储层
    vector<LayerData> activations_history; // 存储每一层（包括输入）的输出，用于反向传播

    NeuralNetwork() {}
    ~NeuralNetwork() { // 析构函数释放层内存
        for (size_t i = 0; i < layers.size(); ++i) {
            delete layers[i];
            layers[i] = nullptr; // 设置为 nullptr 防止悬挂指针
        }
        layers.clear();
    }

    void add_layer(Layer* layer) {
        layers.push_back(layer);
    }

    Mat forward_pass(const Mat& input_image_normalized) {
        activations_history.clear();
        activations_history.resize(layers.size() + 1); // +1 用于存储原始输入

        LayerData current_data(input_image_normalized);
        activations_history[0] = current_data; // 存储原始输入

        for (size_t i = 0; i < layers.size(); ++i) {
            LayerData output_from_layer;
            // cout << "  Fwd Layer " << i << " type: " << typeid(*layers[i]).name() << endl;
            // if(current_data.isMat()) cout << "    Input Mat size: " << current_data.getMat().rows << "x" << current_data.getMat().cols << endl;
            // if(current_data.isVecMat()) cout << "    Input VecMat size: " << current_data.getVecMat().size() << (current_data.getVecMat().empty() ? "" : " first map: " + to_string(current_data.getVecMat()[0].rows) + "x" + to_string(current_data.getVecMat()[0].cols) ) << endl;


            layers[i]->forward(current_data, output_from_layer);

            if (output_from_layer.isError()) {
                cerr << "错误: 网络层 " << i << " (" << typeid(*layers[i]).name() << ") 前向传播失败。消息: " << output_from_layer.error_message << endl;
                return Mat(); // 返回空Mat表示错误
            }
            current_data = output_from_layer;
            activations_history[i + 1] = current_data; // 存储当前层的输出
            // if(current_data.isMat()) cout << "    Output Mat size: " << current_data.getMat().rows << "x" << current_data.getMat().cols << endl;
            // if(current_data.isVecMat()) cout << "    Output VecMat size: " << current_data.getVecMat().size() << (current_data.getVecMat().empty() ? "" : " first map: " + to_string(current_data.getVecMat()[0].rows) + "x" + to_string(current_data.getVecMat()[0].cols) ) << endl;

        }

        if (current_data.isMat()) {
            return current_data.getMat();
        }
        else {
            cerr << "错误: 网络最终输出类型不是Mat。" << endl;
            if (current_data.isError()) cerr << "  附加错误信息: " << current_data.error_message << endl;
            return Mat(); // 返回空Mat表示错误
        }
    }
    void backward_pass(const LayerData& dL_wrt_final_output) {
        LayerData current_gradient = dL_wrt_final_output;
        if (current_gradient.isError()) {
            cerr << "错误: backward_pass 初始梯度包含错误。消息: " << current_gradient.error_message << endl; return;
        }


        for (int i = layers.size() - 1; i >= 0; --i) {
            LayerData gradient_for_prev_layer;
            // cout << "  Bwd Layer " << i << " type: " << typeid(*layers[i]).name() << endl;
            // if(current_gradient.isMat()) cout << "    Input Grad Mat size: " << current_gradient.getMat().rows << "x" << current_gradient.getMat().cols << endl;
            // if(current_gradient.isVecMat()) cout << "    Input Grad VecMat size: " << current_gradient.getVecMat().size() << (current_gradient.getVecMat().empty() ? "" : " first map: " + to_string(current_gradient.getVecMat()[0].rows) + "x" + to_string(current_gradient.getVecMat()[0].cols) ) << endl;


            layers[i]->backward(current_gradient, gradient_for_prev_layer);

            if (gradient_for_prev_layer.isError()) {
                cerr << "错误: 网络层 " << i << " (" << typeid(*layers[i]).name() << ") 反向传播失败。消息: " << gradient_for_prev_layer.error_message << endl;
                return; // 提前退出
            }
            current_gradient = gradient_for_prev_layer;
            // if(current_gradient.isMat()) cout << "    Output Grad Mat size: " << current_gradient.getMat().rows << "x" << current_gradient.getMat().cols << endl;
            // if(current_gradient.isVecMat()) cout << "    Output Grad VecMat size: " << current_gradient.getVecMat().size() << (current_gradient.getVecMat().empty() ? "" : " first map: " + to_string(current_gradient.getVecMat()[0].rows) + "x" + to_string(current_gradient.getVecMat()[0].cols) ) << endl;

        }
    }
    void update_all_parameters(float learning_rate) {
        for (size_t i = 0; i < layers.size(); ++i) {
            layers[i]->update_parameters(learning_rate);
        }
    }
private:
    // 为简单起见，防止使用原始指针进行复制 (禁用拷贝构造和拷贝赋值)
    NeuralNetwork(const NeuralNetwork&);
    NeuralNetwork& operator=(const NeuralNetwork&);
};


void write_mat_to_csv(ofstream& file, const Mat& data_row) {
    if (!file.is_open()) {
        cerr << "错误: 文件未打开，无法写入CSV。" << endl;
        return;
    }
    if (data_row.empty()) { // 如果Mat为空，则写入一个空行以保持同步
        file << endl;
        return;
    }
    if (data_row.rows != 1 || data_row.type() != CV_32F) {
        cerr << "警告: write_mat_to_csv 接收到的Mat格式不符合预期 (非1行或非CV_32F)。尺寸: "
            << data_row.rows << "x" << data_row.cols << ", 类型: " << data_row.type() << endl;
        // 即使格式不对，也尝试写入，或者写入错误标记
        // file << "FORMAT_ERROR" << endl;
        // return;
    }

    for (int j = 0; j < data_row.cols; ++j) {
        file << fixed << setprecision(8) << data_row.at<float>(0, j);
        if (j < data_row.cols - 1) {
            file << ",";
        }
    }
    file << endl;
}

Mat flatten_feature_maps(const vector<Mat>& feature_maps) {
    if (feature_maps.empty()) {
        return Mat(1, 0, CV_32F); // 返回一个1x0的空Mat
    }
    int total_elements = 0;
    for (size_t k = 0; k < feature_maps.size(); ++k) {
        if (feature_maps[k].empty()) continue; // 跳过空特征图
        total_elements += feature_maps[k].rows * feature_maps[k].cols;
    }
    if (total_elements == 0) { // 如果所有特征图都为空或总元素为0
        return Mat(1, 0, CV_32F);
    }

    Mat flat_output(1, total_elements, CV_32F);
    int current_col = 0;
    for (size_t k = 0; k < feature_maps.size(); ++k) {
        const Mat& feature_map = feature_maps[k];
        if (feature_map.empty() || feature_map.total() == 0) continue;

        if (feature_map.isContinuous()) {
            memcpy(flat_output.ptr<float>(0, current_col), feature_map.ptr<float>(0), feature_map.total() * feature_map.elemSize());
        }
        else {
            for (int r = 0; r < feature_map.rows; ++r) {
                memcpy(flat_output.ptr<float>(0, current_col + r * feature_map.cols), feature_map.ptr<float>(r), feature_map.cols * feature_map.elemSize());
            }
        }
        current_col += feature_map.total();
    }
    if (current_col != total_elements) {
        cerr << "错误: flatten_feature_maps 中复制的元素数量 (" << current_col << ") 与预期总数 (" << total_elements << ") 不符。" << endl;
        // 可以选择返回部分结果或空Mat
        if (current_col > 0) return flat_output.colRange(0, current_col);
        return Mat(1, 0, CV_32F);
    }
    return flat_output;
}


int main() {
    srand(time(0)); // 初始化随机种子

    string train_images_path = "train-images-idx3-ubyte";
    string train_labels_path = "train-labels-idx1-ubyte";

    vector<MNIST_Image> all_mnist_original_train_images = read_mnist_images(train_images_path);
    vector<unsigned char> all_mnist_original_train_labels = read_mnist_labels(train_labels_path);

    if (all_mnist_original_train_images.empty() || all_mnist_original_train_labels.empty()) {
        cout << "未能加载原始MNIST训练数据，请检查文件路径。" << endl; return -1;
    }
    cout << "已加载的原始MNIST训练图像总数: " << all_mnist_original_train_images.size() << endl;
    if (all_mnist_original_train_images.size() != all_mnist_original_train_labels.size()) {
        cout << "错误：图像数量和标签数量不匹配！" << endl; return -1;
    }


    vector<MNIST_Image> final_training_images;
    vector<unsigned char> final_training_labels;
    vector<MNIST_Image> new_test_subset_images;
    vector<unsigned char> new_test_subset_labels;

    map<unsigned char, int> class_counts_for_test_subset;
    int samples_per_class_for_test = 50;
    int num_defined_classes = 10;
    int target_test_subset_size = num_defined_classes * samples_per_class_for_test;
    vector<bool> taken_for_test_subset(all_mnist_original_train_images.size(), false);

    cout << "正在从原始训练数据创建新的测试子集 (每个类别 " << samples_per_class_for_test << " 个样本)..." << endl;

    vector<size_t> original_indices(all_mnist_original_train_images.size());
    for (size_t i = 0; i < original_indices.size(); ++i) original_indices[i] = i;
    random_shuffle(original_indices.begin(), original_indices.end());

    for (size_t k = 0; k < original_indices.size(); ++k) {
        size_t i = original_indices[k];
        if (new_test_subset_images.size() >= (size_t)target_test_subset_size) {
            bool all_filled = true;
            for (int c_cls = 0; c_cls < num_defined_classes; ++c_cls) {
                if (class_counts_for_test_subset[static_cast<unsigned char>(c_cls)] < samples_per_class_for_test) {
                    all_filled = false;
                    break;
                }
            }
            if (all_filled) break;
        }

        unsigned char label = all_mnist_original_train_labels[i];
        if (label < num_defined_classes && class_counts_for_test_subset[label] < samples_per_class_for_test) {
            new_test_subset_images.push_back(all_mnist_original_train_images[i]);
            new_test_subset_labels.push_back(label);
            class_counts_for_test_subset[label]++;
            taken_for_test_subset[i] = true;
        }
    }
    cout << "创建的新测试子集大小: " << new_test_subset_images.size() << endl;
    if (new_test_subset_images.size() < (size_t)target_test_subset_size) {
        cout << "警告: 未能为新测试子集的每个类别收集到 " << samples_per_class_for_test << " 个样本。" << endl;
        cout << "各类别样本数量 (新测试子集):" << endl;
        for (map<unsigned char, int>::const_iterator it = class_counts_for_test_subset.begin(); it != class_counts_for_test_subset.end(); ++it) {
            cout << "  类别 " << (int)it->first << ": " << it->second << " 个样本" << endl;
        }
    }
    if (new_test_subset_images.empty()) {
        cout << "错误: 创建的新测试子集为空。" << endl; return -1;
    }


    int final_training_set_target_size = 1000; // 减少训练集大小以便快速测试
    cout << "正在从剩余样本中创建新的训练集 (目标大小: " << final_training_set_target_size << ")..." << endl;
    int count_training_added = 0;
    for (size_t k = 0; k < original_indices.size() && count_training_added < final_training_set_target_size; ++k) {
        size_t i = original_indices[k];
        if (!taken_for_test_subset[i]) {
            final_training_images.push_back(all_mnist_original_train_images[i]);
            final_training_labels.push_back(all_mnist_original_train_labels[i]);
            count_training_added++;
        }
    }
    cout << "创建的最终训练集大小: " << final_training_images.size() << endl;
    if (final_training_images.empty()) {
        cout << "错误: 创建的最终训练集为空。" << endl; return -1;
    }
    // --- 结束：创建数据集 ---

    NeuralNetwork model;

    // 简单的 LeNet-like 结构
    model.add_layer(new Conv2DLayer(8, 3, 1, 1));     // 输出: (N, 8, 28, 28) -> (N, 8, 14, 14) after pool
    model.add_layer(new ReLULayer());
    model.add_layer(new MaxPooling2DLayer(2, 2));     // 特征点1: Conv1_Pool, 输出 (N, 8, 14, 14)

    model.add_layer(new Conv2DLayer(16, 3, 1, 1));    // 输入 (N, 8, 14, 14), 输出 (N, 16, 14, 14) -> (N, 16, 7, 7) after pool
    model.add_layer(new ReLULayer());
    model.add_layer(new MaxPooling2DLayer(2, 2));     // 输出 (N, 16, 7, 7)

    model.add_layer(new Conv2DLayer(32, 3, 1, 1));    // 输入 (N, 16, 7, 7), 输出 (N, 32, 7, 7)
    model.add_layer(new ReLULayer());                 // 输出 (N, 32, 7, 7)
    // 如果再加一个MaxPooling(2,2) -> (N, 32, 3, 3) (7-2)/2+1 = 3, (7-2)/2+1 = 2 if not careful with odd sizes
    // 7x7, kernel 2, stride 2 -> (7-2)/2 + 1 = 2.5 + 1 = 3 (floor or ceil?)
    // (W-K)/S + 1. (7-2)/2+1 = 3.
    // (7-3)/1+1 = 5.
    // (7-3, p1)/1+1 = (7-3+2)/1+1 = 7.
    // For 7x7 input to flatten: 32 * 7 * 7 = 32 * 49 = 1568 features

    model.add_layer(new FlattenLayer());              // 输入 (N, 32, 7, 7) -> 输出 (N, 1568)
    model.add_layer(new DenseLayer(64));              // 特征点2: Dense1_ReLU (after ReLU)
    model.add_layer(new ReLULayer());
    model.add_layer(new DenseLayer(num_defined_classes)); // 特征点3: FinalDense_Output (pre-softmax)
    model.add_layer(new SoftmaxLayer());
    cout << "神经网络已构建，包含 " << model.layers.size() << " 层。" << endl;


    int num_epochs = 10; // 增加epoch数量
    float learning_rate = 0.01f; // 稍微降低学习率

    vector<float> train_loss_history, test_loss_history;
    vector<float> train_accuracy_history, test_accuracy_history;

    cout << "\n开始使用新的数据集进行训练..." << endl;
    for (int epoch = 0; epoch < num_epochs; ++epoch) {
        cout << "Epoch " << epoch + 1 << "/" << num_epochs << endl;
        float current_epoch_train_loss = 0.0f;
        float current_epoch_train_accuracy = 0.0f;
        int valid_train_samples = 0;


        vector<int> train_indices(final_training_images.size());
        for (size_t k_idx = 0; k_idx < train_indices.size(); ++k_idx) { train_indices[k_idx] = k_idx; }
        random_shuffle(train_indices.begin(), train_indices.end());

        for (size_t i = 0; i < final_training_images.size(); ++i) {
            int sample_idx = train_indices[i];
            const MNIST_Image& train_image = final_training_images[sample_idx];
            unsigned char train_label = final_training_labels[sample_idx];

            Mat input_mat_uchar(train_image.height, train_image.width, CV_8UC1, (void*)&train_image.pixels[0]);
            Mat float_input_mat;
            input_mat_uchar.convertTo(float_input_mat, CV_32F, 1.0 / 255.0);
            Mat target_one_hot = one_hot_encode(train_label, num_defined_classes);

            Mat predictions = model.forward_pass(float_input_mat);
            if (predictions.empty()) {
                cout << "警告: 训练样本 " << sample_idx << " 前向传播失败，跳过。" << endl;
                continue;
            }
            valid_train_samples++;

            float loss = cross_entropy_loss(predictions, target_one_hot);
            if (loss >= 0) current_epoch_train_loss += loss;
            else { cout << "警告: 训练样本 " << sample_idx << " 损失计算无效 (" << loss << ")，跳过损失累加。" << endl; }


            current_epoch_train_accuracy += calculate_accuracy(predictions, train_label);

            Mat dL_dPredictions = predictions - target_one_hot; // dL/dSoftmaxOutput * dSoftmaxOutput/dLogits (简化后)
            LayerData dL_dPredictions_data(dL_dPredictions);

            model.backward_pass(dL_dPredictions_data);
            model.update_all_parameters(learning_rate);

            if ((i + 1) % 100 == 0 || (i + 1) == final_training_images.size()) { // 减少打印频率
                cout << "  样本 " << i + 1 << "/" << final_training_images.size()
                    << ", 当前平均训练损失: " << (valid_train_samples > 0 ? current_epoch_train_loss / valid_train_samples : 0.0f)
                    << ", 当前平均训练准确率: " << (valid_train_samples > 0 ? current_epoch_train_accuracy / valid_train_samples : 0.0f) << endl;
            }
        }

        float avg_epoch_train_loss = (valid_train_samples > 0) ? current_epoch_train_loss / valid_train_samples : 0.0f;
        float avg_epoch_train_accuracy = (valid_train_samples > 0) ? current_epoch_train_accuracy / valid_train_samples : 0.0f;
        train_loss_history.push_back(avg_epoch_train_loss);
        train_accuracy_history.push_back(avg_epoch_train_accuracy);

        float current_epoch_test_loss = 0.0f;
        float current_epoch_test_accuracy = 0.0f;
        int valid_test_samples = 0;
        cout << "  评估新的测试子集..." << endl;
        if (!new_test_subset_images.empty()) {
            for (size_t i = 0; i < new_test_subset_images.size(); ++i) {
                const MNIST_Image& test_image = new_test_subset_images[i];
                unsigned char test_label = new_test_subset_labels[i];

                Mat input_mat_uchar(test_image.height, test_image.width, CV_8UC1, (void*)&test_image.pixels[0]);
                Mat float_input_mat;
                input_mat_uchar.convertTo(float_input_mat, CV_32F, 1.0 / 255.0);

                Mat predictions = model.forward_pass(float_input_mat);
                if (predictions.empty()) {
                    cout << "警告: 测试样本 " << i << " 前向传播失败，跳过。" << endl;
                    continue;
                }
                valid_test_samples++;

                Mat target_one_hot_test = one_hot_encode(test_label, num_defined_classes);
                float test_loss_sample = cross_entropy_loss(predictions, target_one_hot_test);
                if (test_loss_sample >= 0) current_epoch_test_loss += test_loss_sample;
                else { cout << "警告: 测试样本 " << i << " 损失计算无效 (" << test_loss_sample << ")，跳过损失累加。" << endl; }

                current_epoch_test_accuracy += calculate_accuracy(predictions, test_label);
            }
        }
        float avg_epoch_test_loss = (valid_test_samples > 0) ? current_epoch_test_loss / valid_test_samples : 0.0f;
        float avg_epoch_test_accuracy = (valid_test_samples > 0) ? current_epoch_test_accuracy / valid_test_samples : 0.0f;
        test_loss_history.push_back(avg_epoch_test_loss);
        test_accuracy_history.push_back(avg_epoch_test_accuracy);

        cout << "  Epoch " << epoch + 1 << " 完成: "
            << "训练损失: " << fixed << setprecision(4) << avg_epoch_train_loss
            << ", 训练准确率: " << avg_epoch_train_accuracy
            << ", 测试损失: " << avg_epoch_test_loss
            << ", 测试准确率: " << avg_epoch_test_accuracy << endl;
    }

    cout << "\n训练完成。" << endl;

    cout << "\n训练历史记录:" << endl;
    cout << "Epoch | Train Loss | Train Acc | Test Loss  | Test Acc" << endl;
    cout << "-------------------------------------------------------" << endl;
    for (size_t i = 0; i < train_loss_history.size(); ++i) {
        cout << setw(5) << (int)(i + 1) << " | "
            << setw(10) << fixed << setprecision(4) << train_loss_history[i] << " | "
            << setw(9) << fixed << setprecision(4) << train_accuracy_history[i] << " | "
            << setw(10) << fixed << setprecision(4) << test_loss_history[i] << " | "
            << setw(8) << fixed << setprecision(4) << test_accuracy_history[i] << endl;
    }


    cout << "\n开始导出特征用于可视化..." << endl;
    if (new_test_subset_images.empty()) {
        cout << "错误: new_test_subset_images 为空，无法导出特征。" << endl;
    }
    else {
        // activations_history[0]是输入图像本身
        // activations_history[i+1]是layers[i]的输出
        // 根据新的网络结构调整索引
        // Conv1 (layers[0]) -> ReLU1 (layers[1]) -> Pool1 (layers[2]) -> activations_history[3]
        // Conv2 (layers[3]) -> ReLU2 (layers[4]) -> Pool2 (layers[5]) -> activations_history[6]
        // Conv3 (layers[6]) -> ReLU3 (layers[7]) -> activations_history[8]
        // Flatten (layers[8]) -> activations_history[9]
        // Dense1 (layers[9]) -> ReLU_Dense1 (layers[10]) -> activations_history[11]
        // Dense2 (layers[11]) -> activations_history[12] (pre-softmax)
        // Softmax (layers[12]) -> activations_history[13]

        int conv1_pool_idx = 2 + 1;    // layers[2] (MaxPooling2DLayer) 的输出
        int dense1_relu_idx = 10 + 1;  // layers[10] (ReLULayer after Dense) 的输出
        int final_dense_idx = 11 + 1;  // layers[11] (DenseLayer before Softmax) 的输出

        ofstream conv1_features_file("features_conv1_pool.csv");
        ofstream dense1_features_file("features_dense1_relu.csv");
        ofstream final_dense_features_file("features_final_dense.csv");
        ofstream labels_file("features_labels.csv");

        if (!conv1_features_file.is_open() || !dense1_features_file.is_open() ||
            !final_dense_features_file.is_open() || !labels_file.is_open()) {
            cerr << "错误: 无法打开一个或多个用于特征导出的CSV文件。" << endl;
        }
        else {
            cout << "将为 " << new_test_subset_images.size() << " 个测试样本导出特征。" << endl;
            for (size_t i = 0; i < new_test_subset_images.size(); ++i) {
                if ((i + 1) % 50 == 0) {
                    cout << "  正在处理样本 " << (i + 1) << "/" << new_test_subset_images.size() << " 进行特征导出..." << endl;
                }
                const MNIST_Image& image = new_test_subset_images[i];
                unsigned char label = new_test_subset_labels[i];

                Mat input_mat_uchar(image.height, image.width, CV_8UC1, (void*)&image.pixels[0]);
                Mat float_input_mat;
                input_mat_uchar.convertTo(float_input_mat, CV_32F, 1.0 / 255.0);

                model.forward_pass(float_input_mat); // 执行前向传播以填充 activations_history

                if (model.activations_history.empty()) {
                    cerr << "警告: 样本 " << i << " 特征导出时 activations_history 为空，跳过。" << endl;
                    // 写入空行以保持同步
                    conv1_features_file << endl; dense1_features_file << endl; final_dense_features_file << endl; labels_file << endl;
                    continue;
                }

                size_t max_req_idx = 0;
                if (conv1_pool_idx >= 0) max_req_idx = max(max_req_idx, (size_t)conv1_pool_idx);
                if (dense1_relu_idx >= 0) max_req_idx = max(max_req_idx, (size_t)dense1_relu_idx);
                if (final_dense_idx >= 0) max_req_idx = max(max_req_idx, (size_t)final_dense_idx);


                if (model.activations_history.size() <= max_req_idx) {
                    cerr << "警告: 样本 " << i << " 特征导出时 activations_history 大小不足 (" << model.activations_history.size() << " vs " << max_req_idx << ")，跳过。" << endl;
                    conv1_features_file << endl; dense1_features_file << endl; final_dense_features_file << endl; labels_file << endl;
                    continue;
                }

                // 1. 导出第一个选定卷积层 (Conv1_Pool) 的特征
                if (conv1_pool_idx >= 0 && conv1_pool_idx < (int)model.activations_history.size()) {
                    const LayerData& conv1_data = model.activations_history[conv1_pool_idx];
                    if (conv1_data.isVecMat()) {
                        Mat flat_conv1_features = flatten_feature_maps(conv1_data.getVecMat());
                        write_mat_to_csv(conv1_features_file, flat_conv1_features);
                    }
                    else { conv1_features_file << endl; /* 写入空行或错误标记 */ }
                }
                else { conv1_features_file << endl; }


                // 2. 导出第一个选定全连接层 (Dense1_ReLU) 的特征
                if (dense1_relu_idx >= 0 && dense1_relu_idx < (int)model.activations_history.size()) {
                    const LayerData& dense1_data = model.activations_history[dense1_relu_idx];
                    if (dense1_data.isMat()) {
                        write_mat_to_csv(dense1_features_file, dense1_data.getMat());
                    }
                    else { dense1_features_file << endl; }
                }
                else { dense1_features_file << endl; }


                // 3. 导出最终全连接层 (FinalDense_Output, pre-softmax) 的特征
                if (final_dense_idx >= 0 && final_dense_idx < (int)model.activations_history.size()) {
                    const LayerData& final_dense_data = model.activations_history[final_dense_idx];
                    if (final_dense_data.isMat()) {
                        write_mat_to_csv(final_dense_features_file, final_dense_data.getMat());
                    }
                    else { final_dense_features_file << endl; }
                }
                else { final_dense_features_file << endl; }


                // 4. 导出标签
                labels_file << static_cast<int>(label) << endl;
            }

            conv1_features_file.close();
            dense1_features_file.close();
            final_dense_features_file.close();
            labels_file.close();
            cout << "特征和标签已导出到CSV文件。" << endl;
            cout << "文件列表: features_conv1_pool.csv, features_dense1_relu.csv, features_final_dense.csv, features_labels.csv" << endl;
        }
    }

    return 0;
}

