CC      = gcc
CFLAGS  = -Wall -Wextra -Wpedantic -std=c11 -g

SRC     = order_book.c trade_log.c display.c main.c
OBJ     = $(SRC:.c=.o)
TARGET  = orderbook

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(CFLAGS) -o $@ $^

%.o: %.c order_book.h
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJ) $(TARGET) trades.csv
