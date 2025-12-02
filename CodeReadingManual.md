# NES Emulator Code Reading Manual

This manual provides a guide to understanding the source code of the NES emulator project. It covers the project structure, core logic of key components, and essential knowledge points for NES emulation.

## 1. Project Structure

The project is organized as follows:

-   **`src/`**: Contains all source code files.
    -   **`main.c`**: Entry point of the application.
    -   **`emulator.c/h`**: Core emulator structure and main loop.
    -   **`cpu6502.c/h`**: MOS 6502 CPU emulation.
    -   **`ppu.c/h`**: Picture Processing Unit (PPU) emulation.
    -   **`mmu.c/h`**: Memory Management Unit (MMU) and memory mapping.
    -   **`apu.c/h`**: Audio Processing Unit (APU) emulation.
    -   **`mappers/`**: Directory containing implementations for different NES mappers.
    -   **`gfx.c/h`**: Graphics context and SDL integration.
    -   **`controller.c/h`**, **`gamepad.c/h`**: Input handling.
    -   **`utils.c/h`**: Utility functions.

## 2. Core Logic Analysis

### 2.1 Emulator Lifecycle (`emulator.c`)

The emulator's lifecycle is managed in `emulator.c`.

-   **Initialization (`init_emulator`)**:
    -   Allocates memory for the `Emulator` struct.
    -   Loads the ROM file using `load_file`.
    -   Initializes subsystems: `init_mem`, `init_ppu`, `init_cpu`, `init_APU`.
    -   Sets up the graphics context (`GraphicsContext`) using SDL.

-   **Main Loop (`run_emulator`)**:
    -   The loop runs until `emulator->exit` is set.
    -   **Input Handling**: Polls SDL events and updates controller state (`update_joypad`).
    -   **Execution Loop**:
        -   Runs the CPU, PPU, and APU in sync.
        -   **NTSC**: 3 PPU cycles per 1 CPU cycle.
        -   **PAL**: 3.2 PPU cycles per 1 CPU cycle (approximated).
        -   The loop continues until `ppu->render` is set (indicating a frame is ready).
    -   **Rendering**: Calls `render_graphics` to draw the buffer to the screen.
    -   **Timing**: Uses timers to maintain the correct frame rate (60Hz for NTSC, 50Hz for PAL).

### 2.2 CPU Emulation (`cpu6502.c`)

The CPU is emulated in `cpu6502.c`.

-   **State**: The `c6502` struct holds registers (`ac`, `x`, `y`, `sp`, `pc`, `sr`) and flags.
-   **Execution (`execute`)**:
    -   Fetches the opcode at `pc`.
    -   Looks up the instruction in `instructionLookup`.
    -   Executes the instruction (e.g., `LDA`, `STA`, `ADC`).
    -   Updates cycles and flags (`N`, `Z`, `C`, `V`, etc.).
-   **Interrupts**:
    -   Handles NMI (Non-Maskable Interrupt), IRQ (Interrupt Request), and RESET.
    -   `interrupt_` function pushes PC and SR to the stack and jumps to the interrupt vector.

### 2.3 PPU Emulation (`ppu.c`)

The PPU renders graphics scanline by scanline.

-   **State**: The `PPU` struct holds VRAM, OAM (Object Attribute Memory), Palette, and internal registers (`v`, `t`, `x`, `w`).
-   **Execution (`execute_ppu`)**:
    -   Called 3 times per CPU cycle.
    -   Tracks `scanlines` and `dots`.
    -   **Background Rendering**: Fetches nametable bytes, attribute bytes, and pattern table bytes to render pixels.
    -   **Sprite Rendering**: Evaluates sprites on the current scanline and renders them.
    -   **Timing**: Generates NMI at the start of V-Blank (scanline 241).
-   **Memory Access**:
    -   `read_vram` / `write_vram`: Handles access to VRAM, Pattern Tables (CHR-ROM/RAM), and Palettes.

### 2.4 Memory Management (`mmu.c`)

The MMU handles memory mapping for the CPU.

-   **Address Space (16-bit, 64KB)**:
    -   `0x0000 - 0x1FFF`: Internal RAM (2KB, mirrored).
    -   `0x2000 - 0x3FFF`: PPU Registers (8 registers, mirrored).
    -   `0x4000 - 0x4017`: APU and I/O Registers.
    -   `0x4020 - 0xFFFF`: Cartridge Space (PRG-ROM, PRG-RAM, Mapper Registers).
-   **`read_mem` / `write_mem`**:
    -   Dispatches reads/writes to the appropriate component based on the address.
    -   Handles mirroring (e.g., PPU registers).
    -   Forwards cartridge space access to the Mapper.

## 3. Key Knowledge Points

### 3.1 MOS 6502 Architecture
-   **Registers**: Accumulator (A), Index Registers (X, Y), Stack Pointer (SP), Program Counter (PC), Status Register (SR).
-   **Flags**: Negative (N), Overflow (V), Break (B), Decimal (D), Interrupt Disable (I), Zero (Z), Carry (C).
-   **Little Endian**: 16-bit values are stored with the least significant byte first.

### 3.2 NES PPU Architecture
-   **Nametables**: 32x30 grids of tiles defining the background.
-   **Pattern Tables**: Store the actual tile graphics (8x8 pixels, 2 bits per pixel).
-   **Attribute Tables**: Define the color palette for 4x4 blocks of tiles.
-   **OAM**: Stores data for 64 sprites (Y position, Tile Index, Attributes, X position).
-   **Scrolling**: Controlled by the `v` (current VRAM address) and `t` (temporary VRAM address) registers (Loopy's scrolling logic).

### 3.3 Mappers
-   The NES CPU address space is limited. Mappers allow cartridges to switch banks of PRG-ROM and CHR-ROM into the visible address space, enabling larger games.
-   Common Mappers: MMC1, MMC3, UxROM, CNROM.

### 3.4 SDL Integration
-   The emulator uses SDL2 for cross-platform window management, input, and audio.
-   **Graphics**: A texture is updated with the pixel buffer from the PPU and rendered to the window.
-   **Input**: SDL events are mapped to NES controller buttons.
