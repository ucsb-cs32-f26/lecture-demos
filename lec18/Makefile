CC = gcc
CFLAGS = -O2 -pthread

all: sm_threaded cb_threaded

sm_threaded: sm_threaded.c
	$(CC) $(CFLAGS) sm_threaded.c -o sm_threaded

cb_threaded: cb_threaded.c
	$(CC) $(CFLAGS) cb_threaded.c -o cb_threaded

clean:
	rm -f sm_threaded cb_threaded
