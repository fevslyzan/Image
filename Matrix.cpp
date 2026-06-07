//#define _CRT_SECURE_NO_WARNINGS

#include "Matrix.h"
#include <cmath>
#include "glut.h"

unsigned short PixelImage::getShort() {
    char ic;
    unsigned short ip;
    infile.get(ic); ip = ic;
    infile.get(ic); ip |= ((unsigned short)ic << 8);
    return ip;
}

unsigned long PixelImage::getLong() {
    unsigned long ip = 0;
    char ic = 0;
    unsigned char uc = ic;
    infile.get(ic); uc = ic; ip = uc;
    infile.get(ic); uc = ic; ip |= ((unsigned long)uc << 8);
    infile.get(ic); uc = ic; ip |= ((unsigned long)uc << 16);
    infile.get(ic); uc = ic; ip |= ((unsigned long)uc << 24);
    return ip;
}

void PixelImage::readImageFromBMPFile(const string& fileName) {
    infile.open(fileName.c_str(), ios::in | ios::binary);

    if (!infile) {
        cout << "can not open file " << fileName << std::endl;
        return;
    }

    char ch1, ch2;
    infile.get(ch1);
    infile.get(ch2);

    unsigned long fileSize = getLong();
    unsigned short reserved1 = getShort();
    unsigned short reserved2 = getShort();
    unsigned long offBits = getLong();
    unsigned long headerSize = getLong();
    unsigned long numCols = getLong();
    unsigned long numRows = getLong();
    unsigned short planes = getShort();
    unsigned short bitsPerPixel = getShort();
    unsigned long compression = getLong();
    unsigned long imageSize = getLong();
    unsigned long xPels = getLong();
    unsigned long yPels = getLong();
    unsigned long numLUTentries = getLong();
    unsigned long impColors = getLong();

    if (bitsPerPixel != 24) {
        cout << "not a 24-bit pixel image" << std::endl;
        infile.close();
        return;
    }

    int nBytesInRow = ((3 * numCols) / 4) * 4;
    int nPadBytes = nBytesInRow - 3 * numCols;
    ImageHeight = numRows;
    ImageWidth = numCols;

    DoubleRGB* mas = new DoubleRGB[numRows * numCols];
    if (!mas)
    {
        return;
    }
    long count = 0;
    char dum;

    for (int i = 0; i < numRows; ++i) {
        for (int j = 0; j < numCols; ++j) {
            char r, g, b;
            infile.get(b);
            infile.get(g);
            infile.get(r);
            mas[count].setR(r);
            mas[count].setG(g);
            mas[count].setB(b);
            count++;
        }
        for (int k = 0; k < nPadBytes; ++k) {
            infile >> dum;
        }
    }

    Pixels.resize(ImageHeight);
    for (int i = 0; i < ImageHeight; ++i) {
        Pixels[i].resize(ImageWidth);
    }

    for (int i = 0; i < ImageHeight; ++i) {
        for (int j = 0; j < ImageWidth; ++j) {
            Pixels[i][j] = mas[i * ImageWidth + j];
        }
    }

    delete[] mas;
    infile.close();
    return;
}

vector<vector<DoubleRGB>> PixelImage::convertRGBToDouble() const {
    vector<vector<DoubleRGB>> result(ImageHeight, vector<DoubleRGB>(ImageWidth));
    for (int i = 0; i < ImageHeight; ++i) {
        for (int j = 0; j < ImageWidth; ++j) {
            result[i][j] = Pixels[i][j];
        }
    }
    return result;
}

Matrix::Matrix() : height(0), width(0), displayMode(true), step(0) {
    buffer = nullptr;
    imageBuffer = nullptr;
    binaryBuffer = nullptr;
    erosionBuffer = nullptr;
    boundaryBuffer = nullptr;
}

Matrix::Matrix(int rows, int cols) : height(rows), width(cols), step(0) {
    buffer = nullptr; //пустой указатель
    imageBuffer = nullptr;
    binaryBuffer = nullptr;
    erosionBuffer = nullptr;
    boundaryBuffer = nullptr;

    // Создаём матрицы нужного размера
    elements.resize(height, vector<double>(width, 0.0));
    binaryMatrix.resize(height, vector<double>(width, 0.0));
    edgeMatrix.resize(height, vector<double>(width, 0.0));
}

