#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <ctime>
#include <iostream>
#include <numeric>
#include <opencv2/opencv.hpp>
#include <random>
#include <vector>

#define STEP 5
#define JITTER 3
#define RAIO_BASE 5

int main(int argc, char** argv) {
  if (argc < 2) {
    std::cout << "Uso: " << argv[0] << " <caminho_imagem>\n";
    return -1;
  }

  // Carrega a imagem colorida (para preservar as cores na pintura pontilhista)
  // e converte uma copia para tons de cinza para o detector de bordas de Canny
  cv::Mat image = cv::imread(argv[1], cv::IMREAD_COLOR);
  if (image.empty()) {
    std::cout << "Erro ao abrir ou encontrar a imagem: " << argv[1] << std::endl;
    return -1;
  }

  cv::Mat grayImage;
  cv::cvtColor(image, grayImage, cv::COLOR_BGR2GRAY);

  int width = image.cols;
  int height = image.rows;

  // Configura gerador aleatorio moderno
  unsigned seed = std::chrono::system_clock::now().time_since_epoch().count();
  std::default_random_engine rng(seed);
  std::srand(static_cast<unsigned>(std::time(nullptr)));

  // -------------------------------------------------------------------------
  // ETAPA 1: Imagem pontilhista basica com pontos grandes
  // -------------------------------------------------------------------------
  std::vector<int> xrange(height / STEP);
  std::vector<int> yrange(width / STEP);

  std::iota(xrange.begin(), xrange.end(), 0);
  std::iota(yrange.begin(), yrange.end(), 0);

  for (size_t i = 0; i < xrange.size(); i++) {
    xrange[i] = xrange[i] * STEP + STEP / 2;
  }
  for (size_t i = 0; i < yrange.size(); i++) {
    yrange[i] = yrange[i] * STEP + STEP / 2;
  }

  cv::Mat points(height, width, CV_8UC3, cv::Scalar(255, 255, 255));

  std::shuffle(xrange.begin(), xrange.end(), rng);
  for (int i : xrange) {
    std::shuffle(yrange.begin(), yrange.end(), rng);
    for (int j : yrange) {
      int x = i + std::rand() % (2 * JITTER) - JITTER + 1;
      int y = j + std::rand() % (2 * JITTER) - JITTER + 1;

      // Garante que as coordenadas permanecam dentro dos limites da imagem
      x = std::clamp(x, 0, height - 1);
      y = std::clamp(y, 0, width - 1);

      cv::Vec3b color = image.at<cv::Vec3b>(x, y);
      cv::circle(points, cv::Point(y, x), RAIO_BASE,
                 cv::Scalar(color[0], color[1], color[2]), cv::FILLED,
                 cv::LINE_AA);
    }
  }

  // Salva a versao basica antes do refinamento de Canny para comparacao
  cv::imwrite("pontilhismo_basico.png", points);

  // -------------------------------------------------------------------------
  // ETAPA 2: Refinamento das bordas com Canny em multiplos limiares
  // -------------------------------------------------------------------------
  // A medida que o limiar aumenta, apenas bordas mais fortes permanecem,
  // e desenhamos circulos cada vez menores sobre elas.
  std::vector<int> thresholds = {40, 80, 120, 160};
  std::vector<int> radii = {4, 3, 2, 1};

  for (size_t step = 0; step < thresholds.size(); step++) {
    int lowThresh = thresholds[step];
    int highThresh = 3 * lowThresh;
    int radius = radii[step];

    cv::Mat border;
    cv::Canny(grayImage, border, lowThresh, highThresh);

    // Coleta todas as coordenadas onde ha borda detectada
    std::vector<cv::Point> edgePoints;
    for (int i = 0; i < height; i++) {
      for (int j = 0; j < width; j++) {
        if (border.at<uchar>(i, j) == 255) {
          edgePoints.emplace_back(j, i);  // cv::Point(x=col, y=row)
        }
      }
    }

    // Embaralha os pontos de borda para manter a naturalidade da pintura
    std::shuffle(edgePoints.begin(), edgePoints.end(), rng);

    for (const auto& pt : edgePoints) {
      cv::Vec3b color = image.at<cv::Vec3b>(pt.y, pt.x);
      cv::circle(points, pt, radius, cv::Scalar(color[0], color[1], color[2]),
                 cv::FILLED, cv::LINE_AA);
    }
  }

  // Salva e exibe o resultado final
  cv::imwrite("cannypoints_resultado.png", points);

  cv::imshow("1. Original", image);
  cv::imshow("2. Pontilhismo + Canny", points);

  cv::waitKey();
  return 0;
}