CC = gcc
TARGET = speedtest
SRC = src/main.c

all:
	$(CC) $(SRC) -o $(TARGET) $(shell pkg-config --cflags --libs libcjson libcurl)

run:
	@./$(TARGET) $(ARGS)

clean:
	rm -f $(TARGET)
