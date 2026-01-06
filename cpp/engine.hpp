#pragma once
#include <pybind11/numpy.h>
#include <pybind11/pybind11.h>
#include <string>
#include <limits>

class SimulationMethod {
protected:
    size_t width, height;

public:
    SimulationMethod(size_t width, size_t height) : width(width), height(height) {}

    virtual void randomize(double fill = 0.5) = 0;
    virtual void nextGeneration() = 0;
    virtual void clear() = 0;

    virtual void add(size_t i, size_t j) = 0;
    virtual void remove(size_t i, size_t j) = 0;
    virtual void toggle(size_t i, size_t j) = 0;

    virtual uint8_t *getDataAsArray() = 0;

    virtual ~SimulationMethod() = default;
};

class GameEngine {
    std::unique_ptr<SimulationMethod> method;
    size_t width, height;
    size_t generation = 0;

public:
    GameEngine(size_t width, size_t height);
    void next();
    void rand(double fill);
    void step(size_t frames = 1);

    void add(size_t i, size_t j);
    void remove(size_t i, size_t j);
    void toggle(size_t i, size_t j);

    void clear();

    int getGeneration();
    pybind11::array_t<uint8_t> getPointerToArrayData();

    bool saveToFile(const std::string &filename);
    bool loadFromFile(const std::string &filename);

    size_t getWidth() const {
        return width;
    }
    size_t getHeight() const {
        return height;
    }
};