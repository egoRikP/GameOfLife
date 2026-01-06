// g++ bench.cpp -o bench -O3 ; ./bench

#include <chrono>
#include <iostream>
#include <random>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

struct pair_hash {
    inline size_t operator()(const std::pair<int, int> &v) const {
        return v.first * 31 + v.second;
    }
};

// для рандому
std::random_device rd;
std::mt19937_64 rng{rd()};
std::uniform_real_distribution<double> unif(0.0, 1.0);

class Method {
protected:
    int width;
    int height;
    int size;

public:
    Method(int width, int height) : width(width), height(height), size(width * height) {}
    virtual void randomize(double fill) = 0;
    virtual void nextGeneration() = 0;

    virtual void setCell(int x, int y, bool alive) = 0;
    virtual bool isAlive(int x, int y) = 0;

    virtual std::string getName() = 0;
    virtual ~Method() {}
};

class Array2D : public Method {
    std::vector<std::vector<uint8_t>> current, next;

public:
    Array2D(int width, int height) : Method(width, height),
                                     current(height, std::vector<uint8_t>(width, 0)),
                                     next(height, std::vector<uint8_t>(width, 0)) {}

    void randomize(double fill) override {
        for (auto &row : current) {
            std::fill(row.begin(), row.end(), 0);
        }

        for (int y = 1; y < height - 1; y++) {
            for (int x = 1; x < width - 1; x++) {
                if (fill > unif(rng)) {
                    current[y][x] = 1;
                }
            }
        }
    }

    void setCell(int x, int y, bool alive) override {
        current[y][x] = alive;
    }

    bool isAlive(int x, int y) override {
        return current[y][x];
    }

    void nextGeneration() override {
        for (int i = 1; i < height - 1; i++) {
            for (int j = 1; j < width - 1; j++) {
                int count =
                    current[i - 1][j - 1] + current[i - 1][j] +
                    current[i - 1][j + 1] + current[i][j - 1] +
                    current[i][j + 1] + current[i + 1][j - 1] +
                    current[i + 1][j] + current[i + 1][j + 1];

                next[i][j] = count == 3 || (count == 2 && current[i][j]);
            }
        }
        current.swap(next);
    }

    std::string getName() override {
        return "Array2D";
    }
};

class Array1D : public Method {
    std::vector<uint8_t> current, next;

public:
    Array1D(int w, int h) : Method(w, h), current(w * h, 0), next(w * h, 0) {}

    void randomize(double fill) override {
        for (int i = 0; i < size; i++) {
            if (fill > unif(rng)) {
                current[i] = 1;
            } else {
                current[i] = 0;
            }
        }
    }

    void setCell(int x, int y, bool alive) override {
        current[y * width + x] = alive;
    }

    bool isAlive(int x, int y) override {
        return current[y * width + x];
    }

    void nextGeneration() override {
        for (int i = 1; i < height - 1; i++) {
            int offsetCurrent = i * width;
            int offsetUp = (i - 1) * width;
            int offsetDown = (i + 1) * width;
            for (int j = 1; j < width - 1; j++) {
                uint8_t count = current[offsetUp + j - 1] + current[offsetUp + j] + current[offsetUp + j + 1] +
                                current[offsetCurrent + j - 1] + current[offsetCurrent + j + 1] +
                                current[offsetDown + j - 1] + current[offsetDown + j] + current[offsetDown + j + 1];
                next[offsetCurrent + j] = (count == 3 || (count == 2 && current[offsetCurrent + j]));
            }
        }
        current.swap(next);
    }

    std::string getName() override {
        return "Array1D";
    }
};

class Array1DWithLookupTable : public Method {
    std::vector<uint8_t> current, next;
    uint8_t lookup[2][9] = {};

public:
    Array1DWithLookupTable(int w, int h) : Method(w, h), current(w * h, 0), next(w * h, 0) {
        for (int state = 0; state < 2; state++) {
            for (int neighbors = 0; neighbors < 9; neighbors++) {
                lookup[state][neighbors] = (neighbors == 3 || (neighbors == 2 && state == 1));
            }
        }
    }

    void randomize(double fill) override {
        for (int i = 0; i < size; i++) {
            if (fill > unif(rng)) {
                current[i] = 1;
            } else {
                current[i] = 0;
            }
        }
    }

    void setCell(int x, int y, bool alive) override {
        current[y * width + x] = alive;
    }

    bool isAlive(int x, int y) override {
        return current[y * width + x];
    }

