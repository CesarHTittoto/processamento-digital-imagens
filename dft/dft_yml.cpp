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
    std::cout << "Uso: " << argv[0] << " <caminho_arquivo_yml>" << std::endl;
    return EXIT_FAILURE;
  }

  // Abre o arquivo YAML via FileStorage
  cv::FileStorage fs(argv[1], cv::FileStorage::READ);
  if (!fs.isOpened()) {
    std::cout << "Erro abrindo arquivo YAML: " << argv[1] << std::endl;
    return EXIT_FAILURE;
  }

  // Lê a matriz em ponto flutuante armazenada na chave "mat"
  fs["mat"] >> image;
  fs.release();

  if (image.empty()) {
    std::cout << "Matriz vazia ou chave 'mat' nao encontrada no YAML." << std::endl;
    return EXIT_FAILURE;
  }

  int dft_M = cv::getOptimalDFTSize(image.rows);
  int dft_N = cv::getOptimalDFTSize(image.cols);
  cv::copyMakeBorder(image, padded, 0, dft_M - image.rows, 0,
                     dft_N - image.cols, cv::BORDER_CONSTANT,
                     cv::Scalar::all(0));

  // Garante que o plano real seja CV_32F
  cv::Mat realPlane;
  padded.convertTo(realPlane, CV_32F);
  planos.push_back(realPlane);
  planos.push_back(cv::Mat::zeros(padded.size(), CV_32F));

  cv::merge(planos, complexImage);

  cv::dft(complexImage, complexImage);
  swapQuadrants(complexImage);

  cv::split(complexImage, planos);

  cv::Mat magn, fase;
  cv::magnitude(planos[0], planos[1], magn);
  magn += cv::Scalar::all(1);
  cv::log(magn, magn);
  cv::normalize(magn, magn, 0, 1, cv::NORM_MINMAX);

  // Normaliza a imagem original apenas para exibicao na tela (pois tem valores negativos/flutuantes)
  cv::Mat image_display, magn_out;
  cv::normalize(image, image_display, 0, 1, cv::NORM_MINMAX);
  magn.convertTo(magn_out, CV_8U, 255.0);
  cv::imwrite("espectro_magnitude_yml.png", magn_out);

  cv::imshow("Imagem (YAML)", image_display);
  cv::imshow("Espectro de magnitude (YAML)", magn);

  cv::waitKey();
  return EXIT_SUCCESS;
}