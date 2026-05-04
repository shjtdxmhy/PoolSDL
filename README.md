# Pool Game - SDL2 Version

一个使用 SDL2 重写的台球游戏，无需打开 Godot 编辑器即可直接运行。

## 功能特性

- 完整台球规则（实心球/条纹球分组、犯规判定、8号球胜利条件）
- 鼠标瞄准和击球
- 物理模拟（摩擦、碰撞、反弹）
- 支持自由球模式

## 构建方法

### 方法一：使用 vcpkg（推荐）

```bash
git clone https://github.com/microsoft/vcpkg.git
cd vcpkg
./bootstrap-vcpkg.bat
./vcpkg install sdl2 sdl2-ttf
```

然后：
```bash
mkdir build && cd build
cmake .. -DCMAKE_TOOLCHAIN_FILE=../vcpkg/scripts/buildsystems/vcpkg.cmake
cmake --build .
```

### 方法二：手动下载 SDL2

1. 下载 [SDL2](https://github.com/libsdl-org/SDL/releases) 和 [SDL2_ttf](https://github.com/libsdl-org/SDL_ttf/releases) 的 MinGW 开发库
2. 解压到 `C:\SDL2` 和 `C:\SDL2_ttf`
3. 设置环境变量：
   ```
   set SDL2_DIR=C:\SDL2
   set SDL2_TTF_DIR=C:\SDL2_ttf
   ```
4. 运行 `build.bat`

### 方法三：MSYS2

```bash
pacman -S mingw-w64-x86_64-SDL2 mingw-w64-x86_64-SDL2_ttf
g++ -std=c++17 -O2 main.cpp -lSDL2 -lSDL2_ttf -o pool_sdl.exe
```

## 运行

双击 `pool_sdl.exe` 即可运行。

## 操作说明

- **瞄准**：点击白球附近并拖拽
- **击球**：释放鼠标，拖拽距离决定力度
- **自由球**：犯规后点击台面放置白球
- **重新开始**：按 R 键

## 游戏规则

1. 首位进球的玩家获得对应球组（实心 1-7 或条纹 9-15）
2. 玩家需将自己球组的所有球打进后才能打 8 号球
3. 未碰球、白球进袋等为犯规，对方获得自由球
4. 先将自己球组打完并打进 8 号球者获胜