    void nextGeneration() override {

        for (int i = 1; i < height - 1; i++) {

            int offsetCurrent = i * width;
            int offsetUp = (i - 1) * width;
            int offsetDown = (i + 1) * width;

            for (int j = 1; j < width - 1; j++) {

                uint8_t count = current[offsetUp + j - 1] + current[offsetUp + j] + current[offsetUp + j + 1] +
                                current[offsetCurrent + j - 1] + current[offsetCurrent + j + 1] +
                                current[offsetDown + j - 1] + current[offsetDown + j] + current[offsetDown + j + 1];

                next[offsetCurrent + j] = lookup[current[offsetCurrent + j]][count];
            }
        }

        current.swap(next);
    }

    std::string getName() override {
        return "Array1DWithLookupTable";
    }
};

class BitMathMethod : public Method {
private:
    std::vector<uint8_t> current, next;

public:
    BitMathMethod(size_t w, size_t h) : Method(w, h), current(w * h, 0), next(w * h, 0) {}

    void randomize(double fill) override {

        std::fill(current.begin(), current.end(), 0);
        std::fill(next.begin(), next.end(), 0);

        for (int i = 0; i < size; i++) {
            if (fill > unif(rng)) {
                current[i] = 1;
            }
        }
    }

    void setCell(int x, int y, bool alive) override {
        current[y * width + x] = alive;
    }

    bool isAlive(int x, int y) override {
        return current[y * width + x];
    }

    void nextGeneration() override {

        const uint8_t *src = current.data();
        uint8_t *dst = next.data();

        size_t w = width;
        size_t h = height;

        for (size_t y = 1; y < h - 1; ++y) {

            size_t offset_self = y * w;
            size_t offset_up = (y - 1) * w;
            size_t offset_down = (y + 1) * w;
            for (size_t x = 1; x < w - 1; ++x) {

                int count =
                    src[offset_up + x - 1] + src[offset_up + x] + src[offset_up + x + 1] +
                    src[offset_self + x - 1] + src[offset_self + x + 1] +
                    src[offset_down + x - 1] + src[offset_down + x] + src[offset_down + x + 1];

                dst[offset_self + x] = (count == 3) | ((count == 2) & src[offset_self + x]);
            }
        }

        current.swap(next);
    }

    std::string getName() override { return "Optimized ArrayMethod"; }
};

class SparseUnorderedSet : public Method {
    // лише живі клітини
    std::unordered_set<std::pair<int, int>, pair_hash> aliveCells;

public:
    SparseUnorderedSet(int w, int h) : Method(w, h) {}

    void randomize(double fill) override {
        aliveCells.clear();
        for (int y = 1; y < height - 1; y++) {
            for (int x = 1; x < width - 1; x++) {
                if (fill > unif(rng)) {
                    aliveCells.insert({x, y});
                }
            }
        }
    }

    void setCell(int x, int y, bool alive) override {
        if (alive == true) {
            aliveCells.insert(std::make_pair(x, y));
        } else {
            aliveCells.erase(std::make_pair(x, y));
        }
    }

    bool isAlive(int x, int y) override {
        return aliveCells.count(std::make_pair(x, y));
    }

    void nextGeneration() override {
        // Карта для підрахунку сусідів навколо живих клітин
        // ключ - координати, значення - кількість живих сусідів
        std::unordered_map<std::pair<int, int>, int, pair_hash> neighborsCount;

        // для кожної живої клітини додаємо +1 до лічильника всіх її 8 сусідів
        for (const auto &cell : aliveCells) {
            for (int dy = -1; dy <= 1; dy++) {
                for (int dx = -1; dx <= 1; dx++) {
                    if (dx == 0 && dy == 0) {
                        continue;
                    }
                    neighborsCount[{cell.first + dx, cell.second + dy}]++;
                }
            }
        }

        std::unordered_set<std::pair<int, int>, pair_hash> nextAlive;

        // перевіряємо тільки ті клітини, які мають хоча б одного живого сусіда
        for (const auto &entry : neighborsCount) {
            int count = entry.second;
            std::pair<int, int> pos = entry.first;

            if (count == 3) {
                nextAlive.insert(pos);
            } else if (count == 2 && aliveCells.count(pos)) {
                nextAlive.insert(pos);
            }
        }

        aliveCells = std::move(nextAlive);
    }

    std::string getName() override {
        return "SparseUnorderedSet";
    }
};

