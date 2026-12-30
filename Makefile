CXX=g++ -std=c++17 -O3 -march=native -ffast-math -pthread
T=engine place items run league
data:
	python3 tools/export.py; python3 tools/export.py max; python3 tools/econ.py
test:
	@for t in $(T); do $(CXX) tests/test_$$t.cpp -o /tmp/bb_$$t && /tmp/bb_$$t | grep -E "FAIL|checks"; done
exam:
	$(CXX) tests/exam_place.cpp -o /tmp/bb_exam && /tmp/bb_exam
fields:
	$(CXX) tools/evolve.cpp -o /tmp/bb_evolve && /tmp/bb_evolve 4 3 6 2500 && /tmp/bb_evolve 9 4 6 3000 && /tmp/bb_evolve 15 4 6 3500
plans:
	$(CXX) tools/plans.cpp -o /tmp/bb_plans && for h in 6 2 1; do /tmp/bb_plans $$h 18 6000 240; done
web:
	python3 -m ziglang c++ -target wasm32-wasi -O3 -std=c++17 -fno-exceptions -mexec-model=reactor -Wl,--strip-all src/wasm.cpp -o data/bb.wasm
.PHONY: data test exam fields plans web
