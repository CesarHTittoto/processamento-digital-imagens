#include <cmath>
#include <iostream>
#include <opencv2/opencv.hpp>
#include <vector>

// Variaveis globais para os sliders (trackbars)
int gammaL_slider = 25;   // gamma_L = 0.25 (faixa 0.00 a 1.00)
int gammaH_slider = 200;  // gamma_H = 2.00 (faixa 1.00 a 5.00)
int c_slider = 10;        // c = 1.0        (faixa 0.1 a 10.0)
int d0_slider = 30;       // D0 = 30       (faixa 1 a 200)

cv::Mat image, padded, complexImage, result;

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

void makeHomomorphicFilter(const cv::Mat& img, cv::Mat& filter, float gammaL,
                           float gammaH, float c, float d0) {
  cv::Mat_<float> filter2D(img.rows, img.cols);
  int centerX = img.cols / 2;
  int centerY = img.rows / 2;

  // Evita divisao por zero caso D0 seja 0
  float d0_sq = (d0 > 0.0f) ? (d0 * d0) : 1.0f;

  for (int i = 0; i < img.rows; i++) {
    for (int j = 0; j < img.cols; j++) {
      float d_sq = std::pow(i - centerY, 2) + std::pow(j - centerX, 2);
      float exponent = -c * (d_sq / d0_sq);
      filter2D.at<float>(i, j) =
          (gammaH - gammaL) * (1.0f - std::exp(exponent)) + gammaL;
    }
  }

  cv::Mat planes[] = {cv::Mat_<float>(filter2D),
                      cv::Mat::zeros(filter2D.size(), CV_32F)};
  cv::merge(planes, 2, filter);
}

void applyFilter(int, void*) {
  float gammaL = gammaL_slider / 100.0f;
  float gammaH = gammaH_slider / 100.0f;
  float c = std::max(0.1f, c_slider / 10.0f);
  float d0 = std::max(1.0f, static_cast<float>(d0_slider));

  // Cria e aplica o filtro homomorfico no dominio da frequencia
  cv::Mat filter, filteredSpectrum;
  makeHomomorphicFilter(complexImage, filter, gammaL, gammaH, c, d0);
  cv::mulSpectrums(complexImage, filter, filteredSpectrum, 0);

  // Calcula a DFT inversa
  swapQuadrants(filteredSpectrum);
  cv::idft(filteredSpectrum, filteredSpectrum,
           cv::DFT_SCALE | cv::DFT_REAL_OUTPUT);

  // Recorta para o tamanho original (ROI)
  cv::Rect roi(0, 0, image.cols, image.rows);
  cv::Mat logResult = filteredSpectrum(roi);

  // Aplica a exponencial (inversa do logaritmo) e subtrai 1.0
  cv::exp(logResult, result);
  result -= 1.0f;

  // Normaliza para [0, 1] para exibicao
  cv::normalize(result, result, 0, 1, cv::NORM_MINMAX);

  cv::imshow("Filtro Homomorfico", result);
}

int main(int argc, char** argv) {
  if (argc < 2) {
    std::cout << "Uso: " << argv[0] << " <caminho_imagem>" << std::endl;
    return EXIT_FAILURE;
  }

  image = cv::imread(argv[1], cv::IMREAD_GRAYSCALE);
  if (image.empty()) {
    std::cout << "Erro abrindo imagem: " << argv[1] << std::endl;
    return EXIT_FAILURE;
  }

  // Expande a imagem para o tamanho otimo da DFT
  int dft_M = cv::getOptimalDFTSize(image.rows);
  int dft_N = cv::getOptimalDFTSize(image.cols);
  cv::copyMakeBorder(image, padded, 0, dft_M - image.rows, 0,
                     dft_N - image.cols, cv::BORDER_CONSTANT,
                     cv::Scalar::all(0));

  // Converte para float e aplica ln(1 + I) para evitar ln(0)
  cv::Mat floatImage;
  padded.convertTo(floatImage, CV_32F);
  floatImage += 1.0f;
  cv::log(floatImage, floatImage);

  // Prepara a matriz complexa e calcula a DFT (feita apenas uma vez)
  std::vector<cv::Mat> planos;
  planos.push_back(floatImage);
  planos.push_back(cv::Mat::zeros(padded.size(), CV_32F));
  cv::merge(planos, complexImage);

  cv::dft(complexImage, complexImage);
  swapQuadrants(complexImage);

  // Cria janelas e trackbars para ajuste interativo
  cv::imshow("Original (Mal Iluminada)", image);
  cv::namedWindow("Filtro Homomorfico", cv::WINDOW_AUTOSIZE);

  cv::createTrackbar("Gamma L (x100)", "Filtro Homomorfico", &gammaL_slider,
                     100, applyFilter);
  cv::createTrackbar("Gamma H (x100)", "Filtro Homomorfico", &gammaH_slider,
                     500, applyFilter);
  cv::createTrackbar("c (x10)", "Filtro Homomorfico", &c_slider, 100,
                     applyFilter);
  cv::createTrackbar("D0 (Corte)", "Filtro Homomorfico", &d0_slider, 200,
                     applyFilter);

  // Executa a primeira filtragem com os valores iniciais
  applyFilter(0, nullptr);

  std::cout << "Ajuste os sliders na janela.\n"
            << "Pressione 's' para salvar o resultado e imprimir os parametros.\n"
            << "Pressione 'ESC' para sair.\n";

  while (true) {
    char key = static_cast<char>(cv::waitKey(0));
    if (key == 27) {  // ESC
      break;
    } else if (key == 's' || key == 'S') {
      cv::Mat out;
      result.convertTo(out, CV_8U, 255.0);
      cv::imwrite("homomorphic-result.png", out);
      std::cout << "\nImagem salva como 'homomorphic-result.png'!\n"
                << "Parametros utilizados:\n"
                << "  gamma_L = " << (gammaL_slider / 100.0f) << "\n"
                << "  gamma_H = " << (gammaH_slider / 100.0f) << "\n"
                << "  c       = " << (c_slider / 10.0f) << "\n"
                << "  D0      = " << d0_slider << "\n";
    }
  }

  return EXIT_SUCCESS;
}