void runTests(Method &method, const std::vector<double> &fills, int generations, int testCount) {
    double totalAllTestsTime = 0;

    std::cout << method.getName() << std::endl;

    for (double fill : fills) {
        double totalTimeForFill = 0;

        method.randomize(fill);
        method.nextGeneration();

        std::cout << "Fill " << fill << std::endl;

        for (int i = 0; i < testCount; i++) {
            method.randomize(fill);

            auto start = std::chrono::steady_clock::now();

            for (int g = 0; g < generations; ++g) {
                method.nextGeneration();
            }

            auto end = std::chrono::steady_clock::now();
            auto time = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();

            totalTimeForFill += time;
            // std::cout << "Test " << i + 1 << ": " << time << " ms" << std::endl;
        }

        double avgFill = totalTimeForFill / testCount;
        totalAllTestsTime += avgFill;

        std::cout << "  Fill: " << fill << " | Avg Time: " << avgFill << " ms" << std::endl
                  << std::endl;
    }

    std::cout << std::endl
              << "All average time " << method.getName() << " " << totalAllTestsTime / fills.size() << " ms" << std::endl
              << std::endl;
}

bool verifyGlider(Method &method, int startX, int startY) {
    // після 4 кроків
    std::vector<std::pair<int, int>> expected = {
        {startX + 2, startY + 1}, {startX + 3, startY + 2}, {startX + 1, startY + 3}, {startX + 2, startY + 3}, {startX + 3, startY + 3}};

    // перевірка що правильний зсув глайдера і що решта клітин є пусті
    for (int y = startY; y < startY + 5; y++) {
        for (int x = startX; x < startX + 5; x++) {
            bool shouldBeAlive = false;
            for (auto &p : expected) {
                if (p.first == x && p.second == y) {
                    shouldBeAlive = true;
                    break;
                }
            }
            if (method.isAlive(x, y) != shouldBeAlive) {
                return false;
            }
        }
    }
    return true;
}

void printGrid(Method &m, int sizeX, int sizeY) {
    for (int i = 0; i < sizeY; i++) {
        for (int j = 0; j < sizeX; j++) {
            std::cout << (m.isAlive(j, i) ? "#" : "-") << " ";
        }
        std::cout << std::endl;
    }
    std::cout << std::endl;
}

void runValidation(Method &method) {
    std::cout << "=== check : " << method.getName() << " ===" << std::endl;

    int x = 2, y = 2;

    method.setCell(x + 1, y + 0, true);
    method.setCell(x + 2, y + 1, true);
    method.setCell(x + 0, y + 2, true);
    method.setCell(x + 1, y + 2, true);
    method.setCell(x + 2, y + 2, true);

    std::cout << "gen 0 (start):" << std::endl;
    printGrid(method, 8, 8);

    for (int i = 0; i < 4; i++) {
        method.nextGeneration();
    }

    std::cout << "gen 4 (end):" << std::endl;
    printGrid(method, 8, 8);

    bool passed = verifyGlider(method, x, y);
    std::cout << "test: " << (passed ? "[okay]" : "[not]") << std::endl
              << std::endl;
}

int main() {
    int width = 10;
    int height = 10;
    const int generations = 100;
    const int testIterations = 10;

    std::vector<double> fill{0.1, 0.2, 0.3, 0.4, 0.5, 0.6, 0.7, 0.8, 0.9, 1.0};
    // std::vector<double> fill{0.01, 0.02, 0.03, 0.04, 0.05, 0.06, 0.07, 0.08, 0.09, 0.1};

    std::vector<std::pair<int, int>> sizes = {
        {500, 500},
        {1000, 1000},
        {2000, 2000},
        {3000, 3000},
    };

    Array2D array2D(width, height);
    Array1D array1D(width, height);
    Array1DWithLookupTable array1DWithLookupTable(width, height);
    BitMathMethod bitMathMethod(width, height);
    SparseUnorderedSet sparseSet(width, height);

    runValidation(array2D);
    runValidation(array1D);
    runValidation(array1DWithLookupTable);
    runValidation(bitMathMethod);
    runValidation(sparseSet);

    // for (std::pair<int, int> &size : sizes) {
    //     int width = size.first;
    //     int height = size.second;

    //     std::cout << "width: " << width << ", height: " << height << ", generations: " << generations << ", tests: " << testIterations << std::endl;

    //     Array2D array2D(width, height);
    //     Array1D array1D(width, height);
    //     Array1DWithLookupTable array1DWithLookupTable(width, height);
    //     BitMathMethod bitMathMethod(width, height);
    //     SparseUnorderedSet sparseSet(width, height);

    //     runTests(array2D, fill, generations, testIterations);
    //     runTests(array1D, fill, generations, testIterations);
    //     runTests(array1DWithLookupTable, fill, generations, testIterations);
    //     runTests(bitMathMethod, fill, generations, testIterations);
    //     runTests(sparseSet, fill, generations, testIterations);
    // }

    return 0;
}