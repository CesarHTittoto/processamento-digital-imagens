#include <cmath>
#include <iostream>
#include <opencv2/opencv.hpp>

int main() {
  int SIDE = 256;
  int PERIODOS = 8;
  cv::Mat image = cv::Mat::zeros(SIDE, SIDE, CV_32FC1);

  for (int i = 0; i < SIDE; i++) {
    for (int j = 0; j < SIDE; j++) {
      image.at<float>(i, j) = 127 * sin(2 * M_PI * PERIODOS * j / SIDE) + 128;
    }
  }

  cv::FileStorage fs("senoide-256.yml", cv::FileStorage::WRITE);
  fs << "mat" << image;
  fs.release();

  std::cout << "Arquivo senoide-256.yml gerado com sucesso!" << std::endl;
  return 0;
}