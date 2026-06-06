CXX = g++
CXXFLAGS = -Wall -std=c++11 -Wextra -pedantic -fprofile-arcs -ftest-coverage
LDFLAGS = -lgcov

# Source files
SERVER_SRC = molecule_supplier.cpp
CLIENT_SRC = molecule_requester.cpp

# Output executables
SERVER_EXE = molecule_supplier
CLIENT_EXE = molecule_requester

# Default target
all: $(SERVER_EXE) $(CLIENT_EXE) atom_supplier

atom_supplier: atom_supplier.cpp
	$(CXX) $(CXXFLAGS) -o atom_supplier atom_supplier.cpp $(LDFLAGS)

$(SERVER_EXE): $(SERVER_SRC)
	$(CXX) $(CXXFLAGS) -o $(SERVER_EXE) $(SERVER_SRC) $(LDFLAGS)

$(CLIENT_EXE): $(CLIENT_SRC)
	$(CXX) $(CXXFLAGS) -o $(CLIENT_EXE) $(CLIENT_SRC) $(LDFLAGS)

# GCOV report for warehouse
gcov-supplier:
	@echo "Generating gcov report for molecule_supplier..."
	./$(SERVER_EXE) > /dev/null || true
	gcov -b -p $(SERVER_SRC) > coverage_supplier.txt
	grep -A4 -E "Function|Lines executed" coverage_supplier.txt

# GCOV report for supplier
gcov-requester:
	@echo "Generating gcov report for molecule_requester..."
	./$(CLIENT_EXE) > /dev/null || true
	gcov -b -p $(CLIENT_SRC) > coverage_requester.txt
	grep -A4 -E "Function|Lines executed" coverage_requester.txt

# Run both coverage reports
gcov: gcov-requester gcov-supplier

# Cleanup build and coverage files
clean:
	rm -f $(SERVER_EXE) $(CLIENT_EXE)
	rm -f *.gcda *.gcno *.gcov
	rm -f coverage_requester.txt coverage_supplier.txt

