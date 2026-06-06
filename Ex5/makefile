CXX = g++
CXXFLAGS = -Wall -std=c++11 -Wextra -pedantic -fprofile-arcs -ftest-coverage
LDFLAGS = -lgcov

all: drinks_bar_uds atom_supplier molecule_requester

drinks_bar: drinks_bar_uds.cpp
	$(CXX) $(CXXFLAGS) -o drinks_bar drinks_bar.cpp $(LDFLAGS)

atom_supplier: atom_supplier.cpp
	$(CXX) $(CXXFLAGS) -o atom_supplier atom_supplier.cpp $(LDFLAGS)
	
molecule_requester: molecule_requester.cpp
	$(CXX) $(CXXFLAGS) -o molecule_requester molecule_requester.cpp $(LDFLAGS)
	
# GCOV report for warehouse
gcov-supplier:
	@echo "Generating gcov report for atom_supplier..."
	./atom_supplier > /dev/null || true
	gcov -b -p atom_supplier > coverage_supplier.txt
	grep -A4 -E "Function|Lines executed" coverage_supplier.txt

# GCOV report for supplier
gcov-bar:
	@echo "Generating gcov report for drinks_bar..."
	./drinks_bar_uds > /dev/null || true
	gcov -b -p drinks_bar_uds > coverage_bar.txt
	grep -A4 -E "Function|Lines executed" coverage_bar.txt

gcov-requester:
	@echo "Generating gcov report for molecule_requester..."
	./molecule_requester > /dev/null || true
	gcov -b -p molecule_requester > coverage_requester.txt
	grep -A4 -E "Function|Lines executed" coverage_requester.txt

# Run both coverage reports
gcov: gcov-requester gcov-supplier gcov-bar

# Cleanup build and coverage files
clean:
	rm -f drinks_bar_uds molecule_requester atom_supplier
	rm -f *.gcda *.gcno *.gcov
	rm -f coverage_requester.txt coverage_supplier.txt coverage_bar.txt
