#include <iostream>
#include <opencv2/opencv.hpp>

int main(int argc, char** argv) {
  if (argc < 2) {
    std::cout << "Uso: " << argv[0] << " <caminho_imagem>\n";
    return -1;
  }

  cv::Mat image = cv::imread(argv[1], cv::IMREAD_GRAYSCALE);
  if (image.empty()) {
    std::cout << "Imagem nao carregou corretamente\n";
    return -1;
  }

  // 1. Limiarizacao de Otsu direta (sem correcao) para comparacao
  cv::Mat otsuDireto;
  cv::threshold(image, otsuDireto, 0, 255, cv::THRESH_BINARY | cv::THRESH_OTSU);

  // 2. Estimativa da iluminacao de fundo usando filtro Gaussiano de kernel grande
  // O tamanho do kernel (121x121) deve ser impar e maior que o tamanho dos objetos
  cv::Mat fundoGaussiano;
  cv::GaussianBlur(image, fundoGaussiano, cv::Size(121, 121), 0);

  // 3. Correcao da iluminacao por divisao (I_corrigida = (I / G) * 255)
  cv::Mat imgFloat, fundoFloat, corrigidaFloat, imgCorrigida;
  image.convertTo(imgFloat, CV_32F);
  fundoGaussiano.convertTo(fundoFloat, CV_32F);

  // Evita divisao por zero somando um epsilon pequeno
  cv::divide(imgFloat, fundoFloat + 1e-5f, corrigidaFloat, 255.0);

  // Converte de volta para 8 bits (0 a 255), saturando valores acima de 255
  corrigidaFloat.convertTo(imgCorrigida, CV_8U);

  // 4. Aplica o metodo de Otsu na imagem com iluminacao homogeneizada
  cv::Mat otsuCorrigido;
  cv::threshold(imgCorrigida, otsuCorrigido, 0, 255,
                cv::THRESH_BINARY | cv::THRESH_OTSU);

  // Salva os resultados para documentacao no relatorio
  cv::imwrite("otsu_direto.png", otsuDireto);
  cv::imwrite("fundo_gaussiano.png", fundoGaussiano);
  cv::imwrite("iluminacao_corrigida.png", imgCorrigida);
  cv::imwrite("otsu_corrigido.png", otsuCorrigido);

  // Exibe as janelas
  cv::imshow("1. Original", image);
  cv::imshow("2. Otsu Direto (Falha)", otsuDireto);
  cv::imshow("3. Fundo Estimado (Gaussiano)", fundoGaussiano);
  cv::imshow("4. Iluminacao Corrigida", imgCorrigida);
  cv::imshow("5. Otsu Corrigido (Sucesso)", otsuCorrigido);

  cv::waitKey();
  return 0;
}