# variables
INCLUDES =
SOURCES = main.c
OBJFILES = main.o
EXEC = prog.bin

# Compilation parameters
CP = -Wall -Wextra $(INCLUDES)

# Pattern rule: transform .c into .o
%.o: %.c
	gcc -g $(CP) -c $< -o $@

# Main program
$(EXEC): $(OBJFILES)
	gcc -g $(CP) -o $@ $^

# Run the program
run: $(EXEC)
	./$(EXEC)

# Clean up
clean:
	rm -f $(OBJFILES) $(EXEC)
