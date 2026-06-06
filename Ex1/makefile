CXX = g++
CXXFLAGS = -Wall -std=c++11 -Wextra -pedantic -fprofile-arcs -ftest-coverage
LDFLAGS = -lgcov

# Source files
SERVER_SRC = atom_warehouse.cpp
CLIENT_SRC = atom_supplier.cpp

# Output executables
SERVER_EXE = atom_warehouse
CLIENT_EXE = atom_supplier

# Default target
all: $(SERVER_EXE) $(CLIENT_EXE)

$(SERVER_EXE): $(SERVER_SRC)
	$(CXX) $(CXXFLAGS) -o $(SERVER_EXE) $(SERVER_SRC) $(LDFLAGS)

$(CLIENT_EXE): $(CLIENT_SRC)
	$(CXX) $(CXXFLAGS) -o $(CLIENT_EXE) $(CLIENT_SRC) $(LDFLAGS)

# GCOV report for warehouse
gcov-warehouse:
	@echo "Generating gcov report for atom_warehouse..."
	./$(SERVER_EXE) > /dev/null || true
	gcov -b -p $(SERVER_SRC) > coverage_warehouse.txt
	grep -A4 -E "Function|Lines executed" coverage_warehouse.txt

# GCOV report for supplier
gcov-supplier:
	@echo "Generating gcov report for atom_supplier..."
	./$(CLIENT_EXE) > /dev/null || true
	gcov -b -p $(CLIENT_SRC) > coverage_supplier.txt
	grep -A4 -E "Function|Lines executed" coverage_supplier.txt

# Run both coverage reports
gcov: gcov-warehouse gcov-supplier

# Cleanup build and coverage files
clean:
	rm -f $(SERVER_EXE) $(CLIENT_EXE)
	rm -f *.gcda *.gcno *.gcov
	rm -f coverage_warehouse.txt coverage_supplier.txt

