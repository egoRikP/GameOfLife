#include "engine.hpp"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <random>
#include <vector>

// для нормального розподілу рандому
std::random_device rd;
std::mt19937_64 rng{rd()};
std::uniform_real_distribution<double> dist(0.0, 1.0);

class BitMathMethod : public SimulationMethod {

    // поточне і наступне поле
    std::vector<uint8_t> current, next;

public:
    BitMathMethod(size_t width, size_t height) : SimulationMethod(width, height), current(width * height, 0), next(width * height, 0) {}

    void randomize(double fillChance) override {

        clear();
        for (size_t i = 1; i < height - 1; i++) {
            size_t offsetCurrent = i * width;
            for (size_t j = 1; j < width - 1; j++) {
                if (fillChance > dist(rng)) {
                    current[offsetCurrent + j] = 1;
                }
            }
        }
    }

    void clear() override {
        std::fill(current.begin(), current.end(), 0);
        std::fill(next.begin(), next.end(), 0);
    }

    void add(size_t i, size_t j) override {
        if (i >= 0 && i < height && j >= 0 && j < width) {
            current[i * width + j] = 1;
        }
    }

    void remove(size_t i, size_t j) override {
        if (i >= 0 && i < height && j >= 0 && j < width) {
            current[i * width + j] = 0;
        }
    }

    void toggle(size_t i, size_t j) override {
        if (i >= 0 && i < height && j >= 0 && j < width) {
            current[i * width + j] ^= 1;
        }
    }

    void nextGeneration() override {

        const uint8_t *src = current.data();
        uint8_t *dst = next.data();

        for (size_t i = 1; i < height - 1; i++) {

            size_t offsetCurrent = i * width;
            size_t offsetUp = (i - 1) * width;
            size_t offsetDown = (i + 1) * width;

            for (size_t j = 1; j < width - 1; j++) {
                int count = src[offsetUp + j - 1] + src[offsetUp + j] + src[offsetUp + j + 1] +
                            src[offsetCurrent + j - 1] + src[offsetCurrent + j + 1] +
                            src[offsetDown + j - 1] + src[offsetDown + j] + src[offsetDown + j + 1];

                dst[offsetCurrent + j] = (count == 3) | ((count == 2) & src[offsetCurrent + j]);
            }
        }

        current.swap(next);
    }

    uint8_t *getDataAsArray() override {
        return current.data();
    }
};

GameEngine::GameEngine(size_t width, size_t height) : width(width), height(height) {
    method = std::make_unique<BitMathMethod>(width, height);
}

void GameEngine::next() {
    if (method) {
        method->nextGeneration();
        generation++;
    }
}

void GameEngine::rand(double fill) {
    if (method) {
        method->randomize(fill);
        generation = 0;
    }
}

void GameEngine::step(size_t steps) {
    for (size_t i = 0; i < steps; i++) {
        if (method) {
            method->nextGeneration();
            generation++;
        }
    }
}

void GameEngine::add(size_t i, size_t j) {
    if (method) {
        method->add(i, j);
    }
}
void GameEngine::remove(size_t i, size_t j) {
    if (method) {
        method->remove(i, j);
    }
}
void GameEngine::toggle(size_t i, size_t j) {
    if (method) {
        method->toggle(i, j);
    }
}

void GameEngine::clear() {
    if (method) {
        method->clear();
        generation = 0;
    }
}

int GameEngine::getGeneration() {
    return generation;
}

pybind11::array_t<uint8_t> GameEngine::getPointerToArrayData() {
    return pybind11::array_t<uint8_t>(
        {width, height},
        method->getDataAsArray(),
        pybind11::cast(this));
}

bool GameEngine::saveToFile(const std::string &filename) {
    std::ofstream file(filename, std::ios::out | std::ios::binary);

    if (!file.is_open()) {
        std::cout << "Не вдалось відкрити файл для збереження: " << filename << std::endl;
        return false;
    }

    if (method) {
        // перші байти це буде розмір поля, file.write приймає вказівник байт і розмір
        file.write(reinterpret_cast<const char *>(&width), sizeof(width));
        file.write(reinterpret_cast<const char *>(&height), sizeof(height));

        // масив з хіпу в файл
        size_t dataSize = width * height * sizeof(uint8_t);
        file.write(reinterpret_cast<const char *>(method->getDataAsArray()), dataSize);
    }

    file.close();
    return true;
}

bool GameEngine::loadFromFile(const std::string &filename) {
    std::ifstream file(filename, std::ios::in | std::ios::binary);

    if (!file.is_open()) {
        std::cout << "Не вдалось відкрити файл для завантаження: " << filename << std::endl;
        return false;
    }

    size_t newWidth, newHeight;

    // читаємо розмір карти
    file.read(reinterpret_cast<char *>(&newWidth), sizeof(newWidth));
    file.read(reinterpret_cast<char *>(&newHeight), sizeof(newHeight));

    // чи розміри в межах
    if (file.fail() || newWidth == 0 || newHeight == 0 || newWidth > 10000) {
        std::cout << "Невдалось завантажити!" << std::endl;
        return false;
    }

    // оновлюємо розмір і дані
    width = newWidth;
    height = newHeight;
    generation = 0;

    // перестворюємо метод, unique pointer видалиться сам
    method = std::make_unique<BitMathMethod>(newWidth, newHeight);

    // дані карти записуємо по вказівнику даних пустого методу
    size_t dataSize = newWidth * newHeight * sizeof(uint8_t);
    file.read(reinterpret_cast<char *>(method->getDataAsArray()), dataSize);

    if (file.fail()) {
        std::cout << "Невдалось завантажити!" << std::endl;
        return false;
    }

    file.close();
    return true;
}