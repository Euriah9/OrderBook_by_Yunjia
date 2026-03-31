CC     = gcc
CFLAGS = -Wall -Wextra -g

orderbook: main.o order_book.o display.o
	$(CC) $(CFLAGS) -o orderbook main.o order_book.o display.o

main.o:       main.c order_book.h
order_book.o: order_book.c order_book.h
display.o:    display.c order_book.h

clean:
	rm -f *.o orderbook
