CC = gcc
CFLAGS = -Wall
LDFLAGS =

SOURCES = hy345sh.c  # Replace 'your_program.c' with the name of your C file.
EXECUTABLE = shell  # Replace 'shell' with the desired name of the executable.

all: $(EXECUTABLE)

$(EXECUTABLE): $(SOURCES)
	$(CC) $(CFLAGS) -o $(EXECUTABLE) $(SOURCES) $(LDFLAGS)

clean:
	rm -f $(EXECUTABLE)