#include "engine.hpp"
#include <pybind11/pybind11.h>

PYBIND11_MODULE(gameOfLifeEngine, m) {
    pybind11::class_<GameEngine>(m, "GameOfLifeEngine")
        .def(pybind11::init<size_t, size_t>(), pybind11::arg("width"), pybind11::arg("height"))
        .def("nextGeneration", &GameEngine::next)
        .def("randomGeneration", &GameEngine::rand, pybind11::arg("fill"))
        .def("getView", &GameEngine::getPointerToArrayData)
        .def("add", &GameEngine::add)
        .def("remove", &GameEngine::remove)
        .def("clear", &GameEngine::clear)
        .def("toggle", &GameEngine::toggle)
        .def("saveToFile", &GameEngine::saveToFile)
        .def("loadFromFile", &GameEngine::loadFromFile)
        .def("getGeneration", &GameEngine::getGeneration)
        .def("getWidth", &GameEngine::getWidth)
        .def("getHeight", &GameEngine::getHeight);
}