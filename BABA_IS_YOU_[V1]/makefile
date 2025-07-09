# VARIABLES
XC=g++
STD=-std=c++20
WFALGS=-Wall -Wextra
INCLUDES=-lraylib -lGL -lm -lpthread -ldl -lrt -lX11
APPNAME=program

# Directorios
SRC=src
BUILD=build
BIN=bin

# ARCHIVOS
DIRS=$(shell find -L $(SRC) -type d)
FSOURCE=$(wildcard $(DIRS:%=%/*.cpp))
FHEADER=$(wildcard $(DIRS:%=%/*.hpp))
FOBJECT=$(FSOURCE:$(SRC)/%.cpp=$(BUILD)/%.o)

.PHONY: all bin build run clean show 
all: $(BIN)/$(APPNAME)

$(BIN)/$(APPNAME): $(FOBJECT) | $(BIN)
	$(XC) $(STD) $(WFALGS) -g $^ $(INCLUDES) -o $@

$(BUILD)/%.o: $(SRC)/%.cpp | $(BUILD)
	$(XC) $(STD) $(WFALGS) -c -g $^ -o $@

$(BIN):
	mkdir -p $@

$(BUILD):
	mkdir -p $@

run:
	./$(BIN)/$(APPNAME)

clean:
	rm -rf $(BIN) $(BUILD)

show:
	echo $(DIRS)
	echo $(FSOURCE)
	echo $(FOBJECT)