Matrix::~Matrix() {
    delete[] buffer;
    delete[] imageBuffer;
    delete[] binaryBuffer;
    delete[] erosionBuffer;
    delete[] boundaryBuffer;
}

void Matrix::readMatrixFromBMPFile(const string& fileName) {
    PixelImage i;
    i.readImageFromBMPFile(fileName);//чтение файла
    //получаем пиксели
    vector<vector<DoubleRGB>> mrgb = i.convertRGBToDouble();

    int mHeight = (int)mrgb.size();
    int mWidth = (int)mrgb[0].size();

    height = mHeight;
    width = mWidth;
    //заполняем матрицу
    elements.resize(mHeight, vector<double>(mWidth));

    for (int i = 0; i < mHeight; i++) {
        for (int j = 0; j < mWidth; j++) {
            elements[i][j] = (double)mrgb[i][j].getR();
        }
    }

    binaryMatrix.resize(mHeight, vector<double>(mWidth, 0));
    edgeMatrix.resize(mHeight, vector<double>(mWidth, 0));

    // Генерируем буферы
    convertToBinary(127);
    extractBoundary();
    generateImageBuffer();
    generateBinaryBuffer();
    generateErosionBuffer();
    generateBoundaryBuffer();
}



void Matrix::convertToBinary(int threshold) {
    binaryMatrix.resize(height, vector<double>(width));

    for (int i = 0; i < height; i++) {
        for (int j = 0; j < width; j++) {
            if (elements[i][j] > threshold) {//порог 127
                binaryMatrix[i][j] = 255.0;//белый
            }
            else {
                binaryMatrix[i][j] = 0.0;//чёрный
            }
        }
    }
}

void Matrix::dilation() {
    // Эрозия структурным элементом 3x3 из единиц
    vector<vector<double>> result(height, vector<double>(width, 0.0));

    for (int i = 1; i < height - 1; i++) {
        for (int j = 1; j < width - 1; j++) {
            // Проверяем, что все 9 пикселей в окне 3x3 равны 255
            bool allWhite = true;
            for (int di = -1; di <= 1 && allWhite; di++) {
                for (int dj = -1; dj <= 1; dj++) {
                    if (binaryMatrix[i + di][j + dj] == 255.0) {
                        allWhite = true; //хотя бы один чёрный - весь квадрат стирается
                        break;
                    }
                }
            }
            //если это так, то пиксель остается белым
            result[i][j] = allWhite ? 255.0 : 0.0;
        }
    }
    //граничные пиксели удаляются
    binaryMatrix = result;
}

void Matrix::extractBoundary() {//взятие границы
    // Сначала получаем бинарную матрицу 
    if (binaryMatrix.empty() || binaryMatrix[0].empty()) {
        convertToBinary(127);
    }

    // Копируем бинарную матрицу во временную
    vector<vector<double>> temp = binaryMatrix;
    
    // Сначала применяем эрозию
    vector<vector<double>> eroded = binaryMatrix;

    // Эрозия структурным элементом 3x3
    for (int i = 1; i < height - 1; i++) {
        for (int j = 1; j < width - 1; j++) {
            bool allWhite = true;
            for (int di = -1; di <= 1 && allWhite; di++) {
                for (int dj = -1; dj <= 1; dj++) {
                    if (binaryMatrix[i + di][j + dj] != 255.0) {
                        allWhite = false;
                        break;
                    }
                }
            }
            eroded[i][j] = allWhite ? 255.0 : 0.0;
        }
    }

    // Граница = исходная бинарная матрица минус эрозированная
    for (int i = 0; i < height; i++) {
        for (int j = 0; j < width; j++) {
            //то что было белым стало чёрным
            if (binaryMatrix[i][j] == 255.0 && eroded[i][j] == 0.0) {
                edgeMatrix[i][j] = 255.0;//остаются только контуры
            }
            else {
                edgeMatrix[i][j] = 0.0;
            }
        }
    }
}

