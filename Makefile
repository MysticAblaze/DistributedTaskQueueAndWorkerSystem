# Makefile for Distributed Task Queue and Worker System

# Compiler
CXX = g++

# C++ Standard
CXXFLAGS = -std=c++17

# Compiler flags
CXXFLAGS += -Wall -Wextra -Wpedantic # Enable common warnings
CXXFLAGS += -g                      # Include debug information
CXXFLAGS += -Isrc          

# Directories
SRC_DIR = src
BUILD_DIR = build
BIN_DIR = bin

# Common source files (used by multiple components)
COMMON_SRC = $(SRC_DIR)/common/SystemError.cpp \
             $(SRC_DIR)/common/IPCUtils.cpp \
             $(SRC_DIR)/common/Task.cpp

COMMON_OBJ = $(patsubst $(SRC_DIR)/%.cpp,$(BUILD_DIR)/%.o,$(COMMON_SRC))

# Executables
PRODUCER_EXEC = $(BIN_DIR)/producer
QUEUE_MANAGER_EXEC = $(BIN_DIR)/queue_manager
WORKER_EXEC = $(BIN_DIR)/worker

# All executables
ALL_EXECS = $(PRODUCER_EXEC) $(QUEUE_MANAGER_EXEC) $(WORKER_EXEC)

.PHONY: all clean mkdirs

# Default target: build all executables
all: mkdirs $(ALL_EXECS)

# Create necessary directories
mkdirs:
	@mkdir -p $(BUILD_DIR)/common
	@mkdir -p $(BUILD_DIR)/producer
	@mkdir -p $(BUILD_DIR)/queue_manager
	@mkdir -p $(BUILD_DIR)/worker
	@mkdir -p $(BIN_DIR)

# Rule to build the Producer executable
$(PRODUCER_EXEC): $(BUILD_DIR)/producer/main_producer.o $(BUILD_DIR)/producer/Producer.o $(COMMON_OBJ)
	$(CXX) $(CXXFLAGS) $^ -o $@

$(BUILD_DIR)/producer/main_producer.o: $(SRC_DIR)/producer/main_producer.cpp $(SRC_DIR)/producer/Producer.h $(SRC_DIR)/common/Task.h $(SRC_DIR)/common/IPCUtils.h
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BUILD_DIR)/producer/Producer.o: $(SRC_DIR)/producer/Producer.cpp $(SRC_DIR)/producer/Producer.h $(SRC_DIR)/common/Task.h $(SRC_DIR)/common/IPCUtils.h
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Rule to build the Queue Manager executable
$(QUEUE_MANAGER_EXEC): $(BUILD_DIR)/queue_manager/main_queue_manager.o $(BUILD_DIR)/queue_manager/QueueManager.o $(BUILD_DIR)/queue_manager/TaskQueue.o $(COMMON_OBJ)
	$(CXX) $(CXXFLAGS) $^ -o $@

$(BUILD_DIR)/queue_manager/main_queue_manager.o: $(SRC_DIR)/queue_manager/main_queue_manager.cpp $(SRC_DIR)/queue_manager/QueueManager.h $(SRC_DIR)/common/Task.h $(SRC_DIR)/common/IPCUtils.h
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BUILD_DIR)/queue_manager/QueueManager.o: $(SRC_DIR)/queue_manager/QueueManager.cpp $(SRC_DIR)/queue_manager/QueueManager.h $(SRC_DIR)/queue_manager/TaskQueue.h $(SRC_DIR)/common/Task.h $(SRC_DIR)/common/IPCUtils.h
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BUILD_DIR)/queue_manager/TaskQueue.o: $(SRC_DIR)/queue_manager/TaskQueue.cpp $(SRC_DIR)/queue_manager/TaskQueue.h $(SRC_DIR)/common/Task.h
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Rule to build the Worker executable
$(WORKER_EXEC): $(BUILD_DIR)/worker/main_worker.o $(BUILD_DIR)/worker/Worker.o $(COMMON_OBJ)
	$(CXX) $(CXXFLAGS) $^ -o $@

$(BUILD_DIR)/worker/main_worker.o: $(SRC_DIR)/worker/main_worker.cpp $(SRC_DIR)/worker/Worker.h $(SRC_DIR)/common/Task.h $(SRC_DIR)/common/IPCUtils.h
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BUILD_DIR)/worker/Worker.o: $(SRC_DIR)/worker/Worker.cpp $(SRC_DIR)/worker/Worker.h $(SRC_DIR)/common/Task.h $(SRC_DIR)/common/IPCUtils.h
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Rule to compile common source files
$(BUILD_DIR)/common/%.o: $(SRC_DIR)/common/%.cpp $(SRC_DIR)/common/%.h
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Clean up build artifacts
clean:
	@rm -rf $(BUILD_DIR) $(BIN_DIR)
	@echo "Cleaned build and bin directories."