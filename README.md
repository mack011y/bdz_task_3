# HTTP-сервер (БДЗ, задание 3)

Простейший HTTP/1.1-сервер на C для раздачи статических HTML-файлов браузеру. TCP-сокеты, только GET.

**Студент:** М.С. Жиляев, Б24-507

Исходник использует POSIX-сокеты (`arpa/inet.h`, `unistd.h`). На **Windows** без доработок кода — запуск через **WSL** или Linux/macOS.

---

## Структура

```
http_server.c   — исходный код
wwwroot/        — статические файлы
report.pdf      — отчёт
```

---

## macOS

Нужны Xcode Command Line Tools (компилятор `cc`):

```bash
xcode-select --install   # если cc ещё не установлен
cd bdz_task_3           # каталог с http_server.c
cc -Wall -O2 -o http_server http_server.c
./http_server 8080
```

Браузер: **http://127.0.0.1:8080/**

Доступ с телефона в той же Wi‑Fi:

```bash
ipconfig getifaddr en0    # IP Mac, например 192.168.0.16
```

На телефоне: **http://192.168.0.16:8080/**

---

## Linux

```bash
sudo apt install build-essential   # Debian/Ubuntu, один раз
cd bdz_task_3
cc -Wall -O2 -o http_server http_server.c
./http_server 8080
```

Браузер: **http://127.0.0.1:8080/**

IP для доступа с другого устройства в сети:

```bash
hostname -I | awk '{print $1}'
```

---

## Windows

### Вариант A — WSL (рекомендуется)

1. Установить [WSL](https://learn.microsoft.com/windows/wsl/install) (Ubuntu).
2. Скопировать папку проекта в WSL или открыть её из `/mnt/c/...`.
3. В терминале WSL:

```bash
sudo apt install build-essential
cd /mnt/c/путь/к/bdz_task_3
cc -Wall -O2 -o http_server http_server.c
./http_server 8080
```

4. Браузер Windows: **http://127.0.0.1:8080/**

### Вариант B — нативная Windows

Текущий `http_server.c` **не собирается** в обычном cmd/PowerShell без переписывания сокетов под Winsock. Используй WSL (вариант A) или macOS/Linux.

---

## Проверка (macOS / Linux / WSL)

```bash
curl -i http://127.0.0.1:8080/
curl -i http://127.0.0.1:8080/wwwroot/hello.txt
curl -i http://127.0.0.1:8080/missing.html
curl -i -X POST http://127.0.0.1:8080/
curl -i "http://127.0.0.1:8080/..%2Fetc/passwd"
```

Ожидается: 200, 200, 404, 405, 403.

В логе сервера возможны **404 на `/favicon.ico`** — браузер запрашивает иконку вкладки; файла нет, это не ошибка сервера.

---

## Остановка

В терминале, где запущен сервер: **Ctrl+C**.

---

## Реализовано

- TCP: `socket` → `bind` → `listen` → `accept`
- HTTP/1.1, метод GET
- `Content-Type`, `Content-Length`, `Connection: close`
- Коды 200, 400, 403, 404, 405
- Защита от `..` в URI

Деплой в облако не требуется — сервер работает локально.
