# Лабораторна робота №2. FreeRTOS Thread Local Storage Pointers

**Виконала:** Haisyn Viktoriia, **IDX = 3**

## Що робить проєкт

Програма створює 3 задачі, які виконують одну функцію `vWorker`. Кожна задача
зберігає власний стан і профіль у TLS-слотах, тому глобальні змінні не потрібні.

| Параметр | Значення |
|---|---|
| Кількість задач | 3 |
| Режим | busy, `19600 + 800 * i` циклів |
| Burst | 3 рядки |
| TLS-слот `task_context_t` (V1) | 1 |
| TLS-слот `profile_t` (V2) | 0 |
| Ітерацій на задачу | 10 * 3 + 3 = 33 |

На кожній ітерації задача збільшує `iter`, рахує CRC8 SAE J1850 по `iter` та `seed`
і додає рядок у свій буфер. Коли накопичилось 3 рядки, вони друкуються разом.

## Як запустити (Windows, WIN32-MingW)

1. Встановити [MSYS2](https://www.msys2.org/) та відкрити термінал **MSYS2 UCRT64**.

2. Встановити інструменти:

   ```bash
   pacman -S --needed git make mingw-w64-ucrt-x86_64-gcc
   ```

3. Завантажити FreeRTOS:

   ```bash
   cd /c
   git clone https://github.com/FreeRTOS/FreeRTOS.git
   cd FreeRTOS
   git submodule update --init --recursive
   ```

4. Скопіювати `main_blinky.c` у `C:\FreeRTOS\FreeRTOS\Demo\WIN32-MingW` із заміною файлу.

5. Один раз налаштувати `main.c` та `FreeRTOSConfig.h`:

   ```bash
   cd /c/FreeRTOS/FreeRTOS/Demo/WIN32-MingW
   sed -i 's/\(BLINKY_DEMO_ONLY *\)0/\11/' main.c
   sed -i '/define configUSE_PREEMPTION/a #define configUSE_TIME_SLICING 1\n#define configNUM_THREAD_LOCAL_STORAGE_POINTERS 2' FreeRTOSConfig.h
   ```

   Це вмикає просте демо та додає два рядки:

   ```c
   #define configUSE_TIME_SLICING 1
   #define configNUM_THREAD_LOCAL_STORAGE_POINTERS 2
   ```

6. Зібрати проєкт:

   ```bash
   make
   ```

7. Запустити у звичайному `cmd` або PowerShell:

   ```bat
   cd C:\FreeRTOS\FreeRTOS\Demo\WIN32-MingW
   build\RTOSDemo.exe
   ```

Зупинити програму: `Ctrl+C`.

## Приклад виводу

```text
[Task T03_0] Tick:2 Iter:1 Sum:0x0000000C
[Task T03_0] Tick:2 Iter:2 Sum:0x000000ED
[Task T03_0] Tick:2 Iter:3 Sum:0x000000B2
...
Task finished 2
```
