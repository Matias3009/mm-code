SRC = src/
CC  = g++ -std=c++23 -Wall
SOB = objects/
OBJ = $(SOB)main.o
BUILD = build/

$(BUILD)mmcode_test : $(OBJ) $(BUILD)
	$(CC) $(OBJ) -o $(BUILD)mmcode_test

$(BUILD) :
	mkdir -p $(BUILD)

$(SOB) :
	mkdir -p $(SOB)

$(SOB)main.o : $(SOB) $(SRC)main.cpp $(SRC)mmcode.hpp $(SRC)mmcode_defs.hpp
	$(CC) -c $(SRC)main.cpp -o $(SOB)main.o

clean:
	rm -r $(BUILD)
	rm -r $(SOB)
