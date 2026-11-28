#include <chrono>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <opencv2/opencv.hpp>
#include <sstream>

int main(int argc, char** argv) {
  int nClusters = 8;
  int nRodadas = 1;  // Apenas 1 tentativa por chamada do kmeans
  int totalExecucoes = 10;

  if (argc != 2) {
    std::cout << "Uso: " << argv[0] << " <imagem_entrada>\n";
    return EXIT_FAILURE;
  }

  cv::Mat img = cv::imread(argv[1], cv::IMREAD_COLOR);
  if (img.empty()) {
    std::cout << "Erro ao abrir a imagem: " << argv[1] << std::endl;
    return EXIT_FAILURE;
  }

  // Monta a matriz de amostras (cada linha eh um pixel com 3 canais BGR)
  cv::Mat samples(img.rows * img.cols, 3, CV_32F);
  for (int y = 0; y < img.rows; y++) {
    for (int x = 0; x < img.cols; x++) {
      for (int z = 0; z < 3; z++) {
        samples.at<float>(y + x * img.rows, z) = img.at<cv::Vec3b>(y, x)[z];
      }
    }
  }

  for (int i = 1; i <= totalExecucoes; i++) {
    // Atualiza a semente do gerador aleatorio interno do OpenCV a cada rodada
    cv::theRNG().state =
        std::chrono::high_resolution_clock::now().time_since_epoch().count() +
        i * 1000;

    cv::Mat rotulos, centros;

    // Executa o K-Means com nRodadas = 1 e inicializacao puramente aleatoria
    double compacidade = cv::kmeans(
        samples, nClusters, rotulos,
        cv::TermCriteria(cv::TermCriteria::EPS | cv::TermCriteria::COUNT, 10000,
                         0.0001),
        nRodadas, cv::KMEANS_RANDOM_CENTERS, centros);

    cv::Mat rotulada(img.size(), img.type());
    for (int y = 0; y < img.rows; y++) {
      for (int x = 0; x < img.cols; x++) {
        int indice = rotulos.at<int>(y + x * img.rows, 0);
        rotulada.at<cv::Vec3b>(y, x)[0] =
            static_cast<uchar>(centros.at<float>(indice, 0));
        rotulada.at<cv::Vec3b>(y, x)[1] =
            static_cast<uchar>(centros.at<float>(indice, 1));
        rotulada.at<cv::Vec3b>(y, x)[2] =
            static_cast<uchar>(centros.at<float>(indice, 2));
      }
    }

    // Salva cada rodada em um arquivo separado
    std::ostringstream filename;
    filename << "kmeans_rodada_" << std::setw(2) << std::setfill('0') << i
             << ".png";
    cv::imwrite(filename.str(), rotulada);

    std::cout << "Rodada " << std::setw(2) << i
              << " concluida | Compacidade: " << compacidade
              << " | Salva em: " << filename.str() << std::endl;
  }

  return EXIT_SUCCESS;
}