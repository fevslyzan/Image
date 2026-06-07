#pragma once

#include <vector>
#include <string>
#include <fstream>
#include <iostream>

using namespace std;

// Вспомогательные структуры для чтения BMP
struct DoubleRGB {
    unsigned char r, g, b;
    DoubleRGB() : r(0), g(0), b(0) {}
    DoubleRGB(unsigned char brightness) : r(brightness), g(brightness), b(brightness) {}
    unsigned char getR() const { return r; }
    unsigned char getG() const { return g; }
    unsigned char getB() const { return b; }
    void setR(unsigned char val) { r = val; }
    void setG(unsigned char val) { g = val; }
    void setB(unsigned char val) { b = val; }
};

class PixelImage {
private:
    vector<vector<DoubleRGB>> Pixels;//хранит пиксели
    int ImageHeight, ImageWidth;
    ifstream infile;

public:
    void readImageFromBMPFile(const string& fileName);
    vector<vector<DoubleRGB>> convertRGBToDouble() const;
    unsigned short getShort();
    unsigned long getLong();
    int getHeight() const { return ImageHeight; }
    int getWidth() const { return ImageWidth; }
};

class Matrix {
private:
    int height;                         
    int width;                          

    // Матрицы для обработки
    vector<vector<double>> elements;    // Матрица яркости (0-255)
    vector<vector<double>> binaryMatrix;// Бинарная матрица (0 или 255)
    vector<vector<double>> edgeMatrix;  // Матрица границ

    // для отображения
    unsigned char* buffer;              // Текущий буфер для отображения 
    unsigned char* imageBuffer;         // Оригинальное изображение 
    unsigned char* binaryBuffer;        // Бинарное изображение 
    unsigned char* erosionBuffer;       // После эрозии 
    unsigned char* boundaryBuffer;      // Границы 

    bool displayMode;                   // Режим отображения
    int step;                           // Шаг отображения

    // Вспомогательные методы для генерации буферов (один раз при загрузке)
    void generateImageBuffer();
    void generateBinaryBuffer();
    void generateErosionBuffer();
    void generateBoundaryBuffer();

public:
    Matrix();
    Matrix(int rows, int cols);
    ~Matrix();

    void readMatrixFromBMPFile(const string& fileName);
    void convertToBinary(int threshold = 127);
    void extractBoundary();             // Взятие границы  A - эрозия(A)
    void dilation();                     // Эрозия структурным элементом 3x3

    // Метод отображения с нормализацией
    void display(int rasterPos_x, int rasterPos_y) const;

    // Геттеры 
    unsigned char* getBuffer() { return buffer; }
    unsigned char* getImageBuffer() { return imageBuffer; }
    unsigned char* getBinaryBuffer() { return binaryBuffer; }
    unsigned char* getErosionBuffer() { return erosionBuffer; }
    unsigned char* getBoundaryBuffer() { return boundaryBuffer; }

    int getHeight() const { return height; }
    int getWidth() const { return width; }

    vector<vector<double>> getElements() const { return elements; }
    vector<vector<double>> getBinaryMatrix() const { return binaryMatrix; }
    vector<vector<double>> getEdgeMatrix() const { return edgeMatrix; }

    // Переключение режимов
    void nextMode();
    int getStep() const { return step; }

    // для нормализации диапазона
    static Matrix pushGivenRangeToMinMaxRange(const Matrix& m, int minVal, int maxVal);

    // Метод для обновления текущего буфера (для поочерёдного отображения)
    void updateCurrentBuffer();
};