Matrix Matrix::pushGivenRangeToMinMaxRange(const Matrix& m, int minVal, int maxVal) {
    Matrix result;
    result.height = m.height;
    result.width = m.width;
    result.elements.resize(result.height, vector<double>(result.width));

    // Находим min и max в матрице
    double minElem = m.elements[0][0];
    double maxElem = m.elements[0][0];

    for (int i = 0; i < m.height; i++) {
        for (int j = 0; j < m.width; j++) {
            if (m.elements[i][j] < minElem) minElem = m.elements[i][j];
            if (m.elements[i][j] > maxElem) maxElem = m.elements[i][j];
        }
    }

    // Нормализуем в диапазон [minVal, maxVal]
    if (maxElem > minElem) {
        for (int i = 0; i < m.height; i++) {
            for (int j = 0; j < m.width; j++) {
                result.elements[i][j] = minVal + (m.elements[i][j] - minElem) * (maxVal - minVal) / (maxElem - minElem);
            }
        }
    }
    else {
        result.elements = m.elements;
    }

    return result;
}

void Matrix::display(int rasterPos_x, int rasterPos_y) const {
    const vector<vector<double>>* sourceMatrix = nullptr;

    switch (step) {
    case 0:  // Рис. A - исходное полутоновое изображение
        sourceMatrix = &elements;
        break;
    case 1:  // Рис. B - бинарное изображение
        sourceMatrix = &binaryMatrix;
        break;
    case 2:  // Рис. C - границы
        sourceMatrix = &edgeMatrix;
        break;
    default:
        sourceMatrix = &elements;
        break;
    }

    // Нормализуем значения в диапазон 0-255 для отображения
    Matrix m;
    m.height = height;
    m.width = width;
    m.elements = *sourceMatrix;

    Matrix normalized = pushGivenRangeToMinMaxRange(m, 0, 255);

    // Преобразуем в RGB для отображения
    unsigned char* pixels = new unsigned char[height * width * 3];

    for (int i = 0; i < height; i++) {
        for (int j = 0; j < width; j++) {
            unsigned char brightness = (unsigned char)normalized.elements[i][j];
            int idx = (i * width + j) * 3;
            pixels[idx] = brightness;     // R
            pixels[idx + 1] = brightness; // G
            pixels[idx + 2] = brightness; // B
        }
    }
     glRasterPos2i(rasterPos_x, rasterPos_y);
     glDrawPixels(width, height, GL_RGB, GL_UNSIGNED_BYTE, pixels);
     delete[] pixels;
}

void Matrix::nextMode() {
    step = (step + 1) % 3;

    // При переходе к шагу 1 обновляем бинарную матрицу
    if (step == 1) {
        convertToBinary(127);
    }
    // При переходе к шагу 2 вычисляем границы
    else if (step == 2) {
        convertToBinary(127);
        extractBoundary();
    }
}

void Matrix::generateImageBuffer() { //генерируется один раз при загрузке
    if (imageBuffer != nullptr) {
        delete[] imageBuffer;
    }

    imageBuffer = new unsigned char[height * width * 3];

    for (int i = 0; i < height; i++) {
        for (int j = 0; j < width; j++) {
            unsigned char brightness = (unsigned char)elements[i][j];
            int idx = (i * width + j) * 3;
            imageBuffer[idx] = brightness;     // R
            imageBuffer[idx + 1] = brightness; // G
            imageBuffer[idx + 2] = brightness; // B
        }
    }
}

void Matrix::generateBinaryBuffer() {
    if (binaryBuffer != nullptr) {
        delete[] binaryBuffer;
    }

    // Убедимся, что бинарная матрица существует
    if (binaryMatrix.empty() || binaryMatrix[0].empty()) {
        convertToBinary(127);
    }

    binaryBuffer = new unsigned char[height * width * 3];

    for (int i = 0; i < height; i++) {
        for (int j = 0; j < width; j++) {
            unsigned char brightness = (unsigned char)binaryMatrix[i][j];
            int idx = (i * width + j) * 3;
            binaryBuffer[idx] = brightness;     // R
            binaryBuffer[idx + 1] = brightness; // G
            binaryBuffer[idx + 2] = brightness; // B , читает три байта и рисует белый пиксель
        }
    }
}

