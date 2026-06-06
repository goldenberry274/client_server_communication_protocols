CXX = g++
CXXFLAGS = -Wall -std=c++11 -Wextra -pedantic -fprofile-arcs -ftest-coverage -O0 -g
LDFLAGS = -fprofile-arcs -ftest-coverage

BAR_SRC = drinks_bar_uds_with_save.cpp
BAR_TARGET = drinks_bar

all: $(BAR_TARGET) atom_supplier molecule_requester

$(BAR_TARGET): $(BAR_SRC)
	$(CXX) -Wall -std=c++11 -Wextra -pg -o $(BAR_TARGET) $(BAR_SRC) 

atom_supplier: atom_supplier.cpp
	$(CXX) $(CXXFLAGS) -o atom_supplier atom_supplier.cpp $(LDFLAGS)

molecule_requester: molecule_requester.cpp
	$(CXX) $(CXXFLAGS) -o molecule_requester molecule_requester.cpp $(LDFLAGS)

gprof-bar:
	gprof drinks_bar gmon.out > profile.txt
# GCOV report for atom_supplier
gcov-supplier:
	@echo "Generating gcov report for atom_supplier..."
	./atom_supplier > /dev/null || true
	gcov -b -p -o . atom_supplier > coverage_supplier.txt
	@grep -A4 -E "Function|Lines executed" coverage_supplier.txt


# GCOV report for molecule_requester
gcov-requester:
	@echo "Generating gcov report for molecule_requester..."
	./molecule_requester > /dev/null || true
	gcov -b -p -o . molecule_requester > coverage_requester.txt
	@grep -A4 -E "Function|Lines executed" coverage_requester.txt

# Run all coverage reports
gcov: gcov-requester gcov-supplier 

# Clean build and coverage files
clean:
	rm -f $(BAR_TARGET) molecule_requester atom_supplier
	rm -f *.gcda *.gcno *.gcov
	rm -f coverage_requester.txt coverage_supplier.txt coverage_bar.txt

