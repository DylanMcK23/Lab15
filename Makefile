CC = gcc
CFLAGS = -c -Wall -Wextra -g
LDFLAGS = -lrt

SERVER_SOURCES = server.c ballot.c
VOTER_SOURCES = voter.c
SOURCES = $(SERVER_SOURCES) $(VOTER_SOURCES)
SERVER_OBJECTS = $(SERVER_SOURCES:.c=.o)
VOTER_OBJECTS = $(VOTER_SOURCES:.c=.o)
SERVER_EXECUTABLE = vote_server
VOTER_EXECUTABLE = voter

all: $(SERVER_EXECUTABLE) $(VOTER_EXECUTABLE)

$(SERVER_EXECUTABLE): $(SERVER_OBJECTS)
	$(CC) $(SERVER_OBJECTS) $(LDFLAGS) -o $@

$(VOTER_EXECUTABLE): $(VOTER_OBJECTS)
	$(CC) $(VOTER_OBJECTS) $(LDFLAGS) -o $@

.c.o:
	$(CC) $(CFLAGS) $< -o $@

# make a .d file for each .c file so headers are tracked
%.d: %.c
	$(CC) -MM $< > $@

-include $(SOURCES:.c=.d)

clean:
	rm -f *.o *.d $(SERVER_EXECUTABLE) $(VOTER_EXECUTABLE) vote_log.txt results.txt

.PHONY: all clean