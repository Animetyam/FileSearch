CFLAGS=-Wall -Wextra -Werror -O2
TARGETS=lab1yrpN3250 libyrpN3250.so

.PHONY: all clean

all: $(TARGETS)

clean:
	rm -rf *.o $(TARGETS)
	
lab1yrpN3250: lab1yrpN3250.c plugin_api.h
	gcc $(CFLAGS) -o lab1yrpN3250 lab1yrpN3250.c -ldl

libyrpN3250.so: libyrpN3250.c plugin_api.h
	gcc $(CFLAGS) -shared -fPIC -o libyrpN3250.so libyrpN3250.c -ldl



