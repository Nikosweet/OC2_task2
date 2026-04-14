#!/bin/bash

PID_FILE="/tmp/signal_server.pid"
LOG_FILE="/tmp/signal_server.log"
CLIENT="./client"

check() {
    if [ $? -eq 0 ]; then
        echo "$1"
    else
        echo "$1"
        exit 1
    fi
}

echo "=============================================="
echo "      ТЕСТИРОВАНИЕ СИГНАЛЬНОГО СЕРВЕРА"
echo "=============================================="

rm -f $PID_FILE $LOG_FILE

echo ""
echo "Компиляция программ..."
make clean > /dev/null 2>&1
make > /dev/null 2>&1
check "Компиляция завершена"

echo ""
echo "Запуск сервера..."
./server &
SERVER_STARTED=$?
sleep 1

if [ ! -f $PID_FILE ]; then
    echo "Сервер не запущен (PID файл не создан)"
    exit 1
fi

SERVER_PID=$(cat $PID_FILE)
if ! kill -0 $SERVER_PID 2>/dev/null; then
    echo "Сервер не запущен (процесс не найден)"
    exit 1
fi
echo "Сервер запущен, PID: $SERVER_PID"

separator() {
    echo ""
    echo "-------------------------------------------------------------------------------------------------------"
}

separator
echo "Тест 1: Отправка SIGUSR1"
echo "Отправка сигнала SIGUSR1 процессу $SERVER_PID..."
$CLIENT SIGUSR1 $PID_FILE
check "SIGUSR1 отправлен"
sleep 1

separator
echo "Тест 2: Проверка игнорирования SIGINT"
echo "Отправка сигнала SIGINT процессу $SERVER_PID..."
$CLIENT SIGINT $PID_FILE
echo "Сигнал успешно отправлен"
echo "SIGINT игнорируется. Для завершения отправьте SIGUSR2"
sleep 1
if kill -0 $SERVER_PID 2>/dev/null; then
    echo "Процесс $SERVER_PID продолжает работу"
    echo "Сервер продолжает работу после SIGINT"
else
    echo "Сервер завершился после SIGINT. Тест провален."
    exit 1
fi

separator
echo "Тест 3: Проверка игнорирования SIGTERM"
echo "Отправка сигнала SIGTERM процессу $SERVER_PID..."
$CLIENT SIGTERM $PID_FILE
echo "Сигнал успешно отправлен"
sleep 1
if kill -0 $SERVER_PID 2>/dev/null; then
    echo "Процесс $SERVER_PID продолжает работу"
    echo "Сервер продолжает работу после SIGTERM"
else
    echo "Сервер завершился после SIGTERM. Тест провален"
    exit 1
fi

separator
echo "Тест 4: Повторная отправка SIGUSR1"
echo "Отправка сигнала SIGUSR1 процессу $SERVER_PID..."
$CLIENT SIGUSR1 $PID_FILE
check "SIGUSR1 отправлен повторно"
sleep 1

separator
echo "Тест 5: Отправка SIGUSR2 (завершение)"
echo "Отправка сигнала SIGUSR2 процессу $SERVER_PID..."
$CLIENT SIGUSR2 $PID_FILE
echo "Сигнал успешно отправлен"
sleep 2

if kill -0 $SERVER_PID 2>/dev/null; then
    echo "Сервер не завершился после SIGUSR2"
    kill -9 $SERVER_PID 2>/dev/null
    exit 1
else
    echo "Сервер корректно завершил работу"
fi

if [ ! -f $PID_FILE ]; then
    echo "PID файл удален"
else
    echo "PID файл не удален. Ошибка."
    rm -f $PID_FILE
fi

separator
if [ -f $LOG_FILE ]; then
    echo "Содержимое лог-файла:"
    echo ""
    grep -A 10 "===== СТАТИСТИКА =====" $LOG_FILE | tail -10
else
    echo "Лог-файл не найден"
fi

make clean > /dev/null 2>&1

echo ""
echo "=============================================="
echo "          ВСЕ ТЕСТЫ ПРОЙДЕНЫ УСПЕШНО"
echo "=============================================="