import gameOfLifeEngine
import pygame
import pygame_gui
import tkinter as tk
from tkinter import filedialog, simpledialog, messagebox

class GameOfLifeApp:
    
    def __init__(this, screenWidth=1300, screenHeight=700):
        
        # tkinter ініціалізація для роботи з файлами і для запитування даних
        this.root = tk.Tk()
        this.root.withdraw()
        
        this.screenWidth = screenWidth
        this.screenHeight = screenHeight

        this.gameWidth = 4000
        this.gameHeight = 4000

        this.generation = 0
        this.isAutoUpdate = False
        this.timeToUpdate = 50 # ms
        this.lastUpdateTime = 0
        
        this.pygameInit()
        this.setupButtons()

        this.leftPadding = 0
        this.upPadding = 0
        this.zoom = 2
        
        # маємо масив байтів як стан поля, а blit_array зразу його в відеопам'ять surface
        this.palette = [(0, 0, 0), (0, 255, 0)] + [(0, 0, 0)] * 254
        this.surface = pygame.Surface((1, 1), depth=8)
        this.surface.set_palette(this.palette)
        
        this.engine = gameOfLifeEngine.GameOfLifeEngine(this.gameWidth, this.gameHeight)
        # вказівник на масив поля з c++
        this.lifeView = this.engine.getView()
    
    def pygameInit(this):
        pygame.display.init()
        pygame.display.set_caption(f"Conway's Game of Life")
        pygame.font.init()
        this.font = pygame.font.SysFont('Consolas', 18,True)
        this.clock = pygame.time.Clock()
        this.screen = pygame.display.set_mode((this.screenWidth, this.screenHeight), pygame.RESIZABLE)
        this.manager = pygame_gui.UIManager((this.screenWidth, this.screenHeight))
        this.running = True
        
    def setupButtons(this):
        buttonY = this.screenHeight - 60
        centerX = this.screenWidth / 2
        
        this.playButton = pygame_gui.elements.UIButton(
            relative_rect=pygame.Rect((centerX - (100*4), buttonY), (100, 40)),
            text='Pause(Space)',
            manager=this.manager
        )
        
        this.nextButton = pygame_gui.elements.UIButton(
            relative_rect=pygame.Rect((centerX - (100*3), buttonY), (100, 40)),
            text='Next Gen(>)',
            manager=this.manager
        )
        
        this.clearButton = pygame_gui.elements.UIButton(
            relative_rect=pygame.Rect((centerX - (100*2), buttonY), (100, 40)),
            text='Clear(C)',
            manager=this.manager
        )
        
        this.randomButton = pygame_gui.elements.UIButton(
            relative_rect=pygame.Rect((centerX - (100*1), buttonY), (100, 40)),
            text='Random(R)',
            manager=this.manager
        )
        
        this.saveButton = pygame_gui.elements.UIButton(
            relative_rect=pygame.Rect((centerX + (100*1), buttonY), (100, 40)),
            text='Save(S)',
            manager=this.manager
        )
        
        this.loadButton = pygame_gui.elements.UIButton(
            relative_rect=pygame.Rect((centerX + (100*2), buttonY), (100, 40)),
            text='Load(L)',
            manager=this.manager
        )

        this.changeSizeButton = pygame_gui.elements.UIButton(
            relative_rect=pygame.Rect((centerX+ (100*3), buttonY), (100, 40)),
            text='Resize(G)',
            manager=this.manager
        )

        this.speedText = pygame_gui.elements.UILabel(
            relative_rect=pygame.Rect((this.screenWidth - 220, 10), (200, 20)),
            text=f'Update Delay:{this.timeToUpdate}',
            manager=this.manager
        )
        
        this.speedSlider = pygame_gui.elements.UIHorizontalSlider(
            relative_rect=pygame.Rect((this.screenWidth - 220, 35), (200, 30)),
            start_value=this.timeToUpdate,
            value_range=(0, 500),
            manager=this.manager
        )
        
    def changeGameSize(this, newWidth, newHeight):

        # створюємо новий C++ Engine
        this.engine = gameOfLifeEngine.GameOfLifeEngine(newWidth, newHeight)
        
        # нові розміри
        this.gameWidth = newWidth
        this.gameHeight = newHeight
        
        # оновлюємо лінк на масив
        this.lifeView = this.engine.getView()
        
        this.leftPadding = 0
        this.upPadding = 0
        this.zoom = 2
        
        # this.surface = pygame.Surface((1, 1), depth=8)
        # this.surface.set_palette(this.palette)
        
    def resizePygameGui(this, newWidth, newHeight):
        this.screenWidth = newWidth
        this.screenHeight = newHeight

        buttonWidth = 100
        buttonY = newHeight - 60
        gap = 10

        buttons = [
            this.playButton,
            this.nextButton,
            this.clearButton,
            this.randomButton,
            this.saveButton,
            this.loadButton,
            this.changeSizeButton
        ]

        startX = (newWidth - len(buttons) * buttonWidth + (len(buttons) - 1) * gap) // 2

        for i, button in enumerate(buttons):
            button.set_relative_position((startX + i * (buttonWidth + gap), buttonY))

        this.speedText.set_relative_position((newWidth - 220, 10))
        this.speedSlider.set_relative_position((newWidth - 220, 35))

    def getMapPosition(this, pos):
        return ((pos[0] - int(this.leftPadding)) // this.zoom, (pos[1] - int(this.upPadding)) // this.zoom)

    def save(this):
        path = filedialog.asksaveasfilename(
            defaultextension=".bin",
            filetypes=[("Binary Game Files", "*.bin"), ("All Files", "*.*")],
            initialfile="mysave.bin",
            title="Зберегти стан гри"
        )

        if path:
            if this.engine.saveToFile(path):
                # print(f"Saved successfully to: {path}")
                messagebox.showinfo("Успіх", f"Збережено файл до: {path}")
            else:
                # print("Error saving file.")
                messagebox.showinfo("Помилка", f"Невдалось зберегти файл: {path}")
                
    def load(this):
        
        path = filedialog.askopenfilename(
            filetypes=[("Binary Game Files", "*.bin"), ("All Files", "*.*")],
            title="Завантажити стан гри"
        )
        
        if path:
            if this.engine.loadFromFile(path):
                # print(f"Loaded successfully from: {path}")
                messagebox.showinfo("Успіх", f"Завантажено файл: {path}")

                # оновити вказівник
                this.lifeView = this.engine.getView()
                
                # розміри з файлу
                h, w = this.lifeView.shape
                this.gameWidth = w
                this.gameHeight = h
                
                this.leftPadding = 0
                this.upPadding = 0
                
                this.surface = pygame.Surface((1, 1), depth=8)
                this.surface.set_palette(this.palette)
            else:
                # print("Error loading file.")
                messagebox.showinfo("Помилка", f"Невдалось завантажити файл: {path}")

    def resizeGame(this):
        
        newWidth = simpledialog.askinteger(
            "Зміна розміру поля", 
            "Введіть нову ширину (Width):", 
            initialvalue=this.gameWidth,
            minvalue=10, maxvalue=10000,
        )
        
        if newWidth is not None:
            newHeight = simpledialog.askinteger(
                "Зміна розміру поля", 
                "Введіть нову висоту (Height):", 
                initialvalue=this.gameHeight,
                minvalue=10, maxvalue=10000,
            )
            if newHeight is not None:
                this.changeGameSize(newWidth, newHeight)
                    
    def randomize(this):
        
        randomFill = simpledialog.askfloat(
            "Випадкове заповнення поля", 
            "Введіть % заповнення [0.0 - 1.0]:",  
            minvalue=0, 
            maxvalue=1,
        )
        
        if randomFill is not None:
           this.engine.randomGeneration(randomFill)

    def handleInput(this):
        for event in pygame.event.get():
            
            this.manager.process_events(event)

            if event.type == pygame.QUIT:
                this.running = False
                
            if event.type == pygame_gui.UI_BUTTON_PRESSED:

                match(event.ui_element):
                    
                    case this.playButton:
                        this.isAutoUpdate = not this.isAutoUpdate
                        this.playButton.set_text('Pause(Space)' if this.isAutoUpdate else 'Play(Space)')
                
                    case this.nextButton:
                        this.engine.nextGeneration()
                        
                    case this.clearButton:
                        this.engine.clear()
                        
                    case this.randomButton:
                        this.randomize()
                        
                    case this.saveButton:
                        this.isAutoUpdate = False
                        this.save()
                        
                    case this.loadButton:
                        this.isAutoUpdate = False
                        this.load()
                        
                    case this.changeSizeButton:
                        this.isAutoUpdate = False
                        this.resizeGame()
                    
            elif event.type == pygame_gui.UI_HORIZONTAL_SLIDER_MOVED:
                if event.ui_element == this.speedSlider:
                    this.timeToUpdate = int(event.value)
                    this.speedText.set_text(f'Update Delay: {this.timeToUpdate}ms')

            elif event.type == pygame.WINDOWSIZECHANGED:
                this.manager.set_window_resolution((event.x, event.y))
                this.resizePygameGui(event.x, event.y)

            # якщо не над pygame-gui елементами
            if not this.manager.get_hovering_any_element():
                
                # toggle стану клітини
                if event.type == pygame.MOUSEBUTTONDOWN:
                    if event.button == 1:
                        x, y = this.getMapPosition(event.pos)
                        if (0 < x < this.gameWidth - 1) and (0 < y < this.gameHeight  - 1):
                            this.engine.toggle(x,y)

                # малювання + переміщення
                elif event.type == pygame.MOUSEMOTION:
                    if event.buttons[0]:
                        x, y = this.getMapPosition(event.pos)
                        if (0 < x < this.gameWidth - 1) and (0 < y < this.gameHeight - 1):
                            this.engine.add(x,y)
                            
                    if event.buttons[2]:
                        this.leftPadding += event.rel[0]
                        this.upPadding += event.rel[1]
                
                # збільшення маштабу
                elif event.type == pygame.MOUSEWHEEL:
                    mouse_x, mouse_y = pygame.mouse.get_pos()
                    world_x = (mouse_x - this.leftPadding) / this.zoom
                    world_y = (mouse_y - this.upPadding) / this.zoom
                    
                    this.zoom = max(1, min(100, this.zoom + event.y))
                    
                    this.leftPadding = mouse_x - world_x * this.zoom
                    this.upPadding   = mouse_y - world_y * this.zoom

            if event.type == pygame.KEYDOWN:
                
                match(event.key):
                    
                    case pygame.K_SPACE:
                        this.isAutoUpdate = not this.isAutoUpdate
                        this.playButton.set_text('Pause(Space)' if this.isAutoUpdate else 'Play(Space)')

                    case pygame.K_c:
                        this.engine.clear()
                    
                    case pygame.K_r:
                        this.randomize()

                    case pygame.K_RIGHT:
                        this.engine.nextGeneration()
                    
                    case pygame.K_s:
                        this.save()
                        
                    case pygame.K_l:
                        this.load()
                    
                    case pygame.K_g:
                        this.resizeGame()
                        
                    case pygame.K_UP:
                        if (this.timeToUpdate >= 25):
                            this.timeToUpdate -= 25
                            this.speedText.set_text(f'Update Delay: {this.timeToUpdate}ms')
                            this.speedSlider.set_current_value(this.timeToUpdate)

                    case pygame.K_DOWN:
                        if (this.timeToUpdate < 300):
                            this.timeToUpdate += 25
                            this.speedText.set_text(f'Update Delay: {this.timeToUpdate}ms')
                            this.speedSlider.set_current_value(this.timeToUpdate)
                            
    def update(this,time):
        this.manager.update(time)
        
        if this.isAutoUpdate:
            curr = pygame.time.get_ticks()
            if curr - this.lastUpdateTime >= this.timeToUpdate:
                this.engine.nextGeneration()
                this.lastUpdateTime = curr
        
        # оновляємо вказівник на дані, без оновлення буде так що ми будемо лише в current.data масиві змінювати логіку навіть якщо current посилається на next.data 
        this.lifeView = this.engine.getView()
        this.generation = this.engine.getGeneration()

    def drawLife(this):
        if this.lifeView is None:
            return

        width, height = this.lifeView.shape

        startX = max(0, -int(this.leftPadding) // this.zoom)
        startY = max(0, -int(this.upPadding) // this.zoom)

        endX = min(width, startX + this.screen.get_width() // this.zoom + 2)
        endY = min(height, startY + this.screen.get_height() // this.zoom + 2)

        if startX >= endX or startY >= endY:
            return

        slice_view = this.lifeView[startX:endX, startY:endY]
        w, h = slice_view.shape

        # якщо розміри змінились
        if this.surface.get_size() != (w, h):
            this.surface = pygame.Surface((w, h), depth=8)
            this.surface.set_palette(this.palette)

        pygame.surfarray.blit_array(this.surface, slice_view)

        drawWidth, drawHeight = int(w * this.zoom), int(h * this.zoom)

        scaled = pygame.transform.scale(this.surface, (drawWidth, drawHeight))

        screenX = this.leftPadding + startX * this.zoom
        screenY = this.upPadding + startY * this.zoom

        this.screen.blit(scaled, (screenX, screenY))

        if this.zoom >= 6:
            this.drawGrid(screenX, screenY, drawWidth, drawHeight)

    def drawGrid(this, x, y, w, h):
        
        # zoom як крок
        for i in range(0, w + 1, this.zoom):
            pygame.draw.line(this.screen, (30,30,30), (x + i, y), (x + i, y + h))
            
        for i in range(0, h + 1, this.zoom):
            pygame.draw.line(this.screen, (30,30,30), (x, y + i), (x + w, y + i))

    def draw(this):
        this.screen.fill((0,0,0))
        
        this.drawLife()
        
        this.manager.draw_ui(this.screen)   
        
        infoText = this.font.render(f"FPS: {int(this.clock.get_fps())} | Gen: {this.generation} | update: {this.isAutoUpdate}",True,(255,255,255))
        
        padding = 6
        backgroundInfo = pygame.Surface((infoText.get_width() + padding*2,infoText.get_height() + padding*2),pygame.SRCALPHA)

        # 140 - альфа канал - прозорість
        backgroundInfo.fill((0, 0, 0, 140))

        this.screen.blit(backgroundInfo, (8, 8))
        this.screen.blit(infoText, (8 + padding, 8 + padding))
        
        pygame.display.flip()

    def run(this):
        while this.running:
            # час для оновлення в pygame-gui інтерфейсу
            time = this.clock.tick(0) / 1000.0
            
            this.handleInput()
            this.update(time)
            this.draw()
        pygame.quit()

    def __del__(this):
        this.root.destroy()

if __name__ == "__main__":
    GameOfLifeApp().run()