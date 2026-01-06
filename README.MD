# Conway's Game of Life (C++ with Python)

![Demo GIF](example/gosperGlider.gif)
**Gosper Glider Gun**

---

### Control keys:
- `Space`: Play/Pause
- `Right Arrow`: Step-by-step evolution
- `C`: Clear the field
- `R`: Random initialization
- `Mouse Wheel`: Zoom In/Out
- `Right Mouse Button`: Pan / Move around
- `S`: Save to file
- `L`: Load from file
- `G`: Resize game size

## Features
- Fast C++ core with optimized algorithms  
- Interactive Python GUI (zoom, pan, draw cells)  
- Save/load grid states


# How to Run
Build the C++ module:
```bash
mkdir build
cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build . --config Release
```

Start the App
```bash
python python/main.py
```

## Requirements
- Python 3.x  
- NumPy  
- Pygame  
- pybind11 