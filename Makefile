CC	:=	gcc
CFLAGS	:=	-Wall -Wextra -g -Iinclude

SRCS	:=	src/bit_map.c src/buddy_allocator.c src/pseudo_malloc.c src/main_tester.c
TARGET  := tester

all:	$(TARGET)

$(TARGET):	$(SRCS)	$(wildcard include/*.h)
			$(CC) $(CFLAGS) $(SRCS)	-o	$@

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET)