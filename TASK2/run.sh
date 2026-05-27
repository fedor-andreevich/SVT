#!/usr/bin/env bash
# =============================================================================
#  Сборка, запуск и построение графиков для задачи о решении
#  двумерного уравнения Пуассона методом конечных разностей с INMOST.
#
#  Использование:
#      INMOST_DIR=/path/to/inmost/install ./run.sh
#  либо отредактируйте переменную INMOST_DIR ниже.
# =============================================================================
set -e

# Путь к установленной библиотеке INMOST (install prefix).
# Можно переопределить переменной окружения INMOST_DIR.
INMOST_DIR="${INMOST_DIR:-$HOME/INMOST/install}"

BUILD_DIR="build"

echo ">>> INMOST_DIR = $INMOST_DIR"

# 1) Конфигурация и сборка
cmake -S . -B "$BUILD_DIR" -DCMAKE_BUILD_TYPE=Release -DINMOST_DIR="$INMOST_DIR"
cmake --build "$BUILD_DIR" -j

# 2) Запуск численного эксперимента (сетки по умолчанию: 8 16 32 64 128 256)
cd "$BUILD_DIR"
./Poisson_solver "$@"

# 3) Построение графиков (convergence.png, timings.png)
python ../plot_result.py convergence.csv

# 4) Копирование результатов в корень проекта
cp -f convergence.csv convergence.png timings.png ..

echo ">>> Готово. См. convergence.png и timings.png"
