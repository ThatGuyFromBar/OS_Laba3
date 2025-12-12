FROM ubuntu:22.04

# Устанавливаем необходимые пакеты
RUN apt-get update && apt-get install -y \
    gcc \
    make \
    vim \
    strace \
    && rm -rf /var/lib/apt/lists/*

# Создаем рабочую директорию
WORKDIR /app

# Копируем исходные файлы
COPY . .

# Компилируем программы
RUN make

# Запускаем родительский процесс
CMD ["./parent"]