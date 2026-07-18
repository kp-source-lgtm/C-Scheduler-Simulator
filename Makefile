EXE=schedule

$(EXE): main.c queue.c process.c scheduler.c
	cc -O3 -Wall -o $(EXE) main.c queue.c process.c scheduler.c

clean:
	rm -f $(EXE) *.o

format:
	clang-format -style=file -i *.c