void Matrix::generateErosionBuffer() {
    if (erosionBuffer != nullptr) {
        delete[] erosionBuffer;
    }

    // Убедимся, что бинарная матрица существует
    if (binaryMatrix.empty() || binaryMatrix[0].empty()) {
        convertToBinary(127);
    }

    // Применяем эрозию
    vector<vector<double>> eroded = binaryMatrix;

    for (int i = 1; i < height - 1; i++) {
        for (int j = 1; j < width - 1; j++) {
            bool allWhite = true;
            for (int di = -1; di <= 1; di++) {
                for (int dj = -1; dj <= 1; dj++) {
                    if (binaryMatrix[i + di][j + dj] != 255.0) {
                        allWhite = false;
                        break;
                    }
                }
                if (!allWhite) break;
            }
            eroded[i][j] = allWhite ? 255.0 : 0.0;
        }
    }

    erosionBuffer = new unsigned char[height * width * 3];

    for (int i = 0; i < height; i++) {
        for (int j = 0; j < width; j++) {
            unsigned char brightness = (unsigned char)eroded[i][j];
            int idx = (i * width + j) * 3;
            erosionBuffer[idx] = brightness;     // R
            erosionBuffer[idx + 1] = brightness; // G
            erosionBuffer[idx + 2] = brightness; // B
        }
    }
}

void Matrix::generateBoundaryBuffer() {
    if (boundaryBuffer != nullptr) {
        delete[] boundaryBuffer;
    }

    // Убедимся, что бинарная матрица существует
    if (binaryMatrix.empty() || binaryMatrix[0].empty()) {
        convertToBinary(127);
    }

    // Вычисляем эрозию для границы
    vector<vector<double>> eroded = binaryMatrix;

    for (int i = 1; i < height - 1; i++) {
        for (int j = 1; j < width - 1; j++) {
            bool allWhite = true;
            for (int di = -1; di <= 1; di++) {
                for (int dj = -1; dj <= 1; dj++) {
                    if (binaryMatrix[i + di][j + dj] != 255.0) {
                        allWhite = false;
                        break;
                    }
                }
                if (!allWhite) break;
            }
            eroded[i][j] = allWhite ? 255.0 : 0.0;
        }
    }

    boundaryBuffer = new unsigned char[height * width * 3];

    for (int i = 0; i < height; i++) {
        for (int j = 0; j < width; j++) {
            unsigned char brightness;
            // Граница: белый если в бинарной матрице 255, а в эродированной 0
            if (binaryMatrix[i][j] == 255.0 && eroded[i][j] == 0.0) {
                brightness = 255;
            }
            else {
                brightness = 0;
            }
            int idx = (i * width + j) * 3;
            boundaryBuffer[idx] = brightness;     // R
            boundaryBuffer[idx + 1] = brightness; // G
            boundaryBuffer[idx + 2] = brightness; // B
        }
    }
}

void Matrix::updateCurrentBuffer() {
    if (buffer == nullptr) {
        buffer = new unsigned char[height * width * 3];
    }

    const vector<vector<double>>* sourceMatrix = nullptr;

    switch (step) {
    case 0:
        sourceMatrix = &elements;
        break;
    case 1:
        sourceMatrix = &binaryMatrix;
        break;
    case 2:
        sourceMatrix = &edgeMatrix;
        break;
    default:
        sourceMatrix = &elements;
        break;
    }

    for (int i = 0; i < height; i++) {
        for (int j = 0; j < width; j++) {
            unsigned char brightness = (unsigned char)(*sourceMatrix)[i][j];
            int idx = (i * width + j) * 3;
            buffer[idx] = brightness;
            buffer[idx + 1] = brightness;
            buffer[idx + 2] = brightness;
        }
    }
}