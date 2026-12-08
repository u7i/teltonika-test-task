SRCS = $(wildcard src/*.c src/*/*.c)

all: $(SRCS)
	gcc -std=gnu23 -Iinclude -I. $^ -lmosquitto -lcjson -lm -Wall -Wextra -Werror -o teltonika_test_task_app

clean:
	rm -f teltonika_test_task_app