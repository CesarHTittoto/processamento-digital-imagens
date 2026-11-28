#include <iostream>
#include <opencv2/opencv.hpp>
#include <vector>

void swapQuadrants(cv::Mat& image) {
  cv::Mat tmp, A, B, C, D;

  image = image(cv::Rect(0, 0, image.cols & -2, image.rows & -2));

  int centerX = image.cols / 2;
  int centerY = image.rows / 2;

  A = image(cv::Rect(0, 0, centerX, centerY));
  B = image(cv::Rect(centerX, 0, centerX, centerY));
  C = image(cv::Rect(0, centerY, centerX, centerY));
  D = image(cv::Rect(centerX, centerY, centerX, centerY));

  A.copyTo(tmp);
  D.copyTo(A);
  tmp.copyTo(D);

  C.copyTo(tmp);
  B.copyTo(C);
  tmp.copyTo(B);
}

int main(int argc, char** argv) {
  cv::Mat image, padded, complexImage;
  std::vector<cv::Mat> planos;

  if (argc < 2) {
    std::cout << "Uso: " << argv[0] << " <caminho_imagem>" << std::endl;
    return EXIT_FAILURE;
  }

  image = cv::imread(argv[1], cv::IMREAD_GRAYSCALE);
  if (image.empty()) {
    std::cout << "Erro abrindo imagem " << argv[1] << std::endl;
    return EXIT_FAILURE;
  }

  int dft_M = cv::getOptimalDFTSize(image.rows);
  int dft_N = cv::getOptimalDFTSize(image.cols);
  cv::copyMakeBorder(image, padded, 0, dft_M - image.rows, 0,
                     dft_N - image.cols, cv::BORDER_CONSTANT,
                     cv::Scalar::all(0));

  planos.push_back(cv::Mat_<float>(padded));
  planos.push_back(cv::Mat::zeros(padded.size(), CV_32F));

  cv::merge(planos, complexImage);

  cv::dft(complexImage, complexImage);
  swapQuadrants(complexImage);

  cv::split(complexImage, planos);

  cv::Mat magn, fase;
  cv::cartToPolar(planos[0], planos[1], magn, fase, false);
  cv::normalize(fase, fase, 0, 1, cv::NORM_MINMAX);

  cv::magnitude(planos[0], planos[1], magn);
  magn += cv::Scalar::all(1);
  cv::log(magn, magn);
  cv::normalize(magn, magn, 0, 1, cv::NORM_MINMAX);

  // Salva as imagens convertendo de [0, 1] float para [0, 255] uint8
  cv::Mat magn_out, fase_out;
  magn.convertTo(magn_out, CV_8U, 255.0);
  fase.convertTo(fase_out, CV_8U, 255.0);
  cv::imwrite("espectro_magnitude_png.png", magn_out);
  cv::imwrite("espectro_fase_png.png", fase_out);

  cv::imshow("Imagem", image);
  cv::imshow("Espectro de magnitude (PNG)", magn);
  cv::imshow("Espectro de fase (PNG)", fase);

  cv::waitKey();
  return EXIT_SUCCESS